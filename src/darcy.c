#include "darcy.h"

#include <math.h>

/* Not implemented yet: every bed is refused, so every check against theory fails. */
int darcy_init(Darcy *bed, DarcyBed spec)
{
    bed->nx = bed->nz = 0;
    bed->cell = NAN * spec.cell;
    return -1;
}

int darcy_solve(Darcy *bed)
{
    bed->p[0] = NAN;
    return -1;
}

double darcy_flow(const Darcy *bed, DarcyRange columns) { return bed->cell * columns.first; }

double darcy_dam_formula(DarcyDam dam) { return NAN * dam.depth; }
