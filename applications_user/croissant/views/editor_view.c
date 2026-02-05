// views/editor_view.c
#include "editor_view.h"
#include <gui/elements.h>
#include <furi.h>

#define PATTERN_MAX_LEN 128
#define VISIBLE_CHARS   20

typedef enum {
    PaletteNotes,
    PaletteOctave,
    PaletteAccidental,
    PaletteModify,
    PaletteStructure,
    PaletteCount,
} PaletteCategory;

static const char* PALETTE_NAMES[] = {"Notes", "Octave", "Accid", "Modify", "Struct"};

static const char* PALETTE_NOTES[] = {"c", "d", "e", "f", "g", "a", "b", "~", NULL};
static const char* PALETTE_OCTAVE[] = {"1", "2", "3", "4", "5", "6", "7", NULL};
static const char* PALETTE_ACCIDENTAL[] = {"", "s", "f", NULL};
static const char* PALETTE_MODIFY[] = {"*2", "*3", "*4", "!2", "!3", "!4", NULL};
static const char* PALETTE_STRUCTURE[] = {"[", "]", " ", "<DEL>", NULL};

static const char** PALETTES[] = {
    PALETTE_NOTES,
    PALETTE_OCTAVE,
    PALETTE_ACCIDENTAL,
    PALETTE_MODIFY,
    PALETTE_STRUCTURE,
};

typedef struct {
    char pattern[PATTERN_MAX_LEN + 1];
    size_t cursor;
    size_t length;
    PaletteCategory category;
    uint8_t selection;
    char error[32];
    size_t error_pos;
} EditorViewModel;

struct EditorView {
    View* view;
    EditorViewSaveCallback save_callback;
    void* save_context;
};

static size_t palette_size(PaletteCategory cat) {
    const char** p = PALETTES[cat];
    size_t n = 0;
    while(p[n]) n++;
    return n;
}

static void editor_view_draw_callback(Canvas* canvas, void* model) {
    EditorViewModel* m = model;

    canvas_clear(canvas);
    canvas_set_color(canvas, ColorBlack);

    // Header
    canvas_set_font(canvas, FontPrimary);
    canvas_draw_str(canvas, 2, 10, "Edit");

    // Pattern with cursor
    canvas_set_font(canvas, FontSecondary);

    // Calculate visible window
    size_t start = 0;
    if(m->cursor > VISIBLE_CHARS / 2) {
        start = m->cursor - VISIBLE_CHARS / 2;
    }
    if(start + VISIBLE_CHARS > m->length && m->length > VISIBLE_CHARS) {
        start = m->length - VISIBLE_CHARS;
    }

    char visible[VISIBLE_CHARS + 2];
    size_t vis_len = m->length - start;
    if(vis_len > VISIBLE_CHARS) vis_len = VISIBLE_CHARS;
    strncpy(visible, m->pattern + start, vis_len);
    visible[vis_len] = '\0';

    canvas_draw_str(canvas, 2, 24, visible);

    // Draw cursor
    size_t cursor_x = (m->cursor - start) * 6 + 2;
    canvas_draw_line(canvas, cursor_x, 26, cursor_x, 28);

    // Error display
    if(m->error[0]) {
        canvas_draw_str(canvas, 2, 36, m->error);
    }

    // Palette category
    canvas_set_font(canvas, FontPrimary);
    char cat_str[24];
    snprintf(cat_str, sizeof(cat_str), "< %s >", PALETTE_NAMES[m->category]);
    canvas_draw_str_aligned(canvas, 64, 46, AlignCenter, AlignCenter, cat_str);

    // Palette options
    canvas_set_font(canvas, FontSecondary);
    const char** opts = PALETTES[m->category];
    size_t count = palette_size(m->category);

    uint8_t x = 4;
    for(size_t i = 0; i < count; i++) {
        const char* opt = opts[i];
        if(opt[0] == '\0') opt = "(-)";

        if(i == m->selection) {
            size_t w = strlen(opt) * 6 + 4;
            canvas_draw_box(canvas, x - 2, 52, w, 12);
            canvas_set_color(canvas, ColorWhite);
            canvas_draw_str(canvas, x, 61, opt);
            canvas_set_color(canvas, ColorBlack);
        } else {
            canvas_draw_str(canvas, x, 61, opt);
        }
        x += strlen(opt) * 6 + 6;
    }
}

