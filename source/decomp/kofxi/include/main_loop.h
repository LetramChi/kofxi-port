/*
 * main_loop.h — levantamiento semántico de la cadena de escenas UNI.
 *
 * Las direcciones y transiciones de este módulo provienen de los bloques
 * 0x8C0EA218..0x8C0EACCC, validados con el slot 6. No intenta reemplazar el
 * dispatcher guest: ofrece una interfaz C estable para probar los observables
 * que ya están confirmados sin inventar la lógica de las escenas no medidas.
 */
#ifndef KOFXI_MAIN_LOOP_H
#define KOFXI_MAIN_LOOP_H

#include <stdint.h>

#define KOFXI_SCENE_PLAYER_SELECT       0x0201u
#define KOFXI_SCENE_ORDER_SELECT        0x0100u
#define KOFXI_SCENE_PLAYER_TIMEOUT      0x0E10u

#define KOFXI_PC_PLAYER_SELECT_SETUP    0x8C0EA218u
#define KOFXI_PC_PLAYER_SELECT_TASK     0x8C0EA2C4u
#define KOFXI_PC_PLAYER_SELECT_NEXT     0x8C0EA364u
#define KOFXI_PC_ORDER_RESET            0x8C0EA3ACu
#define KOFXI_PC_ORDER_TASK             0x8C0EA44Cu
#define KOFXI_PC_ORDER_WAIT             0x8C0EA498u
#define KOFXI_PC_GAMEPLAY_SETUP         0x8C0EAB7Cu
#define KOFXI_PC_NORMAL_ROUTE           0x8C0A5EC8u
#define KOFXI_PC_LEADER_ROUTE           0x8C0698A8u
#define KOFXI_PC_RESOURCE_GATE          0x8C0E9838u

typedef enum KofxiSceneBranch {
    KOFXI_SCENE_BRANCH_NORMAL = 0,
    KOFXI_SCENE_BRANCH_LEADER = 1
} KofxiSceneBranch;

typedef struct KofxiSceneRuntime {
    uint32_t scene_state;
    uint32_t scene_counter;
    uint32_t next_task;
    uint32_t callback;
    uint8_t resource_ready;
    uint8_t scene_submode;
} KofxiSceneRuntime;

/* Semántica observable de 0x8C0EA218 y su registro de tarea. */
void kofxi_scene_player_select_begin(KofxiSceneRuntime *runtime);

/* El timeout observado es >= 0xE10; el bloque también admite 0xE11. */
int kofxi_scene_player_select_timed_out(uint32_t counter);

/* Gate común de la continuación de selección: 0 significa que aún espera
 * el flag de recursos 0x8C217544. */
int kofxi_scene_resource_gate_open(const KofxiSceneRuntime *runtime);

/* Registra el estado de Order Select y la tarea que espera sus recursos. */
void kofxi_scene_order_select_begin(KofxiSceneRuntime *runtime);

/* El dispatcher de GAME_PLAY elige la rama normal o Leader Select según el
 * submodo observado en 0x8C27CB66. */
KofxiSceneBranch kofxi_scene_gameplay_branch(uint8_t scene_submode);
void kofxi_scene_install_gameplay_callback(KofxiSceneRuntime *runtime);

#endif
