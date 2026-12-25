// The skater: rolling, popping, grinding, walking, swinging and falling. Runs 60 steps a second and knows nothing about the screen.
#pragma once
#include "world.h"
enum { B_UP = 1, B_DOWN = 2, B_LEFT = 4, B_RIGHT = 8, B_A = 16, B_B = 32, B_X = 64, B_Y = 128, B_L = 256, B_R = 512, B_SELECT = 1024, B_START = 2048 };
enum { M_ROLL, M_AIR, M_GRIND, M_SLAM, M_WALK, M_SWING, M_WALL };       // wall: riding a wall, only when Loud
enum { R_BOARD, R_TROLLEY, R_CHAIR, R_BATH, R_SOFA, N_RIDE };
enum { C_SPIDER, C_MOON, C_NOFALL, C_ROCKET, C_ICE, C_GIANT, C_PAPER, C_HEAD, C_LOUD, N_CHEAT };
enum { EV_PUSH = 1, EV_POP = 2, EV_LAND = 4, EV_CATCH = 8, EV_GRIND = 16, EV_SLAM = 32, EV_TRICK = 64, EV_LINE = 128, EV_STEP = 256, EV_WEB = 512, EV_SPLASH = 1024, EV_VALVE = 2048, EV_PILL = 4096, EV_TAG = 8192, EV_NOD = 16384, EV_OUT = 32768, EV_LETGO = 65536 };

#define LINE_PTS 80
typedef struct { int16_t p[LINE_PTS][3]; uint8_t n, tricks; char name[44]; } Line;     // points in 1/32 unit
#define N_LINE 4
#define N_TAG 10
typedef struct { vec p, n; uint8_t on, word; } Tag;

typedef struct {
    int mode; vec p, v, n, f; float spd;                                // p: under the wheels. n: board's up. f: which way it points
    bool fakie, vert, goofy;                                             // vert: went off a lip, so come back down on it
    vec wall; float lip, up0;                                            // the wall we left, the height of its lip, and how fast
    float load, air_t, roll, roll_v, shove, shove_v, spin, spin_v, wind; int kicks, shoves, sdir; float roll_to, shove_to, flip_t;    // load: tail held down. roll and shove: the board turning by itself. wind: shoulders wound up before a spin. sdir: a heelflip brings its shove round the other way
    int grab; float grab_t, man, man_v; int man_on;                      // man: balance, -1 to 1
    int edge; float et, bal, bal_v, gyaw; int gdir, gkind;
    bool rest, fresh; float revert;                                      // rest: standing, so do not push off by himself. fresh: grab pressed since take-off. revert: time left to swing round after a wall
    float slide, skid, kick; int flick; float flick_t;                    // slide: board turned across. skid: angle still to straighten after landing
    float lean, crouch, push_t, slam_t, land_t, still; vec body, body_v; bool backward;                   // backward: thrown back off a wall
    float foot, face; bool ground; int climb;                            // walking
    vec hold; float rope, want, line_t, hung; int side; float again; bool afoot;     // swinging. afoot: he let go of the board first
    vec mark, mark_f; bool has_mark;
    // the line being skated
    bool in_line; float idle; int tricks; Line now; char last[24]; float last_t; int combo_grinds;
    uint32_t ev;
    float loud, loud_in; bool found_loud;                                // seconds left, and how far the colour has spread
    int tag_seq, tag_n; float tag_t;
    int valve; float valve_u;
} Skater;
extern Skater sk;
extern Line lines[N_LINE]; extern Tag tags[N_TAG];
extern bool cheat[N_CHEAT]; extern int ride; extern bool opt_catch;      // opt_catch: catch flips yourself
typedef struct { vec p; float yaw, walk; int state; float t; } Guard;     // 0 rounds, 1 coming over, 2 pleased
extern Guard guard;
#define N_PILL 6
extern const vec pill_at[N_PILL]; extern int pill_i; extern bool pill_on;
extern int sky_edge0, sky_edges; extern bool sky_busy;     // busy: still going up
                                                                             // the raised lines, inside edges[]

#define SLAM_UP 2.f                                                     // on the floor this long at most, then getting back up
#define SLAM_END 2.45f
#define PUSH_ON .22f                                                    // a push: the foot is on the ground between these two, out of 1
#define PUSH_OFF .48f
#define PUSH_TIME .72f
typedef struct { vec p; float yaw, look, pitch, roll, off, back; } Camera;           // yaw: the way it follows. look: the way it faces
extern Camera cam;
void sim_init(void);
void sim_mark(void);                                                    // back to the marker
void sim_step(uint32_t held, uint32_t down);        // 1/60 s
void cam_step(void);
void loud_start(void); void loud_stop(void);
const char *grind_name(void); const char *grab_name(void);
extern const char *const ride_name[N_RIDE];
