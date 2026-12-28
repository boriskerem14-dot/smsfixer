const http = require("http");
const { URL } = require("url");

const PORT = 8080;
const MESSAGEBIRD_ACCESS_KEY = process.env.MESSAGEBIRD_ACCESS_KEY || "";
const MESSAGEBIRD_ORIGINATOR = process.env.MESSAGEBIRD_ORIGINATOR || "SMSFixer";

const inbox = new Map();
const outbox = [];

function getQueue(key) {
  if (!inbox.has(key)) inbox.set(key, []);
  return inbox.get(key);
}

function sendJson(res, code, payload) {
  const body = Buffer.from(JSON.stringify(payload), "utf8");
  res.writeHead(code, {
    "Content-Type": "application/json; charset=utf-8",
    "Content-Length": body.length,
  });
  res.end(body);
}

function normalizeRecipient(to) {
  // MessageBird очаква номерата обикновено без водещия '+' (напр. 359881234567)
  return String(to || "").replace(/[^\d]/g, "");
}

async function sendViaMessageBird(to, text) {
  if (!MESSAGEBIRD_ACCESS_KEY) {
    return { sent: false, reason: "missing_env" };
  }

  const recipient = normalizeRecipient(to);
  if (!recipient) {
    throw new Error("Invalid recipient phone number");
  }

  const resp = await fetch("https://rest.messagebird.com/messages", {
    method: "POST",
    headers: {
      Authorization: `AccessKey ${MESSAGEBIRD_ACCESS_KEY}`,
      "Content-Type": "application/json",
    },
    body: JSON.stringify({
      originator: MESSAGEBIRD_ORIGINATOR.slice(0, 11),
      recipients: [recipient],
      body: text,
    }),
  });

  const data = await resp.json().catch(() => ({}));
  if (!resp.ok) {
    throw new Error(`MessageBird HTTP ${resp.status}: ${JSON.stringify(data)}`);
  }

  return { sent: true, id: data.id || null };
}

const server = http.createServer((req, res) => {
  const parsed = new URL(req.url, `http://127.0.0.1:${PORT}`);

  if (req.method === "GET" && parsed.pathname === "/poll") {
    const to = (parsed.searchParams.get("to") || "").trim();
    const q = getQueue(to);
    const messages = q.splice(0, q.length);
    return sendJson(res, 200, { ok: true, messages });
  }

  if (req.method === "POST" && (parsed.pathname === "/send" || parsed.pathname === "/inject")) {
    let raw = "";
    req.on("data", (chunk) => (raw += chunk));
    req.on("end", async () => {
      let data;
      try {
        data = raw ? JSON.parse(raw) : {};
      } catch {
        return sendJson(res, 400, { ok: false, error: "invalid_json" });
      }

      if (parsed.pathname === "/send") {
        const to = String(data.to || "").trim();
        const text = String(data.text || "");
        outbox.push({ to, text });
        console.log(`[OUT] -> ${to}: ${text}`);

        try {
          const mbResult = await sendViaMessageBird(to, text);
          return sendJson(res, 200, { ok: true, queued: outbox.length, messagebird: mbResult });
        } catch (err) {
          console.error("[MB ERR]", err.message);
          return sendJson(res, 502, { ok: false, error: "messagebird_failed" });
        }
      }

      const fromNum = String(data.from || "").trim();
      const text = String(data.text || "");
      getQueue(fromNum).push(text);
      console.log(`[IN-QUEUE] <- ${fromNum}: ${text}`);
      return sendJson(res, 200, { ok: true });
    });
    return;
  }

  return sendJson(res, 404, { ok: false, error: "not_found" });
});

server.listen(PORT, "0.0.0.0", () => {
  console.log(`Node MessageBird relay listening on 0.0.0.0:${PORT}`);
});
