#pragma once

#include <furi.h>
#include <gui/gui.h>
#include <gui/view.h>
#include <gui/scene_manager.h>
#include <gui/view_dispatcher.h>
#include <gui/modules/submenu.h>
#include <gui/modules/widget.h>
#include <gui/modules/variable_item_list.h>
#include <storage/storage.h>
#include <dolphin/dolphin.h>
#include <notification/notification_messages.h>

#include "scenes/pet_rpg_scene.h"
#include "models/pet_model.h"

#define PET_RPG_APP_TAG "PetRPG"

typedef struct PetRpgApp PetRpgApp;

typedef enum {
    PetRpgAppViewSubmenu,
    PetRpgAppViewWidget,
    PetRpgAppViewVariableItemList,
} PetRpgAppView;

struct PetRpgApp {
    Gui* gui;
    SceneManager* scene_manager;
    ViewDispatcher* view_dispatcher;
    NotificationApp* notifications;

    // Views
    Submenu* submenu;
    Widget* widget;
    VariableItemList* variable_item_list;

    // Storage
    Storage* storage;

    // Game state
    PetGameState* game_state;

    // Temporary strings for display
    FuriString* temp_str;
};
