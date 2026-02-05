#include "../pet_rpg_app_i.h"
#include "../helpers/save_manager.h"

typedef enum {
    ItemDetailEventEquip,
    ItemDetailEventUnequip,
    ItemDetailEventDiscard,
} ItemDetailEvent;

static void pet_rpg_scene_item_detail_button_callback(
    GuiButtonType button_type,
    InputType input_type,
    void* context) {
    PetRpgApp* app = context;
    if(input_type == InputTypeShort) {
        if(button_type == GuiButtonTypeLeft) {
            view_dispatcher_send_custom_event(app->view_dispatcher, ItemDetailEventDiscard);
        } else if(button_type == GuiButtonTypeCenter) {
            // Check if equipped to determine action
            uint8_t item_index =
                scene_manager_get_scene_state(app->scene_manager, PetRpgSceneItemDetail);
            PetGameState* state = app->game_state;

            bool is_equipped = false;
            for(int slot = 0; slot < EquipSlotCount; slot++) {
                if(state->equipped[slot] == (int8_t)item_index) {
                    is_equipped = true;
                    break;
                }
            }

            if(is_equipped) {
                view_dispatcher_send_custom_event(app->view_dispatcher, ItemDetailEventUnequip);
            } else {
                view_dispatcher_send_custom_event(app->view_dispatcher, ItemDetailEventEquip);
            }
        }
    }
}

void pet_rpg_scene_item_detail_on_enter(void* context) {
    PetRpgApp* app = context;
    Widget* widget = app->widget;
    PetGameState* state = app->game_state;

    uint8_t item_index = scene_manager_get_scene_state(app->scene_manager, PetRpgSceneItemDetail);

    if(item_index >= state->inventory_count) {
        scene_manager_previous_scene(app->scene_manager);
        return;
    }

    PetItem* item = &state->inventory[item_index];
    if(!item->is_valid) {
        scene_manager_previous_scene(app->scene_manager);
        return;
    }

    widget_reset(widget);

    // Check if equipped
    bool is_equipped = false;
    for(int slot = 0; slot < EquipSlotCount; slot++) {
        if(state->equipped[slot] == (int8_t)item_index) {
            is_equipped = true;
            break;
        }
    }

    // Build item detail display
    furi_string_reset(app->temp_str);
    furi_string_printf(
        app->temp_str,
        "%s\n"
        "%s %s\n"
        "Lvl Req: %d\n"
        "\n"
        "ATK: %+d  DEF: %+d\n"
        "HP: %+d   MAG: %+d",
        item->name,
        pet_item_rarity_to_string(item->rarity),
        pet_item_type_to_string(item->type),
        item->level_req,
        item->attack_bonus,
        item->defense_bonus,
        item->health_bonus,
        item->magic_bonus);

    widget_add_text_scroll_element(widget, 0, 0, 128, 44, furi_string_get_cstr(app->temp_str));

    // Add buttons
    widget_add_button_element(
        widget, GuiButtonTypeLeft, "Discard", pet_rpg_scene_item_detail_button_callback, app);

    if(item->type != ItemTypeConsumable) {
        if(is_equipped) {
            widget_add_button_element(
                widget, GuiButtonTypeCenter, "Unequip", pet_rpg_scene_item_detail_button_callback, app);
        } else if(item->level_req <= state->level) {
            widget_add_button_element(
                widget, GuiButtonTypeCenter, "Equip", pet_rpg_scene_item_detail_button_callback, app);
        }
    }

    view_dispatcher_switch_to_view(app->view_dispatcher, PetRpgAppViewWidget);
}

bool pet_rpg_scene_item_detail_on_event(void* context, SceneManagerEvent event) {
    PetRpgApp* app = context;
    PetGameState* state = app->game_state;
    bool consumed = false;

    if(event.type == SceneManagerEventTypeCustom) {
        uint8_t item_index =
            scene_manager_get_scene_state(app->scene_manager, PetRpgSceneItemDetail);

        switch(event.event) {
        case ItemDetailEventEquip:
            if(pet_game_state_equip_item(state, item_index)) {
                save_manager_save(app->storage, state);
                notification_message(app->notifications, &sequence_single_vibro);
            }
            scene_manager_previous_scene(app->scene_manager);
            consumed = true;
            break;

        case ItemDetailEventUnequip: {
            PetItem* item = &state->inventory[item_index];
            PetEquipSlot slot = pet_item_type_to_slot(item->type);
            if(pet_game_state_unequip_slot(state, slot)) {
                save_manager_save(app->storage, state);
            }
            scene_manager_previous_scene(app->scene_manager);
            consumed = true;
            break;
        }

        case ItemDetailEventDiscard:
            pet_game_state_remove_item(state, item_index);
            save_manager_save(app->storage, state);
            scene_manager_previous_scene(app->scene_manager);
            consumed = true;
            break;
        }
    }

    return consumed;
}

void pet_rpg_scene_item_detail_on_exit(void* context) {
    PetRpgApp* app = context;
    widget_reset(app->widget);
}
