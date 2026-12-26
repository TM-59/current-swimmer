#ifndef STOKES_H
#define STOKES_H

/* Creeping (Stokes) flow around one or two rigid spheres in unbounded fluid at rest far away
 * (handbook page 8), by the method of fundamental solutions: point forces sit on a shell inside
 * each sphere, and their strengths are chosen so that the fluid moves with the sphere at as many
 * points of its surface. */
enum { STOKES_SPHERES = 2, STOKES_POINTS = 96 };

typedef struct {
    double centre[3];
    double radius;
    double velocity[3]; /* the sphere moves as a whole, without turning */
} StokesSphere;

typedef struct {
    int spheres;  /* 1 or 2 */
    int points;   /* point forces per sphere, 8 .. STOKES_POINTS */
    double depth; /* radius of the shell of point forces / sphere radius, in (0, 1) */
    double mu;    /* dynamic viscosity, above 0 */
    StokesSphere sphere[STOKES_SPHERES];
} StokesSpec;

typedef struct {
    StokesSpec spec;
    double at[STOKES_SPHERES * STOKES_POINTS][3];    /* where the point forces sit */
    double force[STOKES_SPHERES * STOKES_POINTS][3]; /* the force each exerts on the fluid */
} StokesFlow;

/* Finds the point forces that make the fluid move with each sphere and stores them in flow.
 * Returns 0, or -1 for a bad spec, touching spheres, no memory or a singular system. */
int stokes_solve(const StokesSpec *spec, StokesFlow *flow);

/* Force the fluid exerts on one sphere: minus the sum of that sphere's point forces. */
void stokes_drag(const StokesFlow *flow, int sphere, double drag[3]);

/* Fluid velocity at x (outside the spheres). */
void stokes_velocity(const StokesFlow *flow, const double x[3], double u[3]);

/* A swimmer of two spheres on a rod along z that it can lengthen and shorten: one hinge-like
 * degree of freedom, so every stroke is reciprocal. */
typedef struct {
    double radius[2];
    double mu;
    int points;   /* as in StokesSpec */
    double depth; /* as in StokesSpec */
} StokesSwimmer;

/* Speed of sphere 0 per unit rate of lengthening of the rod at rod length `length` (centre to
 * centre), from the condition that the fluid's forces on the two spheres cancel. Returns 0, or
 * -1 as stokes_solve does. */
int stokes_swimmer_rate(const StokesSwimmer *swimmer, double length, double *rate);

/* Marches one stroke with a fixed time step: the rod opens from `from` to `to` in open_steps
 * steps and closes again in close_steps steps (midpoint rule), so the two halves run at speeds
 * in the ratio close_steps : open_steps. Writes the displacement of sphere 0 when fully open and
 * after the whole stroke. Returns 0, or -1 for a bad stroke or a failed solve. */
int stokes_stroke(const StokesSwimmer *swimmer, const double span[2], const int steps[2],
                  double *opened, double *closed);

/* A body that stops pushing and coasts under linear drag. */
typedef struct {
    double zeta; /* drag per unit speed */
    double mass;
    double speed; /* at the moment the pushing stops */
    double dt;    /* time step */
    int steps;
} StokesCoast;

/* Distance the body coasts in `steps` steps (trapezoidal rule for m dv/dt = -zeta v). Returns NaN
 * for a non-positive mass, zeta or dt. */
double stokes_coast(StokesCoast run);

#endif
