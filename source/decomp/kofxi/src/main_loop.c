/*
 * main_loop.c — funciones C de los observables estables del scheduler UNI.
 *
 * Esto es un levantamiento de interfaz/estado, no una simulación del render
 * ni del input. Conserva las constantes que se pueden afirmar por ASM y por
 * los stops del runtime; la selección del roster y la victoria siguen fuera
 * de este módulo hasta disponer de evidencia específica.
 */
#include "main_loop.h"

void kofxi_scene_player_select_begin(KofxiSceneRuntime *runtime)
{
    runtime->scene_state = KOFXI_SCENE_PLAYER_SELECT;
    runtime->scene_counter = 0u;
    runtime->next_task = KOFXI_PC_PLAYER_SELECT_TASK;
    runtime->callback = KOFXI_PC_PLAYER_SELECT_NEXT;
    runtime->resource_ready = 0u;
}

int kofxi_scene_player_select_timed_out(uint32_t counter)
{
    return counter >= KOFXI_SCENE_PLAYER_TIMEOUT;
}

int kofxi_scene_resource_gate_open(const KofxiSceneRuntime *runtime)
{
    return runtime->resource_ready != 0u;
}

void kofxi_scene_order_select_begin(KofxiSceneRuntime *runtime)
{
    runtime->scene_state = KOFXI_SCENE_ORDER_SELECT;
    runtime->scene_counter = 0u;
    runtime->next_task = KOFXI_PC_ORDER_TASK;
    runtime->callback = KOFXI_PC_ORDER_WAIT;
    runtime->resource_ready = 0u;
}

KofxiSceneBranch kofxi_scene_gameplay_branch(uint8_t scene_submode)
{
    return scene_submode == 0u ? KOFXI_SCENE_BRANCH_NORMAL
                               : KOFXI_SCENE_BRANCH_LEADER;
}

void kofxi_scene_install_gameplay_callback(KofxiSceneRuntime *runtime)
{
    runtime->scene_state = KOFXI_SCENE_ORDER_SELECT;
    runtime->next_task = KOFXI_PC_GAMEPLAY_SETUP;
    runtime->callback = kofxi_scene_gameplay_branch(runtime->scene_submode) ==
                        KOFXI_SCENE_BRANCH_NORMAL
                            ? KOFXI_PC_NORMAL_ROUTE
                            : KOFXI_PC_LEADER_ROUTE;
}
