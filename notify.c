#include "notify.h"

#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define SCE_NOTIFICATION_LOCAL_USER_ID_SYSTEM 0xFE

int sceNotificationSend(int userId, bool isLogged, const char *payload);

static void json_escape(const char *src, char *dst, size_t dst_sz) {
    size_t j = 0;
    for (size_t i = 0; src[i] != '\0' && j + 2 < dst_sz; i++) {
        unsigned char c = (unsigned char)src[i];
        if (c == '"' || c == '\\') {
            if (j + 2 >= dst_sz) break;
            dst[j++] = '\\';
            dst[j++] = (char)c;
        } else if (c == '\n') {
            if (j + 2 >= dst_sz) break;
            dst[j++] = '\\';
            dst[j++] = 'n';
        } else if (c >= 0x20) {
            dst[j++] = (char)c;
        }
    }
    dst[j] = '\0';
}

void ps5_notify(const char *utf8_message) {
    if (!utf8_message || utf8_message[0] == '\0') return;

    printf("[khmer_fg] %s\n", utf8_message);

    char escaped[512];
    char json[1280];
    json_escape(utf8_message, escaped, sizeof(escaped));

    snprintf(json, sizeof(json),
             "{"
             "\"rawData\":{"
               "\"viewTemplateType\":\"InteractiveToastTemplateB\","
               "\"channelType\":\"Downloads\","
               "\"useCaseId\":\"IDC\","
               "\"toastOverwriteType\":\"No\","
               "\"isImmediate\":true,"
               "\"priority\":100,"
               "\"viewData\":{"
                 "\"message\":{\"body\":\"%s\"},"
                 "\"subMessage\":{\"body\":\"Khmer Payload\"}"
               "},"
               "\"platformViews\":{}"
             "},"
             "\"createdDateTime\":\"2026-01-01T00:00:00.000Z\","
             "\"expirationDuration\":0,"
             "\"queueType\":\"NotificationQueue\","
             "\"viewTemplateType\":\"InteractiveToastTemplateB\","
             "\"localNotificationId\":\"khmerfg\""
             "}",
             escaped);

    sceNotificationSend(SCE_NOTIFICATION_LOCAL_USER_ID_SYSTEM, true, json);
}
