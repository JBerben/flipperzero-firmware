#pragma once

#include "pet_model.h"

// Item name prefixes by rarity
static const char* const item_prefix_common[] = {
    "Worn",
    "Old",
    "Basic",
    "Simple",
    "Plain",
};
#define ITEM_PREFIX_COMMON_COUNT 5

static const char* const item_prefix_uncommon[] = {
    "Sturdy",
    "Solid",
    "Fine",
    "Polished",
    "Refined",
};
#define ITEM_PREFIX_UNCOMMON_COUNT 5

static const char* const item_prefix_rare[] = {
    "Gleaming",
    "Enchanted",
    "Mystical",
    "Superior",
    "Masterwork",
};
#define ITEM_PREFIX_RARE_COUNT 5

static const char* const item_prefix_epic[] = {
    "Radiant",
    "Ethereal",
    "Arcane",
    "Legendary",
    "Divine",
};
#define ITEM_PREFIX_EPIC_COUNT 5

static const char* const item_prefix_legendary[] = {
    "Cosmic",
    "Mythic",
    "Celestial",
    "Primordial",
    "Transcendent",
};
#define ITEM_PREFIX_LEGENDARY_COUNT 5

// Item base names by type
static const char* const weapon_names[] = {
    "Sword",
    "Dagger",
    "Staff",
    "Wand",
    "Axe",
    "Mace",
    "Bow",
    "Spear",
};
#define WEAPON_NAMES_COUNT 8

static const char* const helmet_names[] = {
    "Helm",
    "Cap",
    "Hood",
    "Crown",
    "Circlet",
    "Mask",
};
#define HELMET_NAMES_COUNT 6

static const char* const armor_names[] = {
    "Chestplate",
    "Robe",
    "Tunic",
    "Chainmail",
    "Breastplate",
    "Vest",
};
#define ARMOR_NAMES_COUNT 6

static const char* const boots_names[] = {
    "Boots",
    "Sandals",
    "Greaves",
    "Shoes",
    "Treads",
    "Sabatons",
};
#define BOOTS_NAMES_COUNT 6

static const char* const accessory_names[] = {
    "Ring",
    "Amulet",
    "Charm",
    "Pendant",
    "Bracelet",
    "Talisman",
};
#define ACCESSORY_NAMES_COUNT 6

// Rarity drop rates (cumulative percentages out of 100)
// Common: 50%, Uncommon: 30%, Rare: 15%, Epic: 4%, Legendary: 1%
static const uint8_t rarity_thresholds[] = {
    50,  // Common (0-49)
    80,  // Uncommon (50-79)
    95,  // Rare (80-94)
    99,  // Epic (95-98)
    100, // Legendary (99)
};

// Mood bonus for rarity rolls (added to roll if happy, subtracted if angry)
#define MOOD_HAPPY_RARITY_BONUS 5
#define MOOD_ANGRY_RARITY_PENALTY 10

// Base stat ranges by rarity (min, max)
typedef struct {
    int16_t stat_min;
    int16_t stat_max;
    int16_t bonus_stat_min;
    int16_t bonus_stat_max;
} RarityStatRange;

static const RarityStatRange rarity_stat_ranges[] = {
    {1, 3, 0, 1},     // Common
    {3, 6, 1, 2},     // Uncommon
    {6, 12, 2, 4},    // Rare
    {12, 20, 4, 8},   // Epic
    {20, 35, 8, 15},  // Legendary
};

// Stat multipliers by item type
// Attack, Defense, Health, Magic
typedef struct {
    float attack_mult;
    float defense_mult;
    float health_mult;
    float magic_mult;
} ItemTypeStatMult;

static const ItemTypeStatMult item_type_stats[] = {
    {1.5f, 0.0f, 0.0f, 0.5f},  // Weapon: high attack, some magic
    {0.0f, 1.0f, 0.5f, 0.5f},  // Helmet: defense, some health/magic
    {0.0f, 1.2f, 1.0f, 0.0f},  // Armor: high defense, health
    {0.0f, 0.8f, 0.0f, 0.0f},  // Boots: moderate defense
    {0.3f, 0.3f, 0.3f, 1.2f},  // Accessory: balanced, high magic
    {0.0f, 0.0f, 0.0f, 0.0f},  // Consumable: no stats
};
