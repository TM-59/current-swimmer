#ifndef WAVES_H
#define WAVES_H

/* Small waves on water of constant depth in a ring-shaped channel, no viscosity, no surface tension
 * (handbook S34). */
enum { WAVES_NODES = 512, WAVES_LAYERS = 64 };

typedef struct {
    double length, depth, gravity;
    int nodes;
} WavesWater;

typedef struct {
    WavesWater water;
    double dx, dt, time;
    double height[WAVES_NODES], potential[WAVES_NODES]; /* the potential is half a step behind */
    double weight[WAVES_NODES]; /* vertical speed at node j for a potential of 1 at node 0 */
} Waves;

/* Calm water. dt is 0.4 of the limit of the scheme. Returns 0, or -1 for a number of nodes outside
 * 8 to WAVES_NODES or a length, depth or gravity that is not positive. */
int waves_init(Waves *w, WavesWater water);

void waves_step(Waves *w);

/* Kinetic plus potential energy per unit density and width. */
double waves_energy(const Waves *w);

/* Amplitude of cos(2 pi number x / length) in the height. */
double waves_mode(const Waves *w, int number);

/* The phase speed of the wave with this many crests on the ring, from the relation. */
double waves_speed(const WavesWater *water, int number);

#endif
