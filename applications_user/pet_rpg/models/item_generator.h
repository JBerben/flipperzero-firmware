#pragma once

#include "pet_model.h"
#include <stddef.h>

// Generate a random item seeded by NFC UID hash
// Level and mood affect item quality
PetItem item_generator_create(uint32_t seed, uint8_t pet_level, PetMood mood);

// Generate a hash from NFC UID bytes
uint32_t item_generator_hash_uid(const uint8_t* uid, size_t uid_len);
