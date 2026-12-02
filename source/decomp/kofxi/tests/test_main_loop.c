/* Tests for the stable scene-scheduler lift documented in main_loop.h. */
#include <stdio.h>
#include <string.h>

#include "main_loop.h"

static int failures;
#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #condition); \
        failures++; \
    } \
} while (0)

static void test_player_select_setup_and_timeout(void)
{
    KofxiSceneRuntime runtime;

    memset(&runtime, 0xA5, sizeof runtime);
    kofxi_scene_player_select_begin(&runtime);
    CHECK(runtime.scene_state == KOFXI_SCENE_PLAYER_SELECT);
    CHECK(runtime.scene_counter == 0u);
    CHECK(runtime.next_task == KOFXI_PC_PLAYER_SELECT_TASK);
    CHECK(runtime.callback == KOFXI_PC_PLAYER_SELECT_NEXT);
    CHECK(runtime.resource_ready == 0u);
    CHECK(!kofxi_scene_player_select_timed_out(0xE0Fu));
    CHECK(kofxi_scene_player_select_timed_out(0xE10u));
    CHECK(kofxi_scene_player_select_timed_out(0xE11u));
}

static void test_resource_gate_is_not_implied_by_scene_state(void)
{
    KofxiSceneRuntime runtime;

    kofxi_scene_order_select_begin(&runtime);
    CHECK(!kofxi_scene_resource_gate_open(&runtime));
    runtime.resource_ready = 1u;
    CHECK(kofxi_scene_resource_gate_open(&runtime));
}

static void test_normal_and_leader_gameplay_callbacks(void)
{
    KofxiSceneRuntime runtime;

    memset(&runtime, 0, sizeof runtime);
    kofxi_scene_order_select_begin(&runtime);
    runtime.scene_submode = 0u;
    kofxi_scene_install_gameplay_callback(&runtime);
    CHECK(runtime.next_task == KOFXI_PC_GAMEPLAY_SETUP);
    CHECK(runtime.callback == KOFXI_PC_NORMAL_ROUTE);

    runtime.scene_submode = 1u;
    kofxi_scene_install_gameplay_callback(&runtime);
    CHECK(runtime.callback == KOFXI_PC_LEADER_ROUTE);
}

int main(void)
{
    test_player_select_setup_and_timeout();
    test_resource_gate_is_not_implied_by_scene_state();
    test_normal_and_leader_gameplay_callbacks();
    return failures == 0 ? 0 : 1;
}
