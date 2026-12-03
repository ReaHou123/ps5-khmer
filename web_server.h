#ifndef WEB_SERVER_H
#define WEB_SERVER_H

#include "config.h"
#include "game_watch.h"

typedef struct {
    int listen_fd;
    int port;
} web_server_t;

/** Start non-blocking TCP/HTTP listener on `port`. Returns 0 on success. */
int web_server_start(web_server_t *srv, int port);

/** Stop listener socket. */
void web_server_stop(web_server_t *srv);

/**
 * Poll for incoming HTTP requests for up to `timeout_ms`.
 * Handles GET /, GET /api/state, and POST /api/config.
 */
void web_server_poll(web_server_t *srv,
                     payload_config_t *cfg,
                     const active_game_t *game,
                     int timeout_ms);

/** Best-effort lookup of console's LAN IPv4 address; writes `out` (fallback 127.0.0.1). */
void web_server_get_local_ip(char *out, size_t out_sz);

#endif /* WEB_SERVER_H */
