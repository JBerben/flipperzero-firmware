// scenes/croissant_scene.h
#pragma once

#include <gui/scene_manager.h>

// Generate scene IDs
#define ADD_SCENE(prefix, name, id) CroissantScene##id,
typedef enum {
#include "croissant_scene_config.h"
    CroissantSceneNum,
} CroissantScene;
#undef ADD_SCENE

extern const SceneManagerHandlers croissant_scene_handlers;

// Generate on_enter declarations
#define ADD_SCENE(prefix, name, id) void prefix##_scene_##name##_on_enter(void* context);
#include "croissant_scene_config.h"
#undef ADD_SCENE

// Generate on_event declarations
#define ADD_SCENE(prefix, name, id) \
    bool prefix##_scene_##name##_on_event(void* context, SceneManagerEvent event);
#include "croissant_scene_config.h"
#undef ADD_SCENE

// Generate on_exit declarations
#define ADD_SCENE(prefix, name, id) void prefix##_scene_##name##_on_exit(void* context);
#include "croissant_scene_config.h"
#undef ADD_SCENE
