#include "sms_relay.h"
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

void smsf_clean_phone(const char *input, char *output, int out_size) {
    if (!input || !output || out_size <= 0) {
        return;
    }

    int j = 0;
    for (int i = 0; input[i] != '\0' && j < out_size - 1; i++) {
        if (isdigit((unsigned char)input[i]) || (j == 0 && input[i] == '+')) {
            output[j++] = input[i];
        }
    }
    output[j] = '\0';
}

int smsf_json_escape(const char *input, char *output, size_t out_size) {
    if (!input || !output || out_size == 0) {
        return -1;
    }

    size_t out_idx = 0;

    for (size_t i = 0; input[i] != '\0'; i++) {
        unsigned char c = (unsigned char)input[i];
        const char *esc = NULL;
        char ctrl_buf[7];

        switch (c) {
            case '\"': esc = "\\\""; break;
            case '\\': esc = "\\\\"; break;
            case '\b': esc = "\\b";  break;
            case '\f': esc = "\\f";  break;
            case '\n': esc = "\\n";  break;
            case '\r': esc = "\\r";  break;
            case '\t': esc = "\\t";  break;
            default:
                if (c < 0x20) {
                    snprintf(ctrl_buf, sizeof(ctrl_buf), "\\u%04x", c);
                    esc = ctrl_buf;
                }
                break;
        }

        if (esc) {
            size_t len = strlen(esc);
            if (out_idx + len >= out_size) {
                output[out_size - 1] = '\0';
                return -1;
            }
            memcpy(&output[out_idx], esc, len);
            out_idx += len;
        } else {
            if (out_idx + 1 >= out_size) {
                output[out_size - 1] = '\0';
                return -1;
            }
            output[out_idx++] = (char)c;
        }
    }

    output[out_idx] = '\0';
    return 0;
}

int smsf_send_to_relay(const char *server_ip, int port,
                       const char *phone, const char *text) {
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        return -1;
    }

    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons((uint16_t)port);

    if (inet_pton(AF_INET, server_ip, &server_addr.sin_addr) <= 0) {
        close(sock);
        return -2;
    }

    if (connect(sock, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        close(sock);
        return -3;
    }

    char safe_phone[64];
    char safe_text[1024];

    smsf_clean_phone(phone, safe_phone, sizeof(safe_phone));
    if (smsf_json_escape(text, safe_text, sizeof(safe_text)) != 0) {
        close(sock);
        return -5; // Текстът е твърде дълъг след ескейпване
    }

    char body[1200];
    int body_len = snprintf(body, sizeof(body),
                            "{\"to\":\"%s\",\"text\":\"%s\"}",
                            safe_phone, safe_text);
    if (body_len < 0 || (size_t)body_len >= sizeof(body)) {
        close(sock);
        return -6;
    }

    char request[1700];
    int req_len = snprintf(request, sizeof(request),
                           "POST /send HTTP/1.1\r\n"
                           "Host: %s:%d\r\n"
                           "Content-Type: application/json\r\n"
                           "Content-Length: %d\r\n"
                           "Connection: close\r\n\r\n"
                           "%s",
                           server_ip, port, body_len, body);
    if (req_len < 0 || (size_t)req_len >= sizeof(request)) {
        close(sock);
        return -7;
    }

    size_t total_sent = 0;
    while (total_sent < (size_t)req_len) {
        ssize_t sent = send(sock, request + total_sent, (size_t)req_len - total_sent, 0);
        if (sent <= 0) {
            close(sock);
            return -4;
        }
        total_sent += (size_t)sent;
    }

    close(sock);
    return 0;
}
