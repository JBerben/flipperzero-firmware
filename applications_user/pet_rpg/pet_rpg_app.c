#include "pet_rpg_app_i.h"
#include "helpers/save_manager.h"

#define TAG PET_RPG_APP_TAG

static bool pet_rpg_app_custom_event_callback(void* context, uint32_t event) {
    furi_assert(context);
    PetRpgApp* app = context;
    return scene_manager_handle_custom_event(app->scene_manager, event);
}

static bool pet_rpg_app_back_event_callback(void* context) {
    furi_assert(context);
    PetRpgApp* app = context;
    return scene_manager_handle_back_event(app->scene_manager);
}

static PetRpgApp* pet_rpg_app_alloc(void) {
    PetRpgApp* app = malloc(sizeof(PetRpgApp));

    // Open records
    app->gui = furi_record_open(RECORD_GUI);
    app->storage = furi_record_open(RECORD_STORAGE);
    app->notifications = furi_record_open(RECORD_NOTIFICATION);

    // Allocate scene manager and view dispatcher
    app->scene_manager = scene_manager_alloc(&pet_rpg_scene_handlers, app);
    app->view_dispatcher = view_dispatcher_alloc();

    // Set up view dispatcher
    view_dispatcher_set_event_callback_context(app->view_dispatcher, app);
    view_dispatcher_set_custom_event_callback(app->view_dispatcher, pet_rpg_app_custom_event_callback);
    view_dispatcher_set_navigation_event_callback(app->view_dispatcher, pet_rpg_app_back_event_callback);
    view_dispatcher_attach_to_gui(app->view_dispatcher, app->gui, ViewDispatcherTypeFullscreen);

    // Allocate views
    app->submenu = submenu_alloc();
    view_dispatcher_add_view(
        app->view_dispatcher, PetRpgAppViewSubmenu, submenu_get_view(app->submenu));

    app->widget = widget_alloc();
    view_dispatcher_add_view(
        app->view_dispatcher, PetRpgAppViewWidget, widget_get_view(app->widget));

    app->variable_item_list = variable_item_list_alloc();
    view_dispatcher_add_view(
        app->view_dispatcher,
        PetRpgAppViewVariableItemList,
        variable_item_list_get_view(app->variable_item_list));

    // Allocate temp string
    app->temp_str = furi_string_alloc();

    // Allocate and load game state
    app->game_state = pet_game_state_alloc();

    // Try to load existing save
    if(!save_manager_load(app->storage, app->game_state)) {
        // No save found or load failed, start fresh
        FURI_LOG_I(TAG, "Starting new game");
        pet_game_state_reset(app->game_state);
    }

    return app;
}

static void pet_rpg_app_free(PetRpgApp* app) {
    furi_assert(app);

    // Save game before exiting
    save_manager_save(app->storage, app->game_state);

    // Free game state
    pet_game_state_free(app->game_state);

    // Free temp string
    furi_string_free(app->temp_str);

    // Remove and free views
    view_dispatcher_remove_view(app->view_dispatcher, PetRpgAppViewVariableItemList);
    variable_item_list_free(app->variable_item_list);

    view_dispatcher_remove_view(app->view_dispatcher, PetRpgAppViewWidget);
    widget_free(app->widget);

    view_dispatcher_remove_view(app->view_dispatcher, PetRpgAppViewSubmenu);
    submenu_free(app->submenu);

    // Free scene manager and view dispatcher
    scene_manager_free(app->scene_manager);
    view_dispatcher_free(app->view_dispatcher);

    // Close records
    furi_record_close(RECORD_NOTIFICATION);
    furi_record_close(RECORD_STORAGE);
    furi_record_close(RECORD_GUI);

    free(app);
}

int32_t pet_rpg_app(void* p) {
    UNUSED(p);

    PetRpgApp* app = pet_rpg_app_alloc();

    // Start with menu scene
    scene_manager_next_scene(app->scene_manager, PetRpgSceneMenu);

    // Run the app
    view_dispatcher_run(app->view_dispatcher);

    pet_rpg_app_free(app);

    return 0;
}
