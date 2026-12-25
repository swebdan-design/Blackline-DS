// Written by tools/models.py from Blender. Do not edit.
#pragma once
#include <stdint.h>
typedef struct { int16_t v[4][3]; int8_t n[3]; uint8_t ink, id; uint16_t loud; } MQuad;       // 128 steps to a unit. id 0: takes the colour it is drawn with
#define N_BOARD 86
extern const MQuad m_board[N_BOARD];
#define N_SHOE 34
extern const MQuad m_shoe[N_SHOE];
#define N_THIGH 16
extern const MQuad m_thigh[N_THIGH];
#define N_SHIN 28
extern const MQuad m_shin[N_SHIN];
#define N_HIPS 11
extern const MQuad m_hips[N_HIPS];
#define N_TORSO 63
extern const MQuad m_torso[N_TORSO];
#define N_ARM 16
extern const MQuad m_arm[N_ARM];
#define N_FORE 20
extern const MQuad m_fore[N_FORE];
#define N_HAND 13
extern const MQuad m_hand[N_HAND];
#define N_HEAD 87
extern const MQuad m_head[N_HEAD];
#define N_CAR 92
extern const MQuad m_car[N_CAR];
