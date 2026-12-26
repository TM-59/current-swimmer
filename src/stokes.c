/* Stokes drag on spheres (handbook S29) and the two-sphere swimmer of the scallop theorem (S30):
 * the creeping-flow equations mu lap u = grad p, div u = 0 solved with point forces (Stokeslets)
 * inside the bodies. */
#include "stokes.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#define PI 3.14159265358979323846

/* Direction i of n spread evenly over the unit sphere (a Fibonacci lattice). */
static void lattice(int i, int n, double dir[3])
{
    double z = 1.0 - (2.0 * i + 1.0) / n;
    double s = sqrt(1.0 - z * z), phi = PI * (3.0 - sqrt(5.0)) * i;
    dir[0] = s * cos(phi);
    dir[1] = s * sin(phi);
    dir[2] = z;
}

/* Velocity at x due to a unit point force along axis j at y, times 8 pi mu (the Stokeslet):
 * delta_ij / r + d_i d_j / r^3 with d = x - y. */
static void stokeslet(const double x[3], const double y[3], double g[3][3])
{
    double d[3] = {x[0] - y[0], x[1] - y[1], x[2] - y[2]};
    double r2 = d[0] * d[0] + d[1] * d[1] + d[2] * d[2];
    double inv = 1.0 / sqrt(r2), inv3 = inv / r2;
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            g[i][j] = (i == j ? inv : 0.0) + d[i] * d[j] * inv3;
        }
    }
}

static int valid(const StokesSpec *s)
{
    if (s->spheres < 1 || s->spheres > STOKES_SPHERES || s->points < 8 ||
        s->points > STOKES_POINTS || !(s->depth > 0.0 && s->depth < 1.0) || !(s->mu > 0.0)) {
        return 0;
    }
    for (int k = 0; k < s->spheres; k++) {
        if (!(s->sphere[k].radius > 0.0)) {
            return 0;
        }
    }
    if (s->spheres == 2) {
        double gap2 = 0.0, reach = s->sphere[0].radius + s->sphere[1].radius;
        for (int i = 0; i < 3; i++) {
            double d = s->sphere[1].centre[i] - s->sphere[0].centre[i];
            gap2 += d * d;
        }
        if (!(gap2 > reach * reach)) {
            return 0;
        }
    }
    return 1;
}

/* Solves the m-by-m system a x = b in place by Gaussian elimination with partial pivoting; the
 * answer is left in b. Returns -1 when a pivot vanishes. */
static int eliminate(double *a, int m, double *b)
{
    for (int c = 0; c < m; c++) {
        int best = c;
        for (int r = c + 1; r < m; r++) {
            if (fabs(a[(size_t)r * m + c]) > fabs(a[(size_t)best * m + c])) {
                best = r;
            }
        }
        if (!(fabs(a[(size_t)best * m + c]) > 0.0)) {
            return -1;
        }
        if (best != c) {
            for (int k = c; k < m; k++) {
                double t = a[(size_t)c * m + k];
                a[(size_t)c * m + k] = a[(size_t)best * m + k];
                a[(size_t)best * m + k] = t;
            }
            double t = b[c];
            b[c] = b[best];
            b[best] = t;
        }
        double pivot = a[(size_t)c * m + c];
        for (int r = c + 1; r < m; r++) {
            double f = a[(size_t)r * m + c] / pivot;
            if (f != 0.0) {
                for (int k = c + 1; k < m; k++) {
                    a[(size_t)r * m + k] -= f * a[(size_t)c * m + k];
                }
                b[r] -= f * b[c];
            }
        }
    }
    for (int r = m - 1; r >= 0; r--) {
        double sum = b[r];
        for (int k = r + 1; k < m; k++) {
            sum -= a[(size_t)r * m + k] * b[k];
        }
        b[r] = sum / a[(size_t)r * m + r];
    }
    return 0;
}

