#pragma once

#include <stdint.h>
#include <stdbool.h>

#define MAX_INVENTORY_ITEMS 50
#define MAX_PROCESSED_NFC   100
#define MAX_ITEM_NAME_LEN   32

typedef enum {
    ItemTypeWeapon,
    ItemTypeHelmet,
    ItemTypeArmor,
    ItemTypeBoots,
    ItemTypeAccessory,
    ItemTypeConsumable,
    ItemTypeCount,
} PetItemType;

typedef enum {
    RarityCommon,
    RarityUncommon,
    RarityRare,
    RarityEpic,
    RarityLegendary,
    RarityCount,
} PetItemRarity;

typedef enum {
    MoodHappy,
    MoodOk,
    MoodAngry,
} PetMood;

typedef enum {
    EquipSlotWeapon,
    EquipSlotHelmet,
    EquipSlotArmor,
    EquipSlotBoots,
    EquipSlotAccessory,
    EquipSlotCount,
} PetEquipSlot;

typedef struct {
    char name[MAX_ITEM_NAME_LEN];
    PetItemType type;
    PetItemRarity rarity;
    int16_t attack_bonus;
    int16_t defense_bonus;
    int16_t health_bonus;
    int16_t magic_bonus;
    uint8_t level_req;
    bool is_valid;
} PetItem;

typedef struct {
    // Base stats (derived from Dolphin)
    uint8_t level;
    uint32_t xp;
    PetMood mood;

    // RPG stats
    int16_t base_health;
    int16_t base_attack;
    int16_t base_defense;
    int16_t base_magic;

    // Inventory
    uint32_t gold;
    PetItem inventory[MAX_INVENTORY_ITEMS];
    uint8_t inventory_count;

    // Equipment (indexes into inventory, -1 = empty)
    int8_t equipped[EquipSlotCount];

    // NFC tracking
    uint32_t processed_nfc_hashes[MAX_PROCESSED_NFC];
    uint8_t processed_nfc_count;
    uint32_t total_items_found;
} PetGameState;

// Allocate and initialize game state
PetGameState* pet_game_state_alloc(void);

// Free game state
void pet_game_state_free(PetGameState* state);

// Reset to default values
void pet_game_state_reset(PetGameState* state);

// Update stats from Dolphin
void pet_game_state_sync_dolphin(PetGameState* state);

// Calculate total stats including equipment
int16_t pet_game_state_get_total_health(PetGameState* state);
int16_t pet_game_state_get_total_attack(PetGameState* state);
int16_t pet_game_state_get_total_defense(PetGameState* state);
int16_t pet_game_state_get_total_magic(PetGameState* state);

// Equipment management
bool pet_game_state_equip_item(PetGameState* state, uint8_t inventory_index);
bool pet_game_state_unequip_slot(PetGameState* state, PetEquipSlot slot);
PetItem* pet_game_state_get_equipped(PetGameState* state, PetEquipSlot slot);

// Inventory management
bool pet_game_state_add_item(PetGameState* state, const PetItem* item);
bool pet_game_state_remove_item(PetGameState* state, uint8_t index);
bool pet_game_state_is_inventory_full(PetGameState* state);

// NFC tracking
bool pet_game_state_has_processed_nfc(PetGameState* state, uint32_t hash);
bool pet_game_state_add_processed_nfc(PetGameState* state, uint32_t hash);

// Helper functions
const char* pet_item_type_to_string(PetItemType type);
const char* pet_item_rarity_to_string(PetItemRarity rarity);
const char* pet_mood_to_string(PetMood mood);
const char* pet_equip_slot_to_string(PetEquipSlot slot);
PetEquipSlot pet_item_type_to_slot(PetItemType type);
