/* Bernoulli in a Venturi tube (handbook S28): the quasi-one-dimensional momentum equation
 * rho (du/dt + u du/dx) = -dp/dx with u = Q / A, integrated along the tube. */
#include "venturi.h"

#include <math.h>

#define PI 3.14159265358979323846

/* Depth of the narrowing at x: 0 outside it, 1 at the middle (a raised cosine). */
static double bump(VenturiSpec s, double x, double *slope)
{
    double d = x - 0.5;
    if (fabs(d) >= 0.5 * s.width) {
        *slope = 0.0;
        return 0.0;
    }
    double arg = 2.0 * PI * d / s.width;
    *slope = -0.5 * sin(arg) * 2.0 * PI / s.width;
    return 0.5 * (1.0 + cos(arg));
}

double venturi_area(VenturiSpec spec, double x)
{
    double slope;
    return 1.0 - (1.0 - spec.throat) * bump(spec, x, &slope);
}

/* The flow and its rate of change. */
typedef struct {
    double q, dqdt;
} Flow;

/* dp/dx at x: -(dQ/dt / A + Q^2 (1/A) d(1/A)/dx), with dA/dx from the throat shape. */
static double gradient(VenturiSpec s, Flow flow, double x)
{
    double q = flow.q, dqdt = flow.dqdt;
    double slope;
    double a = 1.0 - (1.0 - s.throat) * bump(s, x, &slope);
    double da = -(1.0 - s.throat) * slope;
    double inv = 1.0 / a, dinv = -da / (a * a);
    return -(dqdt * inv + q * q * inv * dinv);
}

int venturi_pressure(VenturiSpec spec, double q, double dqdt, double *p)
{
    if (spec.n < 2 || !(spec.throat > 0.0 && spec.throat <= 1.0) ||
        !(spec.width > 0.0 && spec.width <= 1.0)) {
        return -1;
    }
    Flow flow = {q, dqdt};
    double h = 1.0 / spec.n, prev = gradient(spec, flow, 0.0);
    p[0] = 0.0;
    for (int i = 1; i <= spec.n; i++) {
        double next = gradient(spec, flow, i * h);
        p[i] = p[i - 1] + 0.5 * h * (prev + next);
        prev = next;
    }
    return 0;
}
