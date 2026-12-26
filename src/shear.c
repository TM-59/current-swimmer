#include "shear.h"

#include <math.h>

/* Interface only: every call reports failure until the model is written. */

double shear_rayleigh(double k, int steps)
{
    (void)k;
    (void)steps;
    return NAN;
}

int shear_fastest(int steps, ShearPeak *peak)
{
    (void)steps;
    (void)peak;
    return -1;
}

int shear_init(ShearFlow *flow, const ShearSpec *spec)
{
    (void)flow;
    (void)spec;
    return -1;
}

void shear_seed(ShearFlow *flow, double amplitude)
{
    (void)flow;
    (void)amplitude;
}

double shear_dt(const ShearFlow *flow)
{
    (void)flow;
    return NAN;
}

int shear_step(ShearFlow *flow, double dt)
{
    (void)flow;
    (void)dt;
    return -1;
}

double shear_wave_energy(const ShearFlow *flow)
{
    (void)flow;
    return NAN;
}

double shear_circulation(const ShearFlow *flow)
{
    (void)flow;
    return NAN;
}
