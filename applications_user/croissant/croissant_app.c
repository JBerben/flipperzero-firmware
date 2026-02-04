// croissant_app.c
#include "croissant_app.h"
#include <croissant_icons.h>

#define TAG "Croissant"

static bool croissant_app_custom_event_callback(void* context, uint32_t event) {
    furi_assert(context);
    CroissantApp* app = context;
    return scene_manager_handle_custom_event(app->scene_manager, event);
}

static bool croissant_app_back_event_callback(void* context) {
    furi_assert(context);
    CroissantApp* app = context;
    return scene_manager_handle_back_event(app->scene_manager);
}

CroissantApp* croissant_app_alloc(void) {
    CroissantApp* app = malloc(sizeof(CroissantApp));

    app->gui = furi_record_open(RECORD_GUI);
    app->storage = furi_record_open(RECORD_STORAGE);
    app->dialogs = furi_record_open(RECORD_DIALOGS);

    app->scene_manager = scene_manager_alloc(&croissant_scene_handlers, app);
    app->view_dispatcher = view_dispatcher_alloc();

    view_dispatcher_set_event_callback_context(app->view_dispatcher, app);
    view_dispatcher_set_custom_event_callback(
        app->view_dispatcher, croissant_app_custom_event_callback);
    view_dispatcher_set_navigation_event_callback(
        app->view_dispatcher, croissant_app_back_event_callback);
    view_dispatcher_attach_to_gui(app->view_dispatcher, app->gui, ViewDispatcherTypeFullscreen);

    app->widget = widget_alloc();
    view_dispatcher_add_view(
        app->view_dispatcher, CroissantViewWidget, widget_get_view(app->widget));

    app->file_path = furi_string_alloc();
    app->pattern_text = furi_string_alloc();
    app->bpm = 120;

    return app;
}

void croissant_app_free(CroissantApp* app) {
    furi_assert(app);

    view_dispatcher_remove_view(app->view_dispatcher, CroissantViewWidget);
    widget_free(app->widget);

    view_dispatcher_free(app->view_dispatcher);
    scene_manager_free(app->scene_manager);

    furi_string_free(app->file_path);
    furi_string_free(app->pattern_text);

    furi_record_close(RECORD_DIALOGS);
    furi_record_close(RECORD_STORAGE);
    furi_record_close(RECORD_GUI);

    free(app);
}

int32_t croissant_app_main(void* p) {
    UNUSED(p);

    CroissantApp* app = croissant_app_alloc();

    scene_manager_next_scene(app->scene_manager, CroissantSceneStart);
    view_dispatcher_run(app->view_dispatcher);

    croissant_app_free(app);
    return 0;
}
