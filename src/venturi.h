#ifndef VENTURI_H
#define VENTURI_H

/* Quasi-one-dimensional flow through a Venturi tube (Bernoulli, handbook page 7). Density 1,
 * inlet and outlet area 1, length 1; a smooth cosine throat of area ratio `throat` and width
 * `width` sits in the middle. */
typedef struct {
    int n;         /* cells along the tube, at least 2 */
    double throat; /* area at the throat / inlet area, in (0, 1] */
    double width;  /* length of the narrowing, in (0, 1] */
} VenturiSpec;

/* Cross-section at position x in [0, 1]. */
double venturi_area(VenturiSpec spec, double x);

/* Integrates dp/dx = -(dQ/dt / A + Q^2 / A d(1/A)/dx) from the inlet (p = 0) with the
 * trapezoidal rule and writes the pressure at the n + 1 nodes x_i = i / n into p.
 * Returns 0, or -1 for n < 2 or a throat or width outside (0, 1]. */
int venturi_pressure(VenturiSpec spec, double q, double dqdt, double *p);

#endif
