#ifndef SHEAR_H
#define SHEAR_H

/* Kelvin-Helmholtz instability of a shear layer (handbook page 10): two streams sliding past each
 * other with the velocity profile u = U tanh(y / delta). Lengths are in delta (the half-thickness
 * of the layer), speeds in U (half the difference between the streams), times in delta / U. */
enum { SHEAR_NX = 96, SHEAR_NY = 128 };

/* Growth rate of a wave of wavenumber k on the layer, from Rayleigh's stability equation
 * integrated with `steps` Runge-Kutta steps across half the layer (64 .. 100000). 0 for a wave
 * that does not grow (k >= 1); NaN for bad input. */
double shear_rayleigh(double k, int steps);

typedef struct {
    double wavenumber; /* of the fastest-growing wave */
    double rate;       /* and its growth rate */
} ShearPeak;

/* The fastest-growing wave: a golden-section search over k. Returns 0, or -1 for bad input. */
int shear_fastest(int steps, ShearPeak *peak);

typedef struct {
    int nx;           /* cells along the layer, 8 .. SHEAR_NX */
    int ny;           /* intervals across the channel, 16 .. SHEAR_NY */
    double length;    /* period along the layer */
    double height;    /* distance between the two free-slip walls; the layer is midway */
    double viscosity; /* kinematic viscosity, at least 0 (0: none) */
} ShearSpec;

/* One period of the channel. Fields are stored at x = i length / nx and
 * y = (j / ny - 1/2) height, j = 0 .. ny. The velocity is (u, v) = (d psi / dy, -d psi / dx) and
 * vort = laplacian psi (minus the usual vorticity). */
typedef struct {
    ShearSpec spec;
    double time;
    double vort[SHEAR_NX][SHEAR_NY + 1];
    double psi[SHEAR_NX][SHEAR_NY + 1];
    double sine[SHEAR_NY][SHEAR_NY];
} ShearFlow;

/* Sets up the undisturbed layer u = tanh y. Returns 0, or -1 for a spec out of range. */
int shear_init(ShearFlow *flow, const ShearSpec *spec);

/* Displaces the layer sideways by amplitude * cos(2 pi x / length): one wave. */
void shear_seed(ShearFlow *flow, double amplitude);

/* A time step inside the stability limits of the scheme for the present flow. */
double shear_dt(const ShearFlow *flow);

/* Advances the two-dimensional vorticity equation by dt. Returns 0, or -1 for a bad dt. */
int shear_step(ShearFlow *flow, double dt);

/* Kinetic energy of the cross-stream velocity in the wave of the seed's length, per unit area. */
double shear_wave_energy(const ShearFlow *flow);

/* Circulation per unit length of the layer: the integral of the vorticity across the channel,
 * averaged along it. It equals the difference between the two streams, 2 U. */
double shear_circulation(const ShearFlow *flow);

#endif
