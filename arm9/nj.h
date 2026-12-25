// Made by tools/nightjar.js from the art of Nightjar: do not edit
#pragma once
#include <stdint.h>
#define NJ_MAN 0
#define NJ_RIG 98304
#define NJ_FOLK 122880
#define NJ_CAR 161280
#define NJ_SIGN 165376
#define NJ_SHOP 167424
#define NJ_WALL 168448
#define NJ_GLASS 168704
#define NJ_BROLLY 168960
#define NJ_CART 169088
// roofline from tail to nose, in 32nds
typedef struct { int16_t L, W, H, p[6][2]; } CarShape;
static const CarShape car_shape[] = {{109,45,74, {{-109,37},{-70,43},{-48,70},{22,70},{51,43},{109,35}}},{106,43,67, {{-106,34},{-77,38},{-38,64},{16,64},{54,38},{106,30}}},{118,48,96, {{-118,90},{-112,94},{38,94},{48,83},{77,51},{118,43}}},{224,56,115, {{-224,106},{-214,112},{-64,112},{96,112},{214,112},{224,102}}}};
