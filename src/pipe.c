/* Hagen-Poiseuille flow (handbook S27): the steady axial momentum balance in a circular pipe,
 * (1/r) d/dr (r mu du/dr) = -G, integrated with finite volumes on n rings and solved directly. */
#include "pipe.h"

#include <stdlib.h>

#define PI 3.14159265358979323846

int pipe_solve(PipeSpec spec, double *u)
{
    if (spec.n < 2 || !(spec.radius > 0.0) || !(spec.visc > 0.0)) {
        return -1;
    }
    const int n = spec.n;
    const double dr = spec.radius / n;
    double *c = malloc((size_t)n * sizeof *c); /* modified upper diagonal of the Thomas sweep */
    if (!c) {
        return -1;
    }
    /* Ring i: a_i u_{i-1} - b_i u_i + c_i u_{i+1} = -G r_i dr^2 / mu, with face radii
     * r_{i-1/2} = i dr (zero on the axis) and r_{i+1/2} = (i + 1) dr; the last ring sees the
     * wall (u = 0) half a ring away, so its outer coefficient doubles and drops out. */
    double prev_c = 0.0, prev_d = 0.0;
    for (int i = 0; i < n; i++) {
        double inner = (double)i;
        double outer = (double)(i + 1);
        double lower = inner;
        double upper = i < n - 1 ? outer : 0.0;
        double diag = inner + (i < n - 1 ? outer : 2.0 * outer);
        double rhs = spec.gradient * ((double)i + 0.5) * dr * dr / spec.visc;
        /* diag u_i - lower u_{i-1} - upper u_{i+1} = rhs */
        double m = diag - lower * prev_c;
        c[i] = upper / m;
        u[i] = (rhs + lower * prev_d) / m;
        prev_c = c[i];
        prev_d = u[i];
    }
    for (int i = n - 2; i >= 0; i--) {
        u[i] += c[i] * u[i + 1];
    }
    free(c);
    return 0;
}

double pipe_flow_rate(PipeSpec spec, const double *u)
{
    const double dr = spec.radius / spec.n;
    double q = 0.0;
    for (int i = 0; i < spec.n; i++) {
        q += 2.0 * PI * ((double)i + 0.5) * dr * u[i] * dr;
    }
    return q;
}
