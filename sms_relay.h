#ifndef SMS_RELAY_H
#define SMS_RELAY_H

#include <stddef.h>

// Изчиства телефонния номер (оставя само цифри и водещ '+')
void smsf_clean_phone(const char *input, char *output, int out_size);

// Ескейпва текст за безопасно вмъкване в JSON низ
// Връща 0 при успех, -1 при недостатъчен буфер
int smsf_json_escape(const char *input, char *output, size_t out_size);

// Изпраща съобщението като HTTP POST към локалния relay сървър
// Връща 0 при успех, отрицателно число при грешка
int smsf_send_to_relay(const char *server_ip, int port,
                       const char *phone, const char *text);

#endif
