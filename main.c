#include "config.h"
#include "game_watch.h"
#include "notify.h"
#include "web_server.h"

#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static volatile sig_atomic_t g_running = 1;

static void on_signal(int sig) {
    (void)sig;
    g_running = 0;
}

static void stop_previous_instance(void) {
    FILE *fp = fopen(PAYLOAD_PID_PATH, "r");
    if (!fp) return;

    int old_pid = 0;
    if (fscanf(fp, "%d", &old_pid) == 1 && old_pid > 1 && old_pid != (int)getpid()) {
        kill(old_pid, SIGTERM);
        usleep(300000);
    }
    fclose(fp);
}

static void write_pid_file(void) {
    FILE *fp = fopen(PAYLOAD_PID_PATH, "w");
    if (!fp) return;
    fprintf(fp, "%d\n", (int)getpid());
    fclose(fp);
}

int main(void) {
    signal(SIGTERM, on_signal);
    signal(SIGINT, on_signal);

    payload_config_t cfg;
    if (config_load(&cfg, PAYLOAD_CONFIG_PATH) != 0) {
        config_save(&cfg, PAYLOAD_CONFIG_PATH);
    }

    stop_previous_instance();
    write_pid_file();

    web_server_t srv;
    if (web_server_start(&srv, cfg.web_port) != 0) {
        ps5_notify("បរាជ័យក្នុងការបើក Web UI (ច្រកកំពុងជាប់)");
        return 1;
    }

    char ip[64];
    web_server_get_local_ip(ip, sizeof(ip));

    char start_msg[192];
    snprintf(start_msg, sizeof(start_msg),
             "Khmer Payload បានដំណើរការ! បើក Web UI: http://%s:%d",
             ip, cfg.web_port);
    ps5_notify(start_msg);

    active_game_t current_game;
    memset(&current_game, 0, sizeof(current_game));

    int poll_counter = 0;
    while (g_running) {
        web_server_poll(&srv, &cfg, &current_game, 250);

        /* Poll running game processes roughly every 1 second (4 x 250ms). */
        if ((++poll_counter % 4) == 0) {
            active_game_t scanned;
            int has_game = game_watch_find_active(&scanned);

            if (has_game && scanned.pid != current_game.pid) {
                if (current_game.pid > 0) {
                    game_watch_on_exit(&current_game);
                }
                current_game = scanned;
                game_watch_on_enter(&current_game, &cfg);
            } else if (!has_game && current_game.pid > 0) {
                game_watch_on_exit(&current_game);
                memset(&current_game, 0, sizeof(current_game));
            }
        }
    }

    web_server_stop(&srv);
    remove(PAYLOAD_PID_PATH);
    ps5_notify("Khmer Payload បានបញ្ឈប់ដំណើរការ");
    return 0;
}
