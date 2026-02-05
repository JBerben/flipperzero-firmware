// views/player_view.c
#include "player_view.h"
#include <gui/elements.h>

#define PATTERN_DISPLAY_MAX 40

typedef struct {
    char pattern[PATTERN_DISPLAY_MAX + 1];
    uint16_t bpm;
    uint8_t volume; // 0-4
    int8_t current_semitone;
    uint8_t current_index;
    uint8_t event_count;
    char error[32];
} PlayerViewModel;

struct PlayerView {
    View* view;
    PlayerViewCallback edit_callback;
    void* edit_context;
    PlayerViewInputCallback input_callback;
    void* input_context;
};

static const char* semitone_to_note_name(int8_t semitone) {
    if(semitone < 0) return "~";
    static const char* names[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    return names[semitone % 12];
}

static void player_view_draw_callback(Canvas* canvas, void* model) {
    PlayerViewModel* m = model;

    canvas_clear(canvas);
    canvas_set_color(canvas, ColorBlack);

    // Header
    canvas_set_font(canvas, FontPrimary);
    canvas_draw_str(canvas, 2, 10, "Croissant");

    // BPM
    char bpm_str[16];
    snprintf(bpm_str, sizeof(bpm_str), "BPM:%d", m->bpm);
    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str(canvas, 70, 10, bpm_str);

    // Volume bar
    uint8_t vol_x = 118;
    canvas_draw_frame(canvas, vol_x, 2, 6, 10);
    uint8_t vol_h = (m->volume * 8) / 4;
    canvas_draw_box(canvas, vol_x + 1, 11 - vol_h, 4, vol_h);

    // Error or pattern
    if(m->error[0]) {
        canvas_set_font(canvas, FontSecondary);
        canvas_draw_str(canvas, 2, 28, "Error:");
        canvas_draw_str(canvas, 2, 40, m->error);
    } else {
        // Pattern display
        canvas_set_font(canvas, FontSecondary);
        canvas_draw_str(canvas, 2, 24, m->pattern);

        // Current note display
        canvas_set_font(canvas, FontPrimary);
        char note_str[8];
        snprintf(
            note_str,
            sizeof(note_str),
            "%s%d",
            semitone_to_note_name(m->current_semitone),
            m->current_semitone >= 0 ? m->current_semitone / 12 : 0);
        canvas_draw_str_aligned(canvas, 64, 40, AlignCenter, AlignCenter, note_str);

        // Progress bar
        canvas_draw_frame(canvas, 2, 52, 124, 8);
        if(m->event_count > 0) {
            uint8_t prog_w = (m->current_index * 122) / m->event_count;
            canvas_draw_box(canvas, 3, 53, prog_w, 6);
        }
    }

    // Controls hint
    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str(canvas, 2, 63, "[OK] Edit");
}

static bool player_view_input_callback(InputEvent* event, void* context) {
    PlayerView* view = context;

    if(event->type != InputTypeShort && event->type != InputTypeRepeat) {
        return false;
    }

    if(event->key == InputKeyOk && event->type == InputTypeShort) {
        if(view->edit_callback) {
            view->edit_callback(view->edit_context);
        }
        return true;
    }

    // Handle directional input for volume/BPM
    if(view->input_callback) {
        PlayerViewInput input;
        bool handled = true;
        switch(event->key) {
        case InputKeyUp:
            input = PlayerViewInputUp;
            break;
        case InputKeyDown:
            input = PlayerViewInputDown;
            break;
        case InputKeyLeft:
            input = PlayerViewInputLeft;
            break;
        case InputKeyRight:
            input = PlayerViewInputRight;
            break;
        default:
            handled = false;
            break;
        }
        if(handled) {
            view->input_callback(input, view->input_context);
            return true;
        }
    }

    return false;
}

PlayerView* player_view_alloc(void) {
    PlayerView* view = malloc(sizeof(PlayerView));
    view->view = view_alloc();
    view->edit_callback = NULL;
    view->edit_context = NULL;
    view->input_callback = NULL;
    view->input_context = NULL;

    view_allocate_model(view->view, ViewModelTypeLocking, sizeof(PlayerViewModel));
    view_set_context(view->view, view);
    view_set_draw_callback(view->view, player_view_draw_callback);
    view_set_input_callback(view->view, player_view_input_callback);

    return view;
}

void player_view_free(PlayerView* view) {
    view_free(view->view);
    free(view);
}

View* player_view_get_view(PlayerView* view) {
    return view->view;
}

void player_view_set_pattern(PlayerView* view, const char* pattern) {
    with_view_model(
        view->view,
        PlayerViewModel * m,
        {
            strncpy(m->pattern, pattern, PATTERN_DISPLAY_MAX);
            m->pattern[PATTERN_DISPLAY_MAX] = '\0';
            m->error[0] = '\0';
        },
        true);
}

void player_view_set_bpm(PlayerView* view, uint16_t bpm) {
    with_view_model(
        view->view, PlayerViewModel * m, { m->bpm = bpm; }, true);
}

void player_view_set_volume(PlayerView* view, uint8_t volume) {
    with_view_model(
        view->view, PlayerViewModel * m, { m->volume = volume; }, true);
}

void player_view_set_current_note(
    PlayerView* view,
    int8_t semitone,
    uint8_t index,
    uint8_t count) {
    with_view_model(
        view->view,
        PlayerViewModel * m,
        {
            m->current_semitone = semitone;
            m->current_index = index;
            m->event_count = count;
        },
        true);
}

void player_view_set_error(PlayerView* view, const char* error) {
    with_view_model(
        view->view,
        PlayerViewModel * m,
        {
            strncpy(m->error, error, sizeof(m->error) - 1);
            m->error[sizeof(m->error) - 1] = '\0';
        },
        true);
}

void player_view_set_edit_callback(
    PlayerView* view,
    PlayerViewCallback callback,
    void* context) {
    view->edit_callback = callback;
    view->edit_context = context;
}

void player_view_set_input_callback(
    PlayerView* view,
    PlayerViewInputCallback callback,
    void* context) {
    view->input_callback = callback;
    view->input_context = context;
}
