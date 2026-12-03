#ifndef CONFIG_H
#define CONFIG_H

#define PAYLOAD_DATA_DIR "/data/khmer_fg"
#define PAYLOAD_CONFIG_PATH "/data/khmer_fg/config.txt"
#define PAYLOAD_PID_PATH "/data/khmer_fg/daemon.pid"
#define PAYLOAD_DEFAULT_PORT 8090

typedef struct {
    int frame_gen;
    int mode;        /* 0=Off, 1=Quality, 2=Balanced, 3=Performance */
    int res_pct;     /* 50, 60, 65, 75, 100 */
    int motion_blur;
    int sharpness;   /* 0..6 */
    int no_vignette;
    int hdr_mode;
    int web_port;
} payload_config_t;

/** Initialize config struct with safe defaults. */
void config_init_defaults(payload_config_t *cfg);

/** Load config from PAYLOAD_CONFIG_PATH; falls back to defaults if missing. */
int config_load(payload_config_t *cfg, const char *path);

/** Persist config to PAYLOAD_CONFIG_PATH, creating PAYLOAD_DATA_DIR if needed. */
int config_save(const payload_config_t *cfg, const char *path);

/** Clamp all config fields to valid ranges. */
void config_validate(payload_config_t *cfg);

#endif /* CONFIG_H */
