// One district: the Cut (a drained canal), the Pipe, the Square, the Tanks and the Span.
// x across, y up, z along the canal. The street is y 0 and the canal floor is y -6. The skater is about 2.3 units tall.
#pragma once
#include "vec.h"
#define CUT_R 6.f                       // radius of the canal's curved walls, and its depth
#define CUT_F 10.f                      // half width of its flat floor
#define CUT_LIP 16.f
#define WORLD_LEN 640.f
#define PIPE_R 11.f
#define PIPE_END 70.f
#define WATER_Y -2.4f

typedef struct { float x0, x1, z0, z1; } Rect;
extern const Rect SQUARE, TANKS;

// ---- solid shapes. Every shape answers one question: how far is this point from you, and which way is out?
enum { S_BOX, S_RAMP, S_QUARTER, S_BOWL, S_PYRAMID };
typedef struct {
    uint8_t type, on; int8_t dir;       // dir: which way a quarter pipe faces
    float x, y, z, hx, hy, hz;          // middle and half sizes. Ramps: hy unused
    float a, b;                         // ramp: slope along x, slope along z. quarter: radius. bowl: radius. pyramid: slope
    float r;                            // bounding radius
} Shape;
#define MAX_SHAPE 250
extern Shape shapes[MAX_SHAPE]; extern int n_shape;

enum { K_FLAT, K_CURVE, K_WATER };
typedef struct { float d; vec n; int kind, shape; } Hit;    // shape: -1 canal or street, -2 pipe
void world_near(vec p);                 // choose the shapes and rails worth checking around p
Hit world_hit(vec p);
float world_roof(vec p);                // the lowest slab above p, or something very high
void world_dirty(void);                 // the list of nearby things is out of date
extern bool world_float;                // the bathtub rides on water

// ---- edges that can be ground
enum { E_LEDGE, E_RAIL, E_COPING, E_LINE };
typedef struct { vec a, b; uint8_t kind, wear, on; } Edge;
#define MAX_EDGE 520
extern Edge edges[MAX_EDGE]; extern int n_edge, n_edge_fixed;
int edge_find(vec p, float reach, float *t, vec *at);       // nearest edge within reach, or -1

// ---- buildings, for swinging and for the map
typedef struct { float x, z, hx, hz, h; uint8_t style; } Tower;
#define MAX_TOWER 140
extern Tower towers[MAX_TOWER]; extern int n_tower;

// ---- things in the world that change
#define N_VALVE 3
extern const vec valve_at[N_VALVE]; extern uint8_t valve_open[N_VALVE];
bool flooded(float z);
#define N_PROP 4
enum { P_PLANK, P_BARRIER, P_CONE, P_NONE };
typedef struct { uint8_t kind; float x, y, z, yaw; int shape, edge; } Prop;
extern Prop props[N_PROP];
void prop_place(int i, int kind, float x, float y, float z, float yaw);

float cut_x(float z);                   // the canal bends at the river end
float cut_dx(float z);

// ---- building the scene. The same calls make the solid shape and the picture of it.
typedef struct { int16_t v[4][3]; uint8_t ink, tex, id, flags; uint16_t loud; int8_t uv[4][2]; } Quad;  // v in 1/16 unit
typedef void (*QuadSink)(const Quad *);
void world_build(QuadSink sink);
