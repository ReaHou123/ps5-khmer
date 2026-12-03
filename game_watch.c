#include "game_watch.h"
#include "notify.h"

#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/proc.h>
#include <sys/sysctl.h>
#include <sys/types.h>
#include <sys/user.h>

typedef struct app_info {
    uint32_t app_id;
    uint64_t unknown1;
    uint32_t app_type;
    char     title_id[10];
    char     unknown2[0x3c];
} app_info_t;

int sceKernelGetAppInfo(pid_t pid, app_info_t *info);

static int is_game_title_id(const char *s) {
    if (!s) return 0;
    if (strncmp(s, "PPSA", 4) != 0 && strncmp(s, "CUSA", 4) != 0) {
        return 0;
    }
    for (int i = 4; i < 9; i++) {
        if (!isdigit((unsigned char)s[i])) {
            return 0;
        }
    }
    return 1;
}

int game_watch_find_active(active_game_t *out) {
    if (!out) return 0;
    memset(out, 0, sizeof(*out));

    int mib[4] = {CTL_KERN, KERN_PROC, KERN_PROC_PROC, 0};
    size_t size = 0;
    if (sysctl(mib, 4, NULL, &size, NULL, 0) != 0 || size == 0) {
        return 0;
    }

    unsigned char *buf = malloc(size);
    if (!buf) return 0;

    int found = 0;
    if (sysctl(mib, 4, buf, &size, NULL, 0) == 0) {
        size_t offset = 0;
        while (offset + sizeof(struct kinfo_proc) <= size) {
            const struct kinfo_proc *kp = (const struct kinfo_proc *)(buf + offset);
            if (kp->ki_structsize <= 0) break;

            if (kp->ki_pid > 1) {
                app_info_t appinfo;
                memset(&appinfo, 0, sizeof(appinfo));
                if (sceKernelGetAppInfo(kp->ki_pid, &appinfo) == 0 &&
                    is_game_title_id(appinfo.title_id)) {
                    out->pid = kp->ki_pid;
                    snprintf(out->title_id, sizeof(out->title_id), "%.9s", appinfo.title_id);
                    found = 1;
                    break;
                }
            }
            offset += (size_t)kp->ki_structsize;
        }
    }

    free(buf);
    return found;
}

void game_watch_on_enter(const active_game_t *game, const payload_config_t *cfg) {
    if (!game || !cfg) return;
    char msg[192];
    snprintf(msg, sizeof(msg),
             "បានរកឃើញហ្គេម %s (PID %d) - ការកំណត់ %s",
             game->title_id,
             game->pid,
             cfg->frame_gen ? "បើកដំណើរការ" : "បិទ");
    ps5_notify(msg);
}

void game_watch_on_exit(const active_game_t *prev_game) {
    if (!prev_game) return;
    char msg[128];
    snprintf(msg, sizeof(msg), "ហ្គេម %s បានបិទហើយ", prev_game->title_id);
    ps5_notify(msg);
}
