#ifndef BENARD_H
#define BENARD_H

/* Rayleigh-Benard convection in a layer of Boussinesq fluid heated from below (handbook page 9).
 * Lengths are in layer depths d, times in d^2 / kappa (kappa the thermal diffusivity), temperature
 * in units of the difference between floor and ceiling. Two models share the equations:
 * the linear stability problem (where does the layer at rest stop being stable) and a
 * two-dimensional time-stepping model, periodic along the layer. */
enum { BENARD_NX = 96, BENARD_NZ = 48, BENARD_LEVELS = 1024 };

typedef enum {
    BENARD_RIGID, /* no slip on floor and ceiling */
    BENARD_FREE   /* no shear on floor and ceiling */
} BenardWalls;

/* The linear stability problem on `levels` equal intervals across the layer. */
typedef struct {
    BenardWalls walls;
    int levels; /* 8 .. BENARD_LEVELS; even and at least 16 for benard_onset */
} BenardGrid;

/* The Rayleigh number at which a disturbance of horizontal wavenumber k neither grows nor decays,
 * from second-order differences. Returns NaN for a wavenumber that is not positive and finite or
 * a level count out of range. */
double benard_marginal(const BenardGrid *grid, double k);

typedef struct {
    double rayleigh;   /* the lowest marginal Rayleigh number */
    double wavenumber; /* and the wavenumber at which it is reached */
} BenardOnset;

/* The lowest point of the marginal curve: a golden-section search over k on `levels` and on
 * `levels / 2` intervals, extrapolated to zero spacing (the error of each is proportional to the
 * spacing squared). Returns 0, or -1 for a level count out of range. */
int benard_onset(const BenardGrid *grid, BenardOnset *onset);

typedef struct {
    BenardWalls walls;
    int nx;          /* cells along the layer, 8 .. BENARD_NX */
    int nz;          /* intervals across the layer, 8 .. BENARD_NZ */
    double length;   /* period along the layer, in layer depths */
    double rayleigh; /* Ra = g alpha dT d^3 / (nu kappa), at least 0 */
    double prandtl;  /* Pr = nu / kappa, above 0 */
} BenardSpec;

/* One period of the layer. Fields are stored at x = i length / nx and z = j / nz, j = 0 .. nz;
 * theta is the temperature minus the conduction profile 1 - z. The velocity is
 * (u, w) = (d psi / dz, -d psi / dx) and vort = laplacian psi. */
typedef struct {
    BenardSpec spec;
    double time;
    double theta[BENARD_NX][BENARD_NZ + 1];
    double vort[BENARD_NX][BENARD_NZ + 1];
    double psi[BENARD_NX][BENARD_NZ + 1];
    double sine[BENARD_NZ][BENARD_NZ]; /* sin(pi m j / nz), for the Poisson solve */
} BenardCell;

/* Sets the layer at rest with the conduction profile. Returns 0, or -1 for a spec out of range. */
int benard_init(BenardCell *cell, const BenardSpec *spec);

/* Adds amplitude * cos(2 pi x / length) * sin(pi z) to the temperature: one pair of rolls. */
void benard_seed(BenardCell *cell, double amplitude);

/* A time step inside the stability limits of the explicit scheme for the present flow. */
double benard_dt(const BenardCell *cell);

/* Advances the Boussinesq equations by dt (Heun's method, Arakawa's Jacobian, second-order
 * differences, a direct Poisson solve). Returns 0, or -1 when dt is not positive and finite. */
int benard_step(BenardCell *cell, double dt);

/* The share of cos(2 pi x / length) * sin(pi z) in the temperature (the seed has share 1 per unit
 * amplitude). Its growth rate is the growth rate of the rolls. */
double benard_mode(const BenardCell *cell);

/* Nusselt number: the heat crossing the floor divided by what conduction alone would carry. */
double benard_nusselt(const BenardCell *cell);

#endif
