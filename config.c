#include "config.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

static int clamp_int(int val, int min_v, int max_v) {
    if (val < min_v) return min_v;
    if (val > max_v) return max_v;
    return val;
}

static int ensure_dir(const char *dir) {
    if (mkdir(dir, 0777) == 0 || errno == EEXIST) {
        return 0;
    }
    return -1;
}

void config_init_defaults(payload_config_t *cfg) {
    if (!cfg) return;
    cfg->frame_gen = 1;
    cfg->mode = 1;
    cfg->res_pct = 60;
    cfg->motion_blur = 0;
    cfg->sharpness = 2;
    cfg->no_vignette = 0;
    cfg->hdr_mode = 0;
    cfg->web_port = PAYLOAD_DEFAULT_PORT;
}

void config_validate(payload_config_t *cfg) {
    if (!cfg) return;
    cfg->frame_gen = cfg->frame_gen ? 1 : 0;
    cfg->mode = clamp_int(cfg->mode, 0, 3);
    cfg->res_pct = clamp_int(cfg->res_pct, 50, 100);
    cfg->motion_blur = cfg->motion_blur ? 1 : 0;
    cfg->sharpness = clamp_int(cfg->sharpness, 0, 6);
    cfg->no_vignette = cfg->no_vignette ? 1 : 0;
    cfg->hdr_mode = cfg->hdr_mode ? 1 : 0;
    if (cfg->web_port < 1024 || cfg->web_port > 65535) {
        cfg->web_port = PAYLOAD_DEFAULT_PORT;
    }
}

int config_load(payload_config_t *cfg, const char *path) {
    if (!cfg || !path) return -1;
    config_init_defaults(cfg);

    FILE *fp = fopen(path, "r");
    if (!fp) {
        return -1;
    }

    char line[128];
    while (fgets(line, sizeof(line), fp) != NULL) {
        char key[64];
        int val = 0;
        if (sscanf(line, " %63[^=]=%d", key, &val) != 2) {
            continue;
        }
        if (strcmp(key, "frame_gen") == 0) cfg->frame_gen = val;
        else if (strcmp(key, "mode") == 0) cfg->mode = val;
        else if (strcmp(key, "res_pct") == 0) cfg->res_pct = val;
        else if (strcmp(key, "motion_blur") == 0) cfg->motion_blur = val;
        else if (strcmp(key, "sharpness") == 0) cfg->sharpness = val;
        else if (strcmp(key, "no_vignette") == 0) cfg->no_vignette = val;
        else if (strcmp(key, "hdr_mode") == 0) cfg->hdr_mode = val;
        else if (strcmp(key, "web_port") == 0) cfg->web_port = val;
    }

    fclose(fp);
    config_validate(cfg);
    return 0;
}

int config_save(const payload_config_t *cfg, const char *path) {
    if (!cfg || !path) return -1;
    ensure_dir(PAYLOAD_DATA_DIR);

    char tmp_path[256];
    snprintf(tmp_path, sizeof(tmp_path), "%s.tmp", path);

    FILE *fp = fopen(tmp_path, "w");
    if (!fp) {
        return -1;
    }

    fprintf(fp,
            "frame_gen=%d\n"
            "mode=%d\n"
            "res_pct=%d\n"
            "motion_blur=%d\n"
            "sharpness=%d\n"
            "no_vignette=%d\n"
            "hdr_mode=%d\n"
            "web_port=%d\n",
            cfg->frame_gen,
            cfg->mode,
            cfg->res_pct,
            cfg->motion_blur,
            cfg->sharpness,
            cfg->no_vignette,
            cfg->hdr_mode,
            cfg->web_port);

    if (fclose(fp) != 0) {
        remove(tmp_path);
        return -1;
    }

    return rename(tmp_path, path);
}
