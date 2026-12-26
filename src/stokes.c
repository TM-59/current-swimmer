/* Stokes drag on spheres (handbook S29) and the two-sphere swimmer of the scallop theorem (S30).
 * Interface only: the solver is not written yet, so every call reports failure. */
#include "stokes.h"

#include <math.h>

int stokes_solve(const StokesSpec *spec, StokesFlow *flow)
{
    (void)spec;
    (void)flow;
    return -1;
}

void stokes_drag(const StokesFlow *flow, int sphere, double drag[3])
{
    (void)flow;
    (void)sphere;
    drag[0] = drag[1] = drag[2] = NAN;
}

void stokes_velocity(const StokesFlow *flow, const double x[3], double u[3])
{
    (void)flow;
    (void)x;
    u[0] = u[1] = u[2] = NAN;
}

int stokes_swimmer_rate(const StokesSwimmer *swimmer, double length, double *rate)
{
    (void)swimmer;
    (void)length;
    (void)rate;
    return -1;
}

int stokes_stroke(const StokesSwimmer *swimmer, const double span[2], const int steps[2],
                  double *opened, double *closed)
{
    (void)swimmer;
    (void)span;
    (void)steps;
    (void)opened;
    (void)closed;
    return -1;
}

double stokes_coast(double zeta, double mass, double speed, double dt, int steps)
{
    (void)zeta;
    (void)mass;
    (void)speed;
    (void)dt;
    (void)steps;
    return NAN;
}
