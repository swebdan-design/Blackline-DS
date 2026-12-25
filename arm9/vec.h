// Small float maths. The DS has no float unit, so square roots go through its hardware one.
#pragma once
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#ifdef ARM9
#include <nds.h>
static inline float vsqrt(float x) {
    if (x <= 0) return 0;
    if (x > 200000.f) return sqrtf(x);
    return (float)sqrt64((uint64_t)(uint32_t)(x * 16384.f) << 18) * (1.f / 65536.f);
}
#else
static inline float vsqrt(float x) { return x <= 0 ? 0 : sqrtf(x); }
#endif
#define PI 3.14159265f
#ifdef ARM9
#define FAST __attribute__((section(".itcm"), noinline))                // the DS's fastest memory: for what runs many times a picture
#else
#define FAST
#endif
extern float sin_tab[1026]; void sin_init(void);                        // one turn in 1024 steps, filled in at start-up
float fsin(float a);
#define sinf(a) fsin(a)
#define cosf(a) fsin((a) + PI / 2)
typedef struct { float x, y, z; } vec;
static inline vec V(float x, float y, float z) { return (vec){x, y, z}; }
static inline vec vadd(vec a, vec b) { return V(a.x + b.x, a.y + b.y, a.z + b.z); }
static inline vec vsub(vec a, vec b) { return V(a.x - b.x, a.y - b.y, a.z - b.z); }
static inline vec vmul(vec a, float k) { return V(a.x * k, a.y * k, a.z * k); }
static inline vec vmad(vec a, vec b, float k) { return V(a.x + b.x * k, a.y + b.y * k, a.z + b.z * k); }
static inline float dot(vec a, vec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline vec cross(vec a, vec b) { return V(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x); }
static inline float vlen(vec a) { return vsqrt(dot(a, a)); }
static inline vec vnorm(vec a) { float l = vlen(a); return l > 1e-4f ? vmul(a, 1 / l) : V(0, 1, 0); }
static inline vec vlerp(vec a, vec b, float u) { return vmad(a, vsub(b, a), u); }
static inline float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
static inline float minf(float a, float b) { return a < b ? a : b; }
static inline float maxf(float a, float b) { return a > b ? a : b; }
static inline float absf(float a) { return a < 0 ? -a : a; }
static inline float wrapf(float a) { while (a > PI) a -= 2 * PI; while (a < -PI) a += 2 * PI; return a; }
static inline float ease(float u) { u = clampf(u, 0, 1); return u * u * (3 - 2 * u); }
// turn v about the unit axis n
static inline vec vturn(vec v, vec n, float a) {
    float c = cosf(a), s = sinf(a);
    return vadd(vadd(vmul(v, c), vmul(cross(n, v), s)), vmul(n, dot(n, v) * (1 - c)));
}
static inline float hashf(int x, int y, int k) {
    uint32_t n = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u + (uint32_t)k * 1274126177u;
    n = (n ^ n >> 13) * 1274126177u;
    return ((n ^ n >> 16) & 0xFFFF) * (1.f / 65536.f);
}
