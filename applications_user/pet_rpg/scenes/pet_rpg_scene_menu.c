#include "../pet_rpg_app_i.h"

enum SubmenuIndex {
    SubmenuIndexStats,
    SubmenuIndexInventory,
    SubmenuIndexEquipment,
    SubmenuIndexScan,
};

static void pet_rpg_scene_menu_submenu_callback(void* context, uint32_t index) {
    PetRpgApp* app = context;
    view_dispatcher_send_custom_event(app->view_dispatcher, index);
}

void pet_rpg_scene_menu_on_enter(void* context) {
    PetRpgApp* app = context;
    Submenu* submenu = app->submenu;

    submenu_add_item(submenu, "Pet Stats", SubmenuIndexStats, pet_rpg_scene_menu_submenu_callback, app);
    submenu_add_item(
        submenu, "Inventory", SubmenuIndexInventory, pet_rpg_scene_menu_submenu_callback, app);
    submenu_add_item(
        submenu, "Equipment", SubmenuIndexEquipment, pet_rpg_scene_menu_submenu_callback, app);
    submenu_add_item(
        submenu, "Scan for Loot", SubmenuIndexScan, pet_rpg_scene_menu_submenu_callback, app);

    submenu_set_selected_item(
        submenu, scene_manager_get_scene_state(app->scene_manager, PetRpgSceneMenu));

    view_dispatcher_switch_to_view(app->view_dispatcher, PetRpgAppViewSubmenu);
}

bool pet_rpg_scene_menu_on_event(void* context, SceneManagerEvent event) {
    PetRpgApp* app = context;
    bool consumed = false;

    if(event.type == SceneManagerEventTypeCustom) {
        scene_manager_set_scene_state(app->scene_manager, PetRpgSceneMenu, event.event);

        switch(event.event) {
        case SubmenuIndexStats:
            scene_manager_next_scene(app->scene_manager, PetRpgSceneStats);
            consumed = true;
            break;
        case SubmenuIndexInventory:
            scene_manager_next_scene(app->scene_manager, PetRpgSceneInventory);
            consumed = true;
            break;
        case SubmenuIndexEquipment:
            scene_manager_next_scene(app->scene_manager, PetRpgSceneEquipment);
            consumed = true;
            break;
        case SubmenuIndexScan:
            scene_manager_next_scene(app->scene_manager, PetRpgSceneScan);
            consumed = true;
            break;
        }
    }

    return consumed;
}

void pet_rpg_scene_menu_on_exit(void* context) {
    PetRpgApp* app = context;
    submenu_reset(app->submenu);
}
