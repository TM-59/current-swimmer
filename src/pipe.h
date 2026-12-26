#ifndef PIPE_H
#define PIPE_H

/* Steady laminar flow through a straight circular pipe (Hagen-Poiseuille, handbook page 6). */
typedef struct {
    int n;           /* rings of the finite-volume grid, at least 2 */
    double radius;   /* pipe radius R */
    double visc;     /* dynamic viscosity mu */
    double gradient; /* pressure drop per length G = dP / L */
} PipeSpec;

/* Solve (1/r) d/dr (r mu du/dr) = -G with no flux through the axis and u = 0 on the wall.
 * Writes the axial speed at the n ring centres r_i = (i + 1/2) R / n into u.
 * Returns 0, or -1 for a spec with n < 2 or a non-positive radius or viscosity. */
int pipe_solve(PipeSpec spec, double *u);

/* Volume flow rate of a solved profile, the midpoint sum of 2 pi r u dr over the rings. */
double pipe_flow_rate(PipeSpec spec, const double *u);

#endif
