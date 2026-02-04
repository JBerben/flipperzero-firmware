// croissant_app.h
#pragma once

#include <furi.h>
#include <gui/gui.h>
#include <gui/view_dispatcher.h>
#include <gui/scene_manager.h>
#include <gui/modules/widget.h>
#include <gui/modules/text_input.h>
#include <storage/storage.h>
#include <dialogs/dialogs.h>
#include <music_worker/music_worker.h>

#include "scenes/croissant_scene.h"

#define CROISSANT_APP_EXTENSION ".croi"
#define CROISSANT_APP_FOLDER    APP_DATA_PATH("")

typedef enum {
    CroissantViewWidget,
    CroissantViewPlayer,
    CroissantViewEditor,
} CroissantView;

typedef struct CroissantApp CroissantApp;

struct CroissantApp {
    Gui* gui;
    Storage* storage;
    DialogsApp* dialogs;
    SceneManager* scene_manager;
    ViewDispatcher* view_dispatcher;

    Widget* widget;

    FuriString* file_path;
    FuriString* pattern_text;
    uint16_t bpm;

    // Pattern engine (added in Task 3)
    // PatternEngine* engine;
};

CroissantApp* croissant_app_alloc(void);
void croissant_app_free(CroissantApp* app);
