#include "../pet_rpg_app_i.h"

static void pet_rpg_scene_equipment_callback(void* context, uint32_t index) {
    PetRpgApp* app = context;
    view_dispatcher_send_custom_event(app->view_dispatcher, index);
}

void pet_rpg_scene_equipment_on_enter(void* context) {
    PetRpgApp* app = context;
    Submenu* submenu = app->submenu;
    PetGameState* state = app->game_state;

    for(int slot = 0; slot < EquipSlotCount; slot++) {
        PetItem* item = pet_game_state_get_equipped(state, slot);

        furi_string_reset(app->temp_str);
        furi_string_printf(app->temp_str, "%s: ", pet_equip_slot_to_string(slot));

        if(item) {
            furi_string_cat_str(app->temp_str, item->name);
        } else {
            furi_string_cat_str(app->temp_str, "(empty)");
        }

        submenu_add_item(
            submenu, furi_string_get_cstr(app->temp_str), slot, pet_rpg_scene_equipment_callback, app);
    }

    submenu_set_selected_item(
        submenu, scene_manager_get_scene_state(app->scene_manager, PetRpgSceneEquipment));

    view_dispatcher_switch_to_view(app->view_dispatcher, PetRpgAppViewSubmenu);
}

bool pet_rpg_scene_equipment_on_event(void* context, SceneManagerEvent event) {
    PetRpgApp* app = context;
    PetGameState* state = app->game_state;
    bool consumed = false;

    if(event.type == SceneManagerEventTypeCustom) {
        PetEquipSlot slot = (PetEquipSlot)event.event;
        scene_manager_set_scene_state(app->scene_manager, PetRpgSceneEquipment, event.event);

        PetItem* equipped = pet_game_state_get_equipped(state, slot);

        if(equipped) {
            // Unequip current item
            pet_game_state_unequip_slot(state, slot);
            // Refresh the view
            scene_manager_previous_scene(app->scene_manager);
            scene_manager_next_scene(app->scene_manager, PetRpgSceneEquipment);
            consumed = true;
        } else {
            // Find items that can go in this slot
            bool found_equippable = false;
            for(uint8_t i = 0; i < state->inventory_count; i++) {
                PetItem* item = &state->inventory[i];
                if(!item->is_valid) continue;

                PetEquipSlot item_slot = pet_item_type_to_slot(item->type);
                if(item_slot == slot) {
                    // Check if not already equipped
                    bool is_equipped = false;
                    for(int s = 0; s < EquipSlotCount; s++) {
                        if(state->equipped[s] == (int8_t)i) {
                            is_equipped = true;
                            break;
                        }
                    }

                    if(!is_equipped && item->level_req <= state->level) {
                        // Equip first matching item
                        pet_game_state_equip_item(state, i);
                        found_equippable = true;
                        break;
                    }
                }
            }

            if(found_equippable) {
                // Refresh view
                scene_manager_previous_scene(app->scene_manager);
                scene_manager_next_scene(app->scene_manager, PetRpgSceneEquipment);
            }
            consumed = true;
        }
    }

    return consumed;
}

void pet_rpg_scene_equipment_on_exit(void* context) {
    PetRpgApp* app = context;
    submenu_reset(app->submenu);
}
