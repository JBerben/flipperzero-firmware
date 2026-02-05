#include "pet_model.h"
#include <furi.h>
#include <dolphin/dolphin.h>
#include <string.h>

PetGameState* pet_game_state_alloc(void) {
    PetGameState* state = malloc(sizeof(PetGameState));
    pet_game_state_reset(state);
    return state;
}

void pet_game_state_free(PetGameState* state) {
    furi_assert(state);
    free(state);
}

void pet_game_state_reset(PetGameState* state) {
    furi_assert(state);
    memset(state, 0, sizeof(PetGameState));

    // Initialize equipment slots to empty
    for(int i = 0; i < EquipSlotCount; i++) {
        state->equipped[i] = -1;
    }

    // Set default base stats
    state->base_health = 100;
    state->base_attack = 10;
    state->base_defense = 10;
    state->base_magic = 10;

    // Sync with Dolphin for initial level/mood
    pet_game_state_sync_dolphin(state);
}

void pet_game_state_sync_dolphin(PetGameState* state) {
    furi_assert(state);

    Dolphin* dolphin = furi_record_open(RECORD_DOLPHIN);
    DolphinStats stats = dolphin_stats(dolphin);
    furi_record_close(RECORD_DOLPHIN);

    state->level = stats.level;
    state->xp = stats.icounter;

    // Determine mood from butthurt (0-14 scale)
    if(stats.butthurt <= 4) {
        state->mood = MoodHappy;
    } else if(stats.butthurt <= 9) {
        state->mood = MoodOk;
    } else {
        state->mood = MoodAngry;
    }

    // Scale base stats by dolphin level
    state->base_health = 100 + (state->level - 1) * 50;
    state->base_attack = 10 + (state->level - 1) * 5;
    state->base_defense = 10 + (state->level - 1) * 5;
    state->base_magic = 10 + (state->level - 1) * 5;
}

int16_t pet_game_state_get_total_health(PetGameState* state) {
    furi_assert(state);
    int16_t total = state->base_health;

    for(int i = 0; i < EquipSlotCount; i++) {
        PetItem* item = pet_game_state_get_equipped(state, i);
        if(item) {
            total += item->health_bonus;
        }
    }
    return total;
}

int16_t pet_game_state_get_total_attack(PetGameState* state) {
    furi_assert(state);
    int16_t total = state->base_attack;

    for(int i = 0; i < EquipSlotCount; i++) {
        PetItem* item = pet_game_state_get_equipped(state, i);
        if(item) {
            total += item->attack_bonus;
        }
    }
    return total;
}

int16_t pet_game_state_get_total_defense(PetGameState* state) {
    furi_assert(state);
    int16_t total = state->base_defense;

    for(int i = 0; i < EquipSlotCount; i++) {
        PetItem* item = pet_game_state_get_equipped(state, i);
        if(item) {
            total += item->defense_bonus;
        }
    }
    return total;
}

int16_t pet_game_state_get_total_magic(PetGameState* state) {
    furi_assert(state);
    int16_t total = state->base_magic;

    for(int i = 0; i < EquipSlotCount; i++) {
        PetItem* item = pet_game_state_get_equipped(state, i);
        if(item) {
            total += item->magic_bonus;
        }
    }
    return total;
}

bool pet_game_state_equip_item(PetGameState* state, uint8_t inventory_index) {
    furi_assert(state);

    if(inventory_index >= state->inventory_count) {
        return false;
    }

    PetItem* item = &state->inventory[inventory_index];
    if(!item->is_valid) {
        return false;
    }

    // Check level requirement
    if(item->level_req > state->level) {
        return false;
    }

    PetEquipSlot slot = pet_item_type_to_slot(item->type);
    if(slot >= EquipSlotCount) {
        return false; // Consumables can't be equipped
    }

    // Unequip current item if any
    pet_game_state_unequip_slot(state, slot);

    // Equip new item
    state->equipped[slot] = (int8_t)inventory_index;
    return true;
}

bool pet_game_state_unequip_slot(PetGameState* state, PetEquipSlot slot) {
    furi_assert(state);

    if(slot >= EquipSlotCount) {
        return false;
    }

    state->equipped[slot] = -1;
    return true;
}

PetItem* pet_game_state_get_equipped(PetGameState* state, PetEquipSlot slot) {
    furi_assert(state);

    if(slot >= EquipSlotCount) {
        return NULL;
    }

    int8_t index = state->equipped[slot];
    if(index < 0 || index >= (int8_t)state->inventory_count) {
        return NULL;
    }

    PetItem* item = &state->inventory[index];
    return item->is_valid ? item : NULL;
}

