#ifndef NOTIFY_H
#define NOTIFY_H

/**
 * Send a UTF-8 on-screen notification banner on PS5 (supports Khmer text).
 * Falls back to stdout logging if libSceNotification.sprx is unavailable.
 */
void ps5_notify(const char *utf8_message);

#endif /* NOTIFY_H */
