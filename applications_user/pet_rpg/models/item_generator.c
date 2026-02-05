#include "item_generator.h"
#include "item_database.h"
#include <furi.h>
#include <stdio.h>
#include <string.h>

// Simple PRNG using seed
static uint32_t prng_state;

static void prng_seed(uint32_t seed) {
    prng_state = seed;
}

static uint32_t prng_next(void) {
    // Linear congruential generator
    prng_state = prng_state * 1103515245 + 12345;
    return (prng_state >> 16) & 0x7FFF;
}

static uint32_t prng_range(uint32_t min, uint32_t max) {
    if(min >= max) return min;
    return min + (prng_next() % (max - min + 1));
}

uint32_t item_generator_hash_uid(const uint8_t* uid, size_t uid_len) {
    // DJB2 hash algorithm
    uint32_t hash = 5381;
    for(size_t i = 0; i < uid_len; i++) {
        hash = ((hash << 5) + hash) + uid[i];
    }
    return hash;
}

static PetItemRarity determine_rarity(uint8_t pet_level, PetMood mood) {
    int32_t roll = (int32_t)prng_range(0, 99);

    // Apply mood modifier
    if(mood == MoodHappy) {
        roll += MOOD_HAPPY_RARITY_BONUS;
    } else if(mood == MoodAngry) {
        roll -= MOOD_ANGRY_RARITY_PENALTY;
    }

    // Apply level bonus (higher level = slightly better loot)
    roll += (pet_level - 1) * 3;

    // Clamp roll
    if(roll < 0) roll = 0;
    if(roll > 99) roll = 99;

    // Determine rarity (higher roll = rarer)
    // We want higher rolls to give better items, so invert the check
    if(roll >= 99) return RarityLegendary;
    if(roll >= 95) return RarityEpic;
    if(roll >= 80) return RarityRare;
    if(roll >= 50) return RarityUncommon;
    return RarityCommon;
}

static PetItemType determine_type(void) {
    // Equal chance for each equippable type
    return (PetItemType)prng_range(0, ItemTypeAccessory);
}

static const char* get_prefix(PetItemRarity rarity) {
    uint32_t index;
    switch(rarity) {
    case RarityCommon:
        index = prng_range(0, ITEM_PREFIX_COMMON_COUNT - 1);
        return item_prefix_common[index];
    case RarityUncommon:
        index = prng_range(0, ITEM_PREFIX_UNCOMMON_COUNT - 1);
        return item_prefix_uncommon[index];
    case RarityRare:
        index = prng_range(0, ITEM_PREFIX_RARE_COUNT - 1);
        return item_prefix_rare[index];
    case RarityEpic:
        index = prng_range(0, ITEM_PREFIX_EPIC_COUNT - 1);
        return item_prefix_epic[index];
    case RarityLegendary:
        index = prng_range(0, ITEM_PREFIX_LEGENDARY_COUNT - 1);
        return item_prefix_legendary[index];
    default:
        return "Strange";
    }
}

static const char* get_base_name(PetItemType type) {
    uint32_t index;
    switch(type) {
    case ItemTypeWeapon:
        index = prng_range(0, WEAPON_NAMES_COUNT - 1);
        return weapon_names[index];
    case ItemTypeHelmet:
        index = prng_range(0, HELMET_NAMES_COUNT - 1);
        return helmet_names[index];
    case ItemTypeArmor:
        index = prng_range(0, ARMOR_NAMES_COUNT - 1);
        return armor_names[index];
    case ItemTypeBoots:
        index = prng_range(0, BOOTS_NAMES_COUNT - 1);
        return boots_names[index];
    case ItemTypeAccessory:
        index = prng_range(0, ACCESSORY_NAMES_COUNT - 1);
        return accessory_names[index];
    default:
        return "Item";
    }
}

static void calculate_stats(PetItem* item, uint8_t pet_level) {
    const RarityStatRange* range = &rarity_stat_ranges[item->rarity];
    const ItemTypeStatMult* mult = &item_type_stats[item->type];

    // Calculate base stat value
    int16_t base_stat = (int16_t)prng_range(range->stat_min, range->stat_max);
    int16_t bonus_stat = (int16_t)prng_range(range->bonus_stat_min, range->bonus_stat_max);

    // Scale by level
    base_stat = base_stat + (pet_level - 1) * 2;
    bonus_stat = bonus_stat + (pet_level - 1);

    // Apply type multipliers
    item->attack_bonus = (int16_t)(base_stat * mult->attack_mult + bonus_stat * mult->attack_mult);
    item->defense_bonus =
        (int16_t)(base_stat * mult->defense_mult + bonus_stat * mult->defense_mult);
    item->health_bonus = (int16_t)(base_stat * mult->health_mult + bonus_stat * mult->health_mult);
    item->magic_bonus = (int16_t)(base_stat * mult->magic_mult + bonus_stat * mult->magic_mult);

    // Ensure at least one stat is non-zero for equipment
    if(item->attack_bonus == 0 && item->defense_bonus == 0 && item->health_bonus == 0 &&
       item->magic_bonus == 0) {
        // Give a small bonus based on type
        switch(item->type) {
        case ItemTypeWeapon:
            item->attack_bonus = 1;
            break;
        case ItemTypeHelmet:
        case ItemTypeArmor:
        case ItemTypeBoots:
            item->defense_bonus = 1;
            break;
        case ItemTypeAccessory:
            item->magic_bonus = 1;
            break;
        default:
            break;
        }
    }
}

PetItem item_generator_create(uint32_t seed, uint8_t pet_level, PetMood mood) {
    PetItem item;
    memset(&item, 0, sizeof(PetItem));

    // Initialize PRNG with seed
    prng_seed(seed);

    // Determine item properties
    item.rarity = determine_rarity(pet_level, mood);
    item.type = determine_type();

    // Generate name
    const char* prefix = get_prefix(item.rarity);
    const char* base_name = get_base_name(item.type);
    snprintf(item.name, MAX_ITEM_NAME_LEN, "%s %s", prefix, base_name);

    // Calculate stats
    calculate_stats(&item, pet_level);

    // Set level requirement (based on rarity)
    item.level_req = 1;
    if(item.rarity >= RarityRare) {
        item.level_req = 2;
    }
    if(item.rarity >= RarityLegendary) {
        item.level_req = 3;
    }

    item.is_valid = true;

    return item;
}