bool pet_game_state_add_item(PetGameState* state, const PetItem* item) {
    furi_assert(state);
    furi_assert(item);

    if(state->inventory_count >= MAX_INVENTORY_ITEMS) {
        return false;
    }

    memcpy(&state->inventory[state->inventory_count], item, sizeof(PetItem));
    state->inventory[state->inventory_count].is_valid = true;
    state->inventory_count++;
    state->total_items_found++;
    return true;
}

bool pet_game_state_remove_item(PetGameState* state, uint8_t index) {
    furi_assert(state);

    if(index >= state->inventory_count) {
        return false;
    }

    // First, unequip if equipped
    for(int slot = 0; slot < EquipSlotCount; slot++) {
        if(state->equipped[slot] == (int8_t)index) {
            state->equipped[slot] = -1;
        } else if(state->equipped[slot] > (int8_t)index) {
            // Shift equipped indexes down
            state->equipped[slot]--;
        }
    }

    // Shift items down
    for(uint8_t i = index; i < state->inventory_count - 1; i++) {
        memcpy(&state->inventory[i], &state->inventory[i + 1], sizeof(PetItem));
    }

    state->inventory_count--;
    memset(&state->inventory[state->inventory_count], 0, sizeof(PetItem));
    return true;
}

bool pet_game_state_is_inventory_full(PetGameState* state) {
    furi_assert(state);
    return state->inventory_count >= MAX_INVENTORY_ITEMS;
}

bool pet_game_state_has_processed_nfc(PetGameState* state, uint32_t hash) {
    furi_assert(state);

    for(uint8_t i = 0; i < state->processed_nfc_count; i++) {
        if(state->processed_nfc_hashes[i] == hash) {
            return true;
        }
    }
    return false;
}

bool pet_game_state_add_processed_nfc(PetGameState* state, uint32_t hash) {
    furi_assert(state);

    if(state->processed_nfc_count >= MAX_PROCESSED_NFC) {
        // Remove oldest entry
        for(uint8_t i = 0; i < MAX_PROCESSED_NFC - 1; i++) {
            state->processed_nfc_hashes[i] = state->processed_nfc_hashes[i + 1];
        }
        state->processed_nfc_count = MAX_PROCESSED_NFC - 1;
    }

    state->processed_nfc_hashes[state->processed_nfc_count] = hash;
    state->processed_nfc_count++;
    return true;
}

const char* pet_item_type_to_string(PetItemType type) {
    switch(type) {
    case ItemTypeWeapon:
        return "Weapon";
    case ItemTypeHelmet:
        return "Helmet";
    case ItemTypeArmor:
        return "Armor";
    case ItemTypeBoots:
        return "Boots";
    case ItemTypeAccessory:
        return "Accessory";
    case ItemTypeConsumable:
        return "Consumable";
    default:
        return "Unknown";
    }
}

const char* pet_item_rarity_to_string(PetItemRarity rarity) {
    switch(rarity) {
    case RarityCommon:
        return "Common";
    case RarityUncommon:
        return "Uncommon";
    case RarityRare:
        return "Rare";
    case RarityEpic:
        return "Epic";
    case RarityLegendary:
        return "Legendary";
    default:
        return "Unknown";
    }
}

const char* pet_mood_to_string(PetMood mood) {
    switch(mood) {
    case MoodHappy:
        return "Happy";
    case MoodOk:
        return "Ok";
    case MoodAngry:
        return "Angry";
    default:
        return "Unknown";
    }
}

const char* pet_equip_slot_to_string(PetEquipSlot slot) {
    switch(slot) {
    case EquipSlotWeapon:
        return "Weapon";
    case EquipSlotHelmet:
        return "Helmet";
    case EquipSlotArmor:
        return "Armor";
    case EquipSlotBoots:
        return "Boots";
    case EquipSlotAccessory:
        return "Accessory";
    default:
        return "Unknown";
    }
}

PetEquipSlot pet_item_type_to_slot(PetItemType type) {
    switch(type) {
    case ItemTypeWeapon:
        return EquipSlotWeapon;
    case ItemTypeHelmet:
        return EquipSlotHelmet;
    case ItemTypeArmor:
        return EquipSlotArmor;
    case ItemTypeBoots:
        return EquipSlotBoots;
    case ItemTypeAccessory:
        return EquipSlotAccessory;
    default:
        return EquipSlotCount; // Invalid
    }
}
