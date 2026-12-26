#include "benard.h"

#include <math.h>

/* Interface only: every call reports failure until the model is written. */

double benard_marginal(BenardWalls walls, int levels, double k)
{
    (void)walls;
    (void)levels;
    (void)k;
    return NAN;
}

int benard_onset(BenardWalls walls, int levels, BenardOnset *onset)
{
    (void)walls;
    (void)levels;
    (void)onset;
    return -1;
}

int benard_init(BenardCell *cell, const BenardSpec *spec)
{
    (void)cell;
    (void)spec;
    return -1;
}

void benard_seed(BenardCell *cell, double amplitude)
{
    (void)cell;
    (void)amplitude;
}

double benard_dt(const BenardCell *cell)
{
    (void)cell;
    return NAN;
}

int benard_step(BenardCell *cell, double dt)
{
    (void)cell;
    (void)dt;
    return -1;
}

double benard_mode(const BenardCell *cell)
{
    (void)cell;
    return NAN;
}

double benard_nusselt(const BenardCell *cell)
{
    (void)cell;
    return NAN;
}
