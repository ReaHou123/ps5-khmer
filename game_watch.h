#ifndef GAME_WATCH_H
#define GAME_WATCH_H

#include "config.h"

typedef struct {
    int pid;
    char title_id[16];
} active_game_t;

/**
 * Scan running processes for an active PS5/PS4 game (PPSA* or CUSA*).
 * Returns 1 if a game is found (and fills `out`), 0 if none is active.
 */
int game_watch_find_active(active_game_t *out);

/**
 * Extension hook called once when a newly launched game is detected.
 * Add custom game-specific logic or patches here.
 */
void game_watch_on_enter(const active_game_t *game, const payload_config_t *cfg);

/**
 * Extension hook called once when the previously tracked game exits.
 */
void game_watch_on_exit(const active_game_t *prev_game);

#endif /* GAME_WATCH_H */
