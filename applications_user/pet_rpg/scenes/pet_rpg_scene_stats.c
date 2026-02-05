#include "../pet_rpg_app_i.h"

void pet_rpg_scene_stats_on_enter(void* context) {
    PetRpgApp* app = context;
    Widget* widget = app->widget;
    PetGameState* state = app->game_state;

    // Sync with Dolphin to get latest stats
    pet_game_state_sync_dolphin(state);

    widget_reset(widget);

    // Build stats display
    furi_string_reset(app->temp_str);
    furi_string_printf(
        app->temp_str,
        "Level: %d  XP: %lu\n"
        "Mood: %s\n"
        "\n"
        "HP: %d  ATK: %d\n"
        "DEF: %d  MAG: %d\n"
        "\n"
        "Gold: %lu\n"
        "Items: %d/%d",
        state->level,
        state->xp,
        pet_mood_to_string(state->mood),
        pet_game_state_get_total_health(state),
        pet_game_state_get_total_attack(state),
        pet_game_state_get_total_defense(state),
        pet_game_state_get_total_magic(state),
        state->gold,
        state->inventory_count,
        MAX_INVENTORY_ITEMS);

    widget_add_text_scroll_element(widget, 0, 0, 128, 64, furi_string_get_cstr(app->temp_str));

    view_dispatcher_switch_to_view(app->view_dispatcher, PetRpgAppViewWidget);
}

bool pet_rpg_scene_stats_on_event(void* context, SceneManagerEvent event) {
    UNUSED(context);
    UNUSED(event);
    return false;
}

void pet_rpg_scene_stats_on_exit(void* context) {
    PetRpgApp* app = context;
    widget_reset(app->widget);
}
