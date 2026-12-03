#include "web_server.h"
#include "notify.h"
#include "web_ui.h"

#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>

static void send_all(int fd, const char *buf, size_t len) {
    size_t sent = 0;
    while (sent < len) {
        ssize_t n = send(fd, buf + sent, len - sent, 0);
        if (n <= 0) break;
        sent += (size_t)n;
    }
}

static void send_response(int fd,
                          const char *status,
                          const char *content_type,
                          const char *body,
                          size_t body_len) {
    char header[512];
    int hlen = snprintf(header, sizeof(header),
                        "HTTP/1.1 %s\r\n"
                        "Content-Type: %s\r\n"
                        "Content-Length: %zu\r\n"
                        "Connection: close\r\n"
                        "Cache-Control: no-store\r\n\r\n",
                        status, content_type, body_len);
    if (hlen > 0) {
        send_all(fd, header, (size_t)hlen);
    }
    if (body && body_len > 0) {
        send_all(fd, body, body_len);
    }
}

static void apply_form_param(payload_config_t *cfg, const char *k, int val) {
    if (strcmp(k, "frame_gen") == 0) cfg->frame_gen = val;
    else if (strcmp(k, "mode") == 0) cfg->mode = val;
    else if (strcmp(k, "res_pct") == 0) cfg->res_pct = val;
    else if (strcmp(k, "motion_blur") == 0) cfg->motion_blur = val;
    else if (strcmp(k, "sharpness") == 0) cfg->sharpness = val;
    else if (strcmp(k, "no_vignette") == 0) cfg->no_vignette = val;
    else if (strcmp(k, "hdr_mode") == 0) cfg->hdr_mode = val;
}

static void parse_form_body(payload_config_t *cfg, char *body) {
    char *saveptr = NULL;
    for (char *pair = strtok_r(body, "&", &saveptr);
         pair != NULL;
         pair = strtok_r(NULL, "&", &saveptr)) {
        char *eq = strchr(pair, '=');
        if (!eq) continue;
        *eq = '\0';
        apply_form_param(cfg, pair, atoi(eq + 1));
    }
    config_validate(cfg);
}

static void handle_client(int client_fd,
                          payload_config_t *cfg,
                          const active_game_t *game) {
    char req[4096];
    ssize_t n = recv(client_fd, req, sizeof(req) - 1, 0);
    if (n <= 0) return;
    req[n] = '\0';

    if (strncmp(req, "GET / ", 6) == 0 || strncmp(req, "GET /index.html ", 16) == 0) {
        send_response(client_fd, "200 OK", "text/html; charset=utf-8",
                      (const char *)WEB_UI_HTML, WEB_UI_HTML_LEN);
        return;
    }

    if (strncmp(req, "GET /api/state ", 15) == 0) {
        char json[512];
        const char *tid = (game && game->pid > 0) ? game->title_id : "";
        int pid = (game && game->pid > 0) ? game->pid : 0;
        int jlen = snprintf(json, sizeof(json),
                            "{\"title_id\":\"%s\",\"game_pid\":%d,"
                            "\"frame_gen\":%d,\"mode\":%d,\"res_pct\":%d,"
                            "\"motion_blur\":%d,\"sharpness\":%d,"
                            "\"no_vignette\":%d,\"hdr_mode\":%d}",
                            tid, pid,
                            cfg->frame_gen, cfg->mode, cfg->res_pct,
                            cfg->motion_blur, cfg->sharpness,
                            cfg->no_vignette, cfg->hdr_mode);
        if (jlen > 0) {
            send_response(client_fd, "200 OK", "application/json; charset=utf-8",
                          json, (size_t)jlen);
        }
        return;
    }

    if (strncmp(req, "POST /api/config ", 17) == 0) {
        char *body = strstr(req, "\r\n\r\n");
        if (body) {
            body += 4;
            parse_form_body(cfg, body);
            config_save(cfg, PAYLOAD_CONFIG_PATH);
            ps5_notify("បានរក្សាទុកការកំណត់ថ្មីតាម Web UI");
            const char *ok = "{\"ok\":true}";
            send_response(client_fd, "200 OK", "application/json; charset=utf-8",
                          ok, strlen(ok));
        } else {
            const char *bad = "{\"ok\":false}";
            send_response(client_fd, "400 Bad Request", "application/json; charset=utf-8",
                          bad, strlen(bad));
        }
        return;
    }

    const char *not_found = "404 Not Found";
    send_response(client_fd, "404 Not Found", "text/plain; charset=utf-8",
                  not_found, strlen(not_found));
}

int web_server_start(web_server_t *srv, int port) {
    if (!srv) return -1;
    srv->listen_fd = -1;
    srv->port = port;

    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) return -1;

    int yes = 1;
    setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons((uint16_t)port);

    if (bind(fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        close(fd);
        return -1;
    }
    if (listen(fd, 8) < 0) {
        close(fd);
        return -1;
    }

    srv->listen_fd = fd;
    return 0;
}

void web_server_stop(web_server_t *srv) {
    if (!srv) return;
    if (srv->listen_fd >= 0) {
        close(srv->listen_fd);
        srv->listen_fd = -1;
    }
}

void web_server_poll(web_server_t *srv,
                     payload_config_t *cfg,
                     const active_game_t *game,
                     int timeout_ms) {
    if (!srv || srv->listen_fd < 0) return;

    fd_set rfds;
    FD_ZERO(&rfds);
    FD_SET(srv->listen_fd, &rfds);

    struct timeval tv;
    tv.tv_sec = timeout_ms / 1000;
    tv.tv_usec = (timeout_ms % 1000) * 1000;

    if (select(srv->listen_fd + 1, &rfds, NULL, NULL, &tv) > 0 &&
        FD_ISSET(srv->listen_fd, &rfds)) {
        int client_fd = accept(srv->listen_fd, NULL, NULL);
        if (client_fd >= 0) {
            handle_client(client_fd, cfg, game);
            close(client_fd);
        }
    }
}

void web_server_get_local_ip(char *out, size_t out_sz) {
    if (!out || out_sz == 0) return;
    snprintf(out, out_sz, "127.0.0.1");

    int fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (fd < 0) return;

    struct sockaddr_in dst;
    memset(&dst, 0, sizeof(dst));
    dst.sin_family = AF_INET;
    dst.sin_port = htons(53);
    inet_pton(AF_INET, "1.1.1.1", &dst.sin_addr);

    if (connect(fd, (struct sockaddr *)&dst, sizeof(dst)) == 0) {
        struct sockaddr_in local;
        socklen_t len = sizeof(local);
        if (getsockname(fd, (struct sockaddr *)&local, &len) == 0) {
            inet_ntop(AF_INET, &local.sin_addr, out, (socklen_t)out_sz);
        }
    }
    close(fd);
}
