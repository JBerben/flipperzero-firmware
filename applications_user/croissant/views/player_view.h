// views/player_view.h
#pragma once

#include <gui/view.h>

typedef struct PlayerView PlayerView;

typedef void (*PlayerViewCallback)(void* context);

typedef enum {
    PlayerViewInputUp,
    PlayerViewInputDown,
    PlayerViewInputLeft,
    PlayerViewInputRight,
} PlayerViewInput;

typedef void (*PlayerViewInputCallback)(PlayerViewInput input, void* context);

PlayerView* player_view_alloc(void);
void player_view_free(PlayerView* view);
View* player_view_get_view(PlayerView* view);

void player_view_set_pattern(PlayerView* view, const char* pattern);
void player_view_set_bpm(PlayerView* view, uint16_t bpm);
void player_view_set_volume(PlayerView* view, uint8_t volume);
void player_view_set_current_note(PlayerView* view, int8_t semitone, uint8_t index, uint8_t count);
void player_view_set_error(PlayerView* view, const char* error);

void player_view_set_edit_callback(PlayerView* view, PlayerViewCallback callback, void* context);
void player_view_set_input_callback(
    PlayerView* view,
    PlayerViewInputCallback callback,
    void* context);