int stokes_solve(const StokesSpec *spec, StokesFlow *flow)
{
    if (!valid(spec)) {
        return -1;
    }
    int n = spec->points, total = spec->spheres * n, m = 3 * total;
    double *a = malloc((size_t)m * m * sizeof *a), *b = malloc((size_t)m * sizeof *b);
    double (*on)[3] = malloc((size_t)total * sizeof *on); /* surface points */
    if (!a || !b || !on) {
        free(a);
        free(b);
        free(on);
        return -1;
    }
    flow->spec = *spec;
    for (int k = 0; k < spec->spheres; k++) {
        for (int i = 0; i < n; i++) {
            double dir[3];
            lattice(i, n, dir);
            for (int c = 0; c < 3; c++) {
                double reach = spec->sphere[k].radius * dir[c];
                on[k * n + i][c] = spec->sphere[k].centre[c] + reach;
                flow->at[k * n + i][c] = spec->sphere[k].centre[c] + spec->depth * reach;
                b[3 * (k * n + i) + c] = spec->sphere[k].velocity[c];
            }
        }
    }
    double scale = 1.0 / (8.0 * PI * spec->mu);
    for (int p = 0; p < total; p++) {
        for (int q = 0; q < total; q++) {
            double g[3][3];
            stokeslet(on[p], flow->at[q], g);
            for (int i = 0; i < 3; i++) {
                for (int j = 0; j < 3; j++) {
                    a[(size_t)(3 * p + i) * m + (3 * q + j)] = scale * g[i][j];
                }
            }
        }
    }
    int status = eliminate(a, m, b);
    if (status == 0) {
        memcpy(flow->force, b, (size_t)m * sizeof *b);
    }
    free(a);
    free(b);
    free(on);
    return status;
}

void stokes_drag(const StokesFlow *flow, int sphere, double drag[3])
{
    int n = flow->spec.points;
    drag[0] = drag[1] = drag[2] = 0.0;
    for (int i = sphere * n; i < (sphere + 1) * n; i++) {
        for (int c = 0; c < 3; c++) {
            drag[c] -= flow->force[i][c];
        }
    }
}

void stokes_velocity(const StokesFlow *flow, const double x[3], double u[3])
{
    int total = flow->spec.spheres * flow->spec.points;
    double scale = 1.0 / (8.0 * PI * flow->spec.mu);
    u[0] = u[1] = u[2] = 0.0;
    for (int q = 0; q < total; q++) {
        double g[3][3];
        stokeslet(x, flow->at[q], g);
        for (int i = 0; i < 3; i++) {
            for (int j = 0; j < 3; j++) {
                u[i] += scale * g[i][j] * flow->force[q][j];
            }
        }
    }
}

int stokes_swimmer_rate(const StokesSwimmer *swimmer, double length, double *rate)
{
    StokesSpec spec = {
        2, swimmer->points, swimmer->depth, swimmer->mu, {{{0}, 0, {0}}, {{0}, 0, {0}}}};
    spec.sphere[0].radius = swimmer->radius[0];
    spec.sphere[1].radius = swimmer->radius[1];
    spec.sphere[1].centre[2] = length;
    StokesFlow *flow = malloc(sizeof *flow);
    if (!flow) {
        return -1;
    }
    /* pull[j]: total force the pair needs from outside when only sphere j moves at unit speed */
    double pull[2] = {0.0, 0.0};
    int status = 0;
    for (int j = 0; j < 2 && status == 0; j++) {
        spec.sphere[j].velocity[2] = 1.0;
        spec.sphere[1 - j].velocity[2] = 0.0;
        status = stokes_solve(&spec, flow);
        for (int k = 0; k < 2 && status == 0; k++) {
            double drag[3];
            stokes_drag(flow, k, drag);
            pull[j] -= drag[2];
        }
    }
    free(flow);
    if (status != 0 || !(fabs(pull[0] + pull[1]) > 0.0)) {
        return -1;
    }
    /* no outside force: pull0 v0 + pull1 v1 = 0 with v1 = v0 + dL/dt */
    *rate = -pull[1] / (pull[0] + pull[1]);
    return 0;
}

int stokes_stroke(const StokesSwimmer *swimmer, const double span[2], const int steps[2],
                  double *opened, double *closed)
{
    if (steps[0] < 1 || steps[1] < 1 || !(span[1] > span[0])) {
        return -1;
    }
    double z = 0.0;
    for (int half = 0; half < 2; half++) {
        double h = (span[1] - span[0]) / steps[half] * (half ? -1.0 : 1.0);
        double start = half ? span[1] : span[0];
        for (int i = 0; i < steps[half]; i++) {
            double rate;
            if (stokes_swimmer_rate(swimmer, start + (i + 0.5) * h, &rate) != 0) {
                return -1;
            }
            z += rate * h;
        }
        *(half ? closed : opened) = z;
    }
    return 0;
}

double stokes_coast(StokesCoast run)
{
    if (!(run.zeta > 0.0) || !(run.mass > 0.0) || !(run.dt > 0.0)) {
        return NAN;
    }
    double k = 0.5 * run.zeta * run.dt / run.mass, v = run.speed, x = 0.0;
    for (int i = 0; i < run.steps; i++) {
        double next = v * (1.0 - k) / (1.0 + k);
        x += 0.5 * run.dt * (v + next);
        v = next;
    }
    return x;
}
