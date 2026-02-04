// scenes/croissant_scene_player.c
#include "../croissant_app.h"

void croissant_scene_player_on_enter(void* context) {
    CroissantApp* app = context;
    Widget* widget = app->widget;

    widget_reset(widget);
    widget_add_string_element(widget, 64, 12, AlignCenter, AlignTop, FontPrimary, "Player");
    widget_add_string_element(
        widget, 64, 32, AlignCenter, AlignCenter, FontSecondary,
        furi_string_get_cstr(app->file_path));

    view_dispatcher_switch_to_view(app->view_dispatcher, CroissantViewWidget);
}

bool croissant_scene_player_on_event(void* context, SceneManagerEvent event) {
    CroissantApp* app = context;
    bool consumed = false;

    if(event.type == SceneManagerEventTypeCustom) {
        // Handle OK -> Editor transition later
        UNUSED(app);
    }

    return consumed;
}

void croissant_scene_player_on_exit(void* context) {
    CroissantApp* app = context;
    widget_reset(app->widget);
}
