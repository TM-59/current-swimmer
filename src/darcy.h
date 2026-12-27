#ifndef DARCY_H
#define DARCY_H

/* Slow flow through a porous bed, q = -(k / mu) grad p, div q = 0, on square cells (handbook S33).
 * The bed is nx cells wide and nz deep, row 0 at the ground. The rock below and the far sides are
 * tight. */
enum { DARCY_NX = 640, DARCY_NZ = 96, DARCY_CELLS = DARCY_NX * DARCY_NZ };

typedef struct {
    int nx, nz;
    double cell, viscosity;
    double k[DARCY_CELLS];   /* permeability of cell i + nx j */
    double p[DARCY_CELLS];   /* pressure without its weight part */
    double ground[DARCY_NX]; /* pressure on the ground above a column, NaN where it is covered */
} Darcy;

/* A uniform bed with the ground covered everywhere. Returns 0, or -1 for a size out of range or a
 * cell, permeability or viscosity that is not positive. */
typedef struct {
    int nx, nz;
    double cell, permeability, viscosity;
} DarcyBed;
int darcy_init(Darcy *bed, DarcyBed spec);

/* Solves for the pressure to a relative residual of 1e-12. Returns the iterations, or -1 when the
 * ground is covered everywhere or the solver does not converge. */
int darcy_solve(Darcy *bed);

/* What seeps into the bed through the columns from first to last - 1, per unit length across the
 * view. */
typedef struct {
    int first, last;
} DarcyRange;
double darcy_flow(const Darcy *bed, DarcyRange columns);

/* Seepage under a dam of half width `half_base` on a bed of depth `depth`, in units of k dp / mu.
 */
typedef struct {
    double half_base, depth;
} DarcyDam;
double darcy_dam_formula(DarcyDam dam);

#endif
