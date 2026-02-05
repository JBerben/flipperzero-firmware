#pragma once

#include "../models/pet_model.h"
#include <storage/storage.h>

#define PET_RPG_SAVE_FILE APP_DATA_PATH("petgame.save")
#define PET_RPG_SAVE_VERSION 1

// Save game state to file
bool save_manager_save(Storage* storage, PetGameState* state);

// Load game state from file
bool save_manager_load(Storage* storage, PetGameState* state);

// Check if save file exists
bool save_manager_exists(Storage* storage);

// Delete save file
bool save_manager_delete(Storage* storage);
