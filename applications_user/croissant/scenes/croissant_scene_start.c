// scenes/croissant_scene_start.c
#include "../croissant_app.h"
#include <dialogs/dialogs.h>

void croissant_scene_start_on_enter(void* context) {
    CroissantApp* app = context;

    // Show file browser
    DialogsFileBrowserOptions browser_options;
    dialog_file_browser_set_basic_options(&browser_options, CROISSANT_APP_EXTENSION, NULL);
    browser_options.base_path = CROISSANT_APP_FOLDER;
    browser_options.hide_ext = false;

    furi_string_set(app->file_path, CROISSANT_APP_FOLDER);

    if(dialog_file_browser_show(app->dialogs, app->file_path, app->file_path, &browser_options)) {
        scene_manager_next_scene(app->scene_manager, CroissantScenePlayer);
    } else {
        view_dispatcher_stop(app->view_dispatcher);
    }
}

bool croissant_scene_start_on_event(void* context, SceneManagerEvent event) {
    UNUSED(context);
    UNUSED(event);
    return false;
}

void croissant_scene_start_on_exit(void* context) {
    UNUSED(context);
}
