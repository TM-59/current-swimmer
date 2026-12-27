#include "potential.h"

#include <math.h>

/* Not implemented yet: every body is refused, so every check against theory fails. */
int potential_solve(PotentialFlow *flow, PotentialBody body)
{
    flow->body = body;
    flow->cp[0] = NAN;
    return -1;
}

void potential_velocity(const PotentialFlow *flow, const double at[2], double velocity[2])
{
    velocity[0] = flow->cp[0] * at[0];
    velocity[1] = flow->cp[0];
}

double potential_angle(const PotentialFlow *flow, int panel) { return flow->cp[0] * panel; }
double potential_drag(const PotentialFlow *flow) { return flow->cp[0]; }
