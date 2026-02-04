// scenes/croissant_scene_editor.c
#include "../croissant_app.h"

void croissant_scene_editor_on_enter(void* context) {
    CroissantApp* app = context;
    Widget* widget = app->widget;

    widget_reset(widget);
    widget_add_string_element(widget, 64, 32, AlignCenter, AlignCenter, FontPrimary, "Editor");

    view_dispatcher_switch_to_view(app->view_dispatcher, CroissantViewWidget);
}

bool croissant_scene_editor_on_event(void* context, SceneManagerEvent event) {
    UNUSED(context);
    UNUSED(event);
    return false;
}

void croissant_scene_editor_on_exit(void* context) {
    CroissantApp* app = context;
    widget_reset(app->widget);
}