static bool editor_view_input_callback(InputEvent* event, void* context) {
    EditorView* view = context;

    if(event->type != InputTypeShort && event->type != InputTypeRepeat &&
       event->type != InputTypeLong) {
        return false;
    }

    bool consumed = false;

    with_view_model(
        view->view,
        EditorViewModel* m,
        {
            switch(event->key) {
            case InputKeyLeft:
                if(event->type == InputTypeLong) {
                    // Switch category left
                    if(m->category > 0)
                        m->category--;
                    else
                        m->category = PaletteCount - 1;
                    m->selection = 0;
                } else {
                    // Move cursor left
                    if(m->cursor > 0) m->cursor--;
                }
                consumed = true;
                break;

            case InputKeyRight:
                if(event->type == InputTypeLong) {
                    // Switch category right
                    m->category = (m->category + 1) % PaletteCount;
                    m->selection = 0;
                } else {
                    // Move cursor right
                    if(m->cursor < m->length) m->cursor++;
                }
                consumed = true;
                break;

            case InputKeyUp:
                if(m->selection > 0)
                    m->selection--;
                else
                    m->selection = palette_size(m->category) - 1;
                consumed = true;
                break;

            case InputKeyDown:
                m->selection = (m->selection + 1) % palette_size(m->category);
                consumed = true;
                break;

            case InputKeyOk: {
                const char* insert = PALETTES[m->category][m->selection];

                if(m->category == PaletteStructure && strcmp(insert, "<DEL>") == 0) {
                    // Delete character before cursor
                    if(m->cursor > 0 && m->length > 0) {
                        memmove(
                            m->pattern + m->cursor - 1,
                            m->pattern + m->cursor,
                            m->length - m->cursor + 1);
                        m->cursor--;
                        m->length--;
                    }
                } else if(insert[0] != '\0') {
                    // Insert text at cursor
                    size_t ins_len = strlen(insert);
                    if(m->length + ins_len < PATTERN_MAX_LEN) {
                        memmove(
                            m->pattern + m->cursor + ins_len,
                            m->pattern + m->cursor,
                            m->length - m->cursor + 1);
                        memcpy(m->pattern + m->cursor, insert, ins_len);
                        m->cursor += ins_len;
                        m->length += ins_len;
                    }
                }
                m->error[0] = '\0'; // Clear error on edit
                consumed = true;
                break;
            }

            default:
                break;
            }
        },
        true);

    return consumed;
}

EditorView* editor_view_alloc(void) {
    EditorView* view = malloc(sizeof(EditorView));
    view->view = view_alloc();
    view->save_callback = NULL;
    view->save_context = NULL;

    view_allocate_model(view->view, ViewModelTypeLocking, sizeof(EditorViewModel));
    view_set_context(view->view, view);
    view_set_draw_callback(view->view, editor_view_draw_callback);
    view_set_input_callback(view->view, editor_view_input_callback);

    with_view_model(
        view->view,
        EditorViewModel* m,
        {
            m->pattern[0] = '\0';
            m->cursor = 0;
            m->length = 0;
            m->category = PaletteNotes;
            m->selection = 0;
            m->error[0] = '\0';
            m->error_pos = 0;
        },
        false);

    return view;
}

void editor_view_free(EditorView* view) {
    view_free(view->view);
    free(view);
}

View* editor_view_get_view(EditorView* view) {
    return view->view;
}

void editor_view_set_pattern(EditorView* view, const char* pattern) {
    with_view_model(
        view->view,
        EditorViewModel* m,
        {
            strncpy(m->pattern, pattern, PATTERN_MAX_LEN);
            m->pattern[PATTERN_MAX_LEN] = '\0';
            m->length = strlen(m->pattern);
            m->cursor = m->length;
            m->error[0] = '\0';
        },
        true);
}

const char* editor_view_get_pattern(EditorView* view) {
    const char* result;
    with_view_model(
        view->view,
        EditorViewModel* m,
        { result = m->pattern; },
        false);
    return result;
}

void editor_view_set_error(EditorView* view, const char* error, size_t pos) {
    with_view_model(
        view->view,
        EditorViewModel* m,
        {
            strncpy(m->error, error, sizeof(m->error) - 1);
            m->error[sizeof(m->error) - 1] = '\0';
            m->error_pos = pos;
            m->cursor = pos; // Jump to error
        },
        true);
}

void editor_view_clear_error(EditorView* view) {
    with_view_model(
        view->view,
        EditorViewModel* m,
        { m->error[0] = '\0'; },
        true);
}

void editor_view_set_save_callback(
    EditorView* view,
    EditorViewSaveCallback callback,
    void* context) {
    view->save_callback = callback;
    view->save_context = context;
}
