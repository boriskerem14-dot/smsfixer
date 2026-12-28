import json
from collections import defaultdict, deque
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from urllib.parse import parse_qs, urlparse

INBOX = defaultdict(deque)  # ключ: номер -> опашка от входящи текстове
OUTBOX = []                  # списък с изходящи съобщения за тест/мост


class RelayHandler(BaseHTTPRequestHandler):
    def _send_json(self, code, payload):
        body = json.dumps(payload, ensure_ascii=False).encode("utf-8")
        self.send_response(code)
        self.send_header("Content-Type", "application/json; charset=utf-8")
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def do_POST(self):
        parsed = urlparse(self.path)
        length = int(self.headers.get("Content-Length", "0"))
        raw = self.rfile.read(length) if length > 0 else b"{}"

        try:
            data = json.loads(raw.decode("utf-8"))
        except Exception:
            self._send_json(400, {"ok": False, "error": "invalid_json"})
            return

        if parsed.path == "/send":
            to = str(data.get("to", "")).strip()
            text = str(data.get("text", ""))
            OUTBOX.append({"to": to, "text": text})
            print(f"[OUT] -> {to}: {text}")
            self._send_json(200, {"ok": True, "queued": len(OUTBOX)})
        elif parsed.path == "/inject":
            # Помощен маршрут за симулиране на входящ отговор от "другия край"
            from_num = str(data.get("from", "")).strip()
            text = str(data.get("text", ""))
            INBOX[from_num].append(text)
            print(f"[IN-QUEUE] <- {from_num}: {text}")
            self._send_json(200, {"ok": True})
        else:
            self._send_json(404, {"ok": False, "error": "not_found"})

    def do_GET(self):
        parsed = urlparse(self.path)
        if parsed.path == "/poll":
            qs = parse_qs(parsed.query)
            to = qs.get("to", [""])[0].strip()
            messages = []
            while INBOX[to]:
                messages.append(INBOX[to].popleft())
            self._send_json(200, {"ok": True, "messages": messages})
        else:
            self._send_json(404, {"ok": False, "error": "not_found"})


if __name__ == "__main__":
    server = ThreadingHTTPServer(("0.0.0.0", 8080), RelayHandler)
    print("Relay listening on 0.0.0.0:8080")
    server.serve_forever()
