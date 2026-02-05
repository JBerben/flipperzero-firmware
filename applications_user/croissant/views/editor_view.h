// views/editor_view.h
#pragma once

#include <gui/view.h>

typedef struct EditorView EditorView;

typedef void (*EditorViewSaveCallback)(const char* pattern, void* context);

EditorView* editor_view_alloc(void);
void editor_view_free(EditorView* view);
View* editor_view_get_view(EditorView* view);

void editor_view_set_pattern(EditorView* view, const char* pattern);
const char* editor_view_get_pattern(EditorView* view);
void editor_view_set_error(EditorView* view, const char* error, size_t pos);
void editor_view_clear_error(EditorView* view);

void editor_view_set_save_callback(EditorView* view, EditorViewSaveCallback callback, void* context);
