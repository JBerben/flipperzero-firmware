#include "save_manager.h"
#include <flipper_format/flipper_format.h>
#include <furi.h>

#define TAG "PetRPGSave"

bool save_manager_save(Storage* storage, PetGameState* state) {
    furi_assert(storage);
    furi_assert(state);

    bool success = false;
    FlipperFormat* file = flipper_format_file_alloc(storage);

    do {
        if(!flipper_format_file_open_always(file, PET_RPG_SAVE_FILE)) {
            FURI_LOG_E(TAG, "Failed to open save file for writing");
            break;
        }

        // Write header
        if(!flipper_format_write_header_cstr(file, "Flipper Pet RPG Save", PET_RPG_SAVE_VERSION)) {
            FURI_LOG_E(TAG, "Failed to write header");
            break;
        }

        // Write basic stats
        uint32_t temp32;
        temp32 = state->gold;
        if(!flipper_format_write_uint32(file, "Gold", &temp32, 1)) break;

        temp32 = state->inventory_count;
        if(!flipper_format_write_uint32(file, "InventoryCount", &temp32, 1)) break;

        temp32 = state->total_items_found;
        if(!flipper_format_write_uint32(file, "TotalItemsFound", &temp32, 1)) break;

        // Write equipment slots
        for(int i = 0; i < EquipSlotCount; i++) {
            char key[32];
            snprintf(key, sizeof(key), "Equipped%d", i);
            int32_t slot_val = state->equipped[i];
            if(!flipper_format_write_int32(file, key, &slot_val, 1)) break;
        }

        // Write inventory items
        for(uint8_t i = 0; i < state->inventory_count; i++) {
            PetItem* item = &state->inventory[i];
            char key[32];

            snprintf(key, sizeof(key), "Item%dName", i);
            if(!flipper_format_write_string_cstr(file, key, item->name)) break;

            snprintf(key, sizeof(key), "Item%dType", i);
            temp32 = item->type;
            if(!flipper_format_write_uint32(file, key, &temp32, 1)) break;

            snprintf(key, sizeof(key), "Item%dRarity", i);
            temp32 = item->rarity;
            if(!flipper_format_write_uint32(file, key, &temp32, 1)) break;

            snprintf(key, sizeof(key), "Item%dStats", i);
            int32_t stats[4] = {
                item->attack_bonus, item->defense_bonus, item->health_bonus, item->magic_bonus};
            if(!flipper_format_write_int32(file, key, stats, 4)) break;

            snprintf(key, sizeof(key), "Item%dLevelReq", i);
            temp32 = item->level_req;
            if(!flipper_format_write_uint32(file, key, &temp32, 1)) break;
        }

        // Write processed NFC hashes
        temp32 = state->processed_nfc_count;
        if(!flipper_format_write_uint32(file, "ProcessedNfcCount", &temp32, 1)) break;

        if(state->processed_nfc_count > 0) {
            if(!flipper_format_write_uint32(
                   file, "ProcessedNfcHashes", state->processed_nfc_hashes, state->processed_nfc_count))
                break;
        }

        success = true;
    } while(false);

    flipper_format_file_close(file);
    flipper_format_free(file);

    if(success) {
        FURI_LOG_I(TAG, "Game saved successfully");
    }

    return success;
}

bool save_manager_load(Storage* storage, PetGameState* state) {
    furi_assert(storage);
    furi_assert(state);

    bool success = false;
    FlipperFormat* file = flipper_format_file_alloc(storage);
    FuriString* temp_str = furi_string_alloc();

    do {
        if(!flipper_format_file_open_existing(file, PET_RPG_SAVE_FILE)) {
            FURI_LOG_I(TAG, "No save file found");
            break;
        }

        // Read and verify header
        uint32_t version;
        if(!flipper_format_read_header(file, temp_str, &version)) {
            FURI_LOG_E(TAG, "Failed to read header");
            break;
        }

        if(version != PET_RPG_SAVE_VERSION) {
            FURI_LOG_W(TAG, "Save version mismatch: %lu vs %d", version, PET_RPG_SAVE_VERSION);
            // For now, just skip old saves
            break;
        }

        // Reset state first
        pet_game_state_reset(state);

        // Read basic stats
        uint32_t temp32;
        if(!flipper_format_read_uint32(file, "Gold", &temp32, 1)) break;
        state->gold = temp32;

        if(!flipper_format_read_uint32(file, "InventoryCount", &temp32, 1)) break;
        uint8_t inventory_count = (uint8_t)temp32;

        if(!flipper_format_read_uint32(file, "TotalItemsFound", &temp32, 1)) break;
        state->total_items_found = temp32;

        // Read equipment slots
        for(int i = 0; i < EquipSlotCount; i++) {
            char key[32];
            snprintf(key, sizeof(key), "Equipped%d", i);
            int32_t slot_val;
            if(!flipper_format_read_int32(file, key, &slot_val, 1)) break;
            state->equipped[i] = (int8_t)slot_val;
        }

        // Read inventory items
        for(uint8_t i = 0; i < inventory_count; i++) {
            PetItem item;
            memset(&item, 0, sizeof(PetItem));
            char key[32];

            snprintf(key, sizeof(key), "Item%dName", i);
            if(!flipper_format_read_string(file, key, temp_str)) break;
            strncpy(item.name, furi_string_get_cstr(temp_str), MAX_ITEM_NAME_LEN - 1);

            snprintf(key, sizeof(key), "Item%dType", i);
            if(!flipper_format_read_uint32(file, key, &temp32, 1)) break;
            item.type = (PetItemType)temp32;

            snprintf(key, sizeof(key), "Item%dRarity", i);
            if(!flipper_format_read_uint32(file, key, &temp32, 1)) break;
            item.rarity = (PetItemRarity)temp32;

            snprintf(key, sizeof(key), "Item%dStats", i);
            int32_t stats[4];
            if(!flipper_format_read_int32(file, key, stats, 4)) break;
            item.attack_bonus = (int16_t)stats[0];
            item.defense_bonus = (int16_t)stats[1];
            item.health_bonus = (int16_t)stats[2];
            item.magic_bonus = (int16_t)stats[3];

            snprintf(key, sizeof(key), "Item%dLevelReq", i);
            if(!flipper_format_read_uint32(file, key, &temp32, 1)) break;
            item.level_req = (uint8_t)temp32;

            item.is_valid = true;
            state->inventory[state->inventory_count++] = item;
        }

        // Read processed NFC hashes
        if(!flipper_format_read_uint32(file, "ProcessedNfcCount", &temp32, 1)) break;
        state->processed_nfc_count = (uint8_t)temp32;

        if(state->processed_nfc_count > 0) {
            if(!flipper_format_read_uint32(
                   file, "ProcessedNfcHashes", state->processed_nfc_hashes, state->processed_nfc_count))
                break;
        }

        // Sync with current Dolphin stats
        pet_game_state_sync_dolphin(state);

        success = true;
    } while(false);

    furi_string_free(temp_str);
    flipper_format_file_close(file);
    flipper_format_free(file);

    if(success) {
        FURI_LOG_I(TAG, "Game loaded successfully");
    }

    return success;
}

bool save_manager_exists(Storage* storage) {
    furi_assert(storage);
    return storage_file_exists(storage, PET_RPG_SAVE_FILE);
}

bool save_manager_delete(Storage* storage) {
    furi_assert(storage);
    return storage_simply_remove(storage, PET_RPG_SAVE_FILE);
}
