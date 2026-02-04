// scenes/croissant_scenes.c
#include "croissant_scene.h"

// Generate on_enter handlers array
#define ADD_SCENE(prefix, name, id) prefix##_scene_##name##_on_enter,
void (*const croissant_on_enter_handlers[])(void*) = {
#include "croissant_scene_config.h"
};
#undef ADD_SCENE

// Generate on_event handlers array
#define ADD_SCENE(prefix, name, id) prefix##_scene_##name##_on_event,
bool (*const croissant_on_event_handlers[])(void*, SceneManagerEvent) = {
#include "croissant_scene_config.h"
};
#undef ADD_SCENE

// Generate on_exit handlers array
#define ADD_SCENE(prefix, name, id) prefix##_scene_##name##_on_exit,
void (*const croissant_on_exit_handlers[])(void*) = {
#include "croissant_scene_config.h"
};
#undef ADD_SCENE

const SceneManagerHandlers croissant_scene_handlers = {
    .on_enter_handlers = croissant_on_enter_handlers,
    .on_event_handlers = croissant_on_event_handlers,
    .on_exit_handlers = croissant_on_exit_handlers,
    .scene_num = CroissantSceneNum,
};
