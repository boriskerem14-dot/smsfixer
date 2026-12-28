# SMS Fixer

Двуслоен прототип за **iPhone 2G (iPhone OS 3.1.3 / `armv6`)**, който прихваща изходящи съобщения в `MobileSMS` чрез Cydia туик (Theos) и ги пренасочва към локален/външен relay сървър на Node.js. Модерният TLS стек и API ключовете остават извън устройството.

## Структура

```text
smsfixer/
├── README.md
├── .gitignore
├── tweak/
│   ├── Makefile
│   ├── control
│   ├── Tweak.xm
│   ├── sms_relay.h
│   └── sms_relay.c
└── relay/
    └── server.js
