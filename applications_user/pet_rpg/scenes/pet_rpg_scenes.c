#include "pet_rpg_scene.h"

// Generate scene on_enter handlers array
#define ADD_SCENE(prefix, name, id) prefix##_scene_##name##_on_enter,
void (*const pet_rpg_on_enter_handlers[])(void*) = {
#include "pet_rpg_scene_config.h"
};
#undef ADD_SCENE

// Generate scene on_event handlers array
#define ADD_SCENE(prefix, name, id) prefix##_scene_##name##_on_event,
bool (*const pet_rpg_on_event_handlers[])(void* context, SceneManagerEvent event) = {
#include "pet_rpg_scene_config.h"
};
#undef ADD_SCENE

// Generate scene on_exit handlers array
#define ADD_SCENE(prefix, name, id) prefix##_scene_##name##_on_exit,
void (*const pet_rpg_on_exit_handlers[])(void* context) = {
#include "pet_rpg_scene_config.h"
};
#undef ADD_SCENE

// Initialize scene handlers configuration structure
const SceneManagerHandlers pet_rpg_scene_handlers = {
    .on_enter_handlers = pet_rpg_on_enter_handlers,
    .on_event_handlers = pet_rpg_on_event_handlers,
    .on_exit_handlers = pet_rpg_on_exit_handlers,
    .scene_num = PetRpgSceneNum,
};
