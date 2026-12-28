#include <stdio.h>
#include "sms_relay.h"

int main(void) {
    char escaped[256];
    const char *msg = "Каза \"здравей\"\nнов ред \\ тест\tok";

    if (smsf_json_escape(msg, escaped, sizeof(escaped)) == 0) {
        printf("JSON text: %s\n", escaped);
    }

    int res = smsf_send_to_relay("127.0.0.1", 8080, "+359 88 123 4567", msg);
    printf("Rezultat: %d\n", res);
    return 0;
}
