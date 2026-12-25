// Counts what the district costs, chunk by chunk, and checks the limits the DS has.
#include "../arm9/mesh.h"
#include <stdio.h>
static int n, ids[64], bad; static void sink(const Quad *q) { n++; ids[q->id & 63]++; for (int i = 0; i < 4; i++) if (q->v[i][0] > 230 * 16 + 16 || q->v[i][0] < -231 * 16 - 16) bad++; }
int main(void) { world_build(sink); printf("quads %d shapes %d edges %d towers %d far %d\n", n, n_shape, n_edge, n_tower, bad); return n_shape >= MAX_SHAPE || n_edge >= MAX_EDGE; }
