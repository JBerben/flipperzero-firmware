#include "../pet_rpg_app_i.h"

static void pet_rpg_scene_inventory_callback(void* context, uint32_t index) {
    PetRpgApp* app = context;
    view_dispatcher_send_custom_event(app->view_dispatcher, index);
}

void pet_rpg_scene_inventory_on_enter(void* context) {
    PetRpgApp* app = context;
    Submenu* submenu = app->submenu;
    PetGameState* state = app->game_state;

    if(state->inventory_count == 0) {
        submenu_add_item(submenu, "(No items)", 0xFF, NULL, NULL);
    } else {
        for(uint8_t i = 0; i < state->inventory_count; i++) {
            PetItem* item = &state->inventory[i];
            if(!item->is_valid) continue;

            // Check if equipped
            bool is_equipped = false;
            for(int slot = 0; slot < EquipSlotCount; slot++) {
                if(state->equipped[slot] == (int8_t)i) {
                    is_equipped = true;
                    break;
                }
            }

            // Format item name with rarity indicator and equipped status
            furi_string_reset(app->temp_str);
            const char* rarity_symbol = "";
            switch(item->rarity) {
            case RarityCommon:
                rarity_symbol = "";
                break;
            case RarityUncommon:
                rarity_symbol = "+";
                break;
            case RarityRare:
                rarity_symbol = "++";
                break;
            case RarityEpic:
                rarity_symbol = "+++";
                break;
            case RarityLegendary:
                rarity_symbol = "****";
                break;
            default:
                break;
            }

            if(is_equipped) {
                furi_string_printf(app->temp_str, "[E] %s %s", rarity_symbol, item->name);
            } else {
                furi_string_printf(app->temp_str, "%s %s", rarity_symbol, item->name);
            }

            submenu_add_item(
                submenu, furi_string_get_cstr(app->temp_str), i, pet_rpg_scene_inventory_callback, app);
        }
    }

    // Restore selected position
    submenu_set_selected_item(
        submenu, scene_manager_get_scene_state(app->scene_manager, PetRpgSceneInventory));

    view_dispatcher_switch_to_view(app->view_dispatcher, PetRpgAppViewSubmenu);
}

bool pet_rpg_scene_inventory_on_event(void* context, SceneManagerEvent event) {
    PetRpgApp* app = context;
    bool consumed = false;

    if(event.type == SceneManagerEventTypeCustom) {
        if(event.event < app->game_state->inventory_count) {
            // Save selected item index and go to detail view
            scene_manager_set_scene_state(app->scene_manager, PetRpgSceneInventory, event.event);
            scene_manager_set_scene_state(app->scene_manager, PetRpgSceneItemDetail, event.event);
            scene_manager_next_scene(app->scene_manager, PetRpgSceneItemDetail);
            consumed = true;
        }
    }

    return consumed;
}

void pet_rpg_scene_inventory_on_exit(void* context) {
    PetRpgApp* app = context;
    submenu_reset(app->submenu);
}
