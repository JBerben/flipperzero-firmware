#include "../pet_rpg_app_i.h"
#include "../helpers/nfc_parser.h"
#include "../helpers/save_manager.h"
#include "../models/item_generator.h"

#define MAX_NFC_FILES 50

typedef enum {
    ScanEventScanComplete,
    ScanEventNoNewItems,
    ScanEventInventoryFull,
    ScanEventNoNfcFiles,
} ScanEvent;

void pet_rpg_scene_scan_on_enter(void* context) {
    PetRpgApp* app = context;
    Widget* widget = app->widget;
    PetGameState* state = app->game_state;

    widget_reset(widget);

    // Scan NFC folder
    FuriString* filenames[MAX_NFC_FILES];
    uint32_t file_count = nfc_parser_scan_folder(app->storage, filenames, MAX_NFC_FILES);

    if(file_count == 0) {
        widget_add_string_element(
            widget, 64, 20, AlignCenter, AlignCenter, FontPrimary, "No NFC Files");
        widget_add_string_element(
            widget, 64, 35, AlignCenter, AlignCenter, FontSecondary, "Scan some cards first!");
        view_dispatcher_switch_to_view(app->view_dispatcher, PetRpgAppViewWidget);
        return;
    }

    // Process each NFC file
    uint32_t new_items = 0;
    uint32_t duplicate_items = 0;
    PetItem last_item;
    memset(&last_item, 0, sizeof(PetItem));

    for(uint32_t i = 0; i < file_count; i++) {
        if(pet_game_state_is_inventory_full(state)) {
            break;
        }

        NfcFileInfo info;
        if(!nfc_parser_read_uid(app->storage, furi_string_get_cstr(filenames[i]), &info)) {
            continue;
        }

        if(info.uid_len == 0) {
            continue;
        }

        // Generate hash from UID
        uint32_t hash = item_generator_hash_uid(info.uid, info.uid_len);

        // Check if already processed
        if(pet_game_state_has_processed_nfc(state, hash)) {
            duplicate_items++;
            continue;
        }

        // Generate item
        PetItem item = item_generator_create(hash, state->level, state->mood);

        // Add to inventory
        if(pet_game_state_add_item(state, &item)) {
            pet_game_state_add_processed_nfc(state, hash);
            memcpy(&last_item, &item, sizeof(PetItem));
            new_items++;

            // Award gold based on rarity
            uint32_t gold_reward = 10 * (item.rarity + 1);
            state->gold += gold_reward;
        }
    }

    // Free filenames
    nfc_parser_free_filenames(filenames, file_count);

    // Save game after scanning
    save_manager_save(app->storage, state);

    // Display results
    if(new_items > 0) {
        // Play success notification
        notification_message(app->notifications, &sequence_success);

        furi_string_reset(app->temp_str);
        furi_string_printf(app->temp_str, "Found %lu new item(s)!", new_items);

        widget_add_string_element(
            widget, 64, 5, AlignCenter, AlignTop, FontPrimary, furi_string_get_cstr(app->temp_str));

        // Show last item found
        furi_string_reset(app->temp_str);
        furi_string_printf(
            app->temp_str,
            "Latest:\n%s\n[%s %s]\n\nATK:%+d DEF:%+d\nHP:%+d MAG:%+d",
            last_item.name,
            pet_item_rarity_to_string(last_item.rarity),
            pet_item_type_to_string(last_item.type),
            last_item.attack_bonus,
            last_item.defense_bonus,
            last_item.health_bonus,
            last_item.magic_bonus);

        widget_add_text_scroll_element(
            widget, 0, 16, 128, 48, furi_string_get_cstr(app->temp_str));
    } else if(duplicate_items > 0) {
        widget_add_string_element(
            widget, 64, 20, AlignCenter, AlignCenter, FontPrimary, "No New Items");
        widget_add_string_element(
            widget, 64, 35, AlignCenter, AlignCenter, FontSecondary, "All cards processed!");
    } else if(pet_game_state_is_inventory_full(state)) {
        widget_add_string_element(
            widget, 64, 20, AlignCenter, AlignCenter, FontPrimary, "Inventory Full!");
        widget_add_string_element(
            widget, 64, 35, AlignCenter, AlignCenter, FontSecondary, "Discard items first");
    } else {
        widget_add_string_element(
            widget, 64, 20, AlignCenter, AlignCenter, FontPrimary, "No Valid Cards");
        widget_add_string_element(
            widget, 64, 35, AlignCenter, AlignCenter, FontSecondary, "Scan cards with UIDs");
    }

    view_dispatcher_switch_to_view(app->view_dispatcher, PetRpgAppViewWidget);
}

bool pet_rpg_scene_scan_on_event(void* context, SceneManagerEvent event) {
    UNUSED(context);
    UNUSED(event);
    return false;
}

void pet_rpg_scene_scan_on_exit(void* context) {
    PetRpgApp* app = context;
    widget_reset(app->widget);
}
