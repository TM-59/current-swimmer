#include "benard.h"

#include <math.h>
#include <string.h>

#define PI 3.14159265358979323846

/* ---- linear stability ------------------------------------------------------------------- */

/* Solves the symmetric five-diagonal system with diagonal d, first off-diagonal e and second
 * off-diagonal f (all overwritten) for x, in place of the right-hand side. No pivoting: the
 * matrices here are positive definite. */
typedef struct {
    double d[BENARD_LEVELS];
    double e[BENARD_LEVELS];
    double f[BENARD_LEVELS];
} Band;

static void band_factor(Band *b, int m)
{
    /* L D L^T with unit lower L: e and f become the two sub-diagonals of L, d becomes D. */
    for (int i = 0; i < m; i++) {
        if (i >= 1) {
            double l1 = b->e[i - 1];
            b->d[i] -= l1 * l1 * b->d[i - 1];
        }
        if (i >= 2) {
            double l2 = b->f[i - 2];
            b->d[i] -= l2 * l2 * b->d[i - 2];
        }
        if (i + 1 < m) {
            double a = b->e[i];
            if (i >= 1) {
                a -= b->f[i - 1] * b->d[i - 1] * b->e[i - 1];
            }
            b->e[i] = a / b->d[i];
        }
        if (i + 2 < m) {
            b->f[i] /= b->d[i];
        }
    }
}

static void band_solve(const Band *b, int m, double *x)
{
    if (m < 1 || m > BENARD_LEVELS) {
        return;
    }
    for (int i = 1; i < m; i++) {
        x[i] -= b->e[i - 1] * x[i - 1];
        if (i >= 2) {
            x[i] -= b->f[i - 2] * x[i - 2];
        }
    }
    x[m - 1] /= b->d[m - 1];
    for (int back = 2; back <= m; back++) {
        int i = m - back;
        x[i] = x[i] / b->d[i] - b->e[i] * x[i + 1];
        if (back >= 3) {
            x[i] -= b->f[i] * x[i + 2];
        }
    }
}

/* At the margin of stability (growth rate 0) the vertical velocity W(z) and the temperature
 * T(z) of a disturbance of wavenumber k obey
 *     (D^2 - k^2)^2 W = Ra k^2 T,    -(D^2 - k^2) T = W,
 * so 1 / Ra is the largest eigenvalue of k^2 (D^2 - k^2)^-2 (k^2 - D^2)^-1. Both operators are
 * positive definite; the power method finds that eigenvalue. */
double benard_marginal(const BenardGrid *grid, double k)
{
    BenardWalls walls = grid->walls;
    int levels = grid->levels;
    if (!(k > 0.0) || !isfinite(k) || levels < 8 || levels > BENARD_LEVELS) {
        return NAN;
    }
    int m = levels - 1;
    double h2 = 1.0 / ((double)levels * levels), k2 = k * k;
    Band heat, flow;
    double w[BENARD_LEVELS], t[BENARD_LEVELS];
    for (int i = 0; i < m; i++) {
        heat.d[i] = 2.0 / h2 + k2;
        heat.e[i] = -1.0 / h2;
        heat.f[i] = 0.0;
        flow.d[i] = 6.0 / (h2 * h2) + 4.0 * k2 / h2 + k2 * k2;
        flow.e[i] = -4.0 / (h2 * h2) - 2.0 * k2 / h2;
        flow.f[i] = 1.0 / (h2 * h2);
        w[i] = sin(PI * (i + 1) / levels) + 0.3 * sin(2.0 * PI * (i + 1) / levels);
    }
    /* The point beyond the wall mirrors the first inside point: with the same sign when the wall
     * is rigid (dW/dz = 0), with the opposite sign when it is free (d2W/dz2 = 0). */
    double mirror = walls == BENARD_RIGID ? 1.0 : -1.0;
    flow.d[0] += mirror / (h2 * h2);
    flow.d[m - 1] += mirror / (h2 * h2);
    band_factor(&heat, m);
    band_factor(&flow, m);
    double lambda = 0.0;
    for (int it = 0; it < 500; it++) {
        double ww = 0.0, wn = 0.0;
        for (int i = 0; i < m; i++) {
            t[i] = w[i];
            ww += w[i] * w[i];
        }
        band_solve(&heat, m, t);
        for (int i = 0; i < m; i++) {
            t[i] *= k2;
        }
        band_solve(&flow, m, t);
        for (int i = 0; i < m; i++) {
            wn += w[i] * t[i];
        }
        double next = wn / ww, scale = 0.0;
        for (int i = 0; i < m; i++) {
            scale += t[i] * t[i];
        }
        scale = sqrt(scale);
        for (int i = 0; i < m; i++) {
            w[i] = t[i] / scale;
        }
        if (fabs(next - lambda) <= 1e-14 * fabs(next)) {
            lambda = next;
            break;
        }
        lambda = next;
    }
    return 1.0 / lambda;
}

static BenardOnset lowest(const BenardGrid *grid)
{
    const double golden = 0.5 * (sqrt(5.0) - 1.0);
    double lo = 1.0, hi = 6.0;
    double a = hi - golden * (hi - lo), b = lo + golden * (hi - lo);
    double fa = benard_marginal(grid, a), fb = benard_marginal(grid, b);
    while (hi - lo > 1e-7) {
        if (fa < fb) {
            hi = b;
            b = a;
            fb = fa;
            a = hi - golden * (hi - lo);
            fa = benard_marginal(grid, a);
        } else {
            lo = a;
            a = b;
            fa = fb;
            b = lo + golden * (hi - lo);
            fb = benard_marginal(grid, b);
        }
    }
    BenardOnset o = {fmin(fa, fb), 0.5 * (lo + hi)};
    return o;
}

int benard_onset(const BenardGrid *grid, BenardOnset *onset)
{
    if (grid->levels < 16 || grid->levels > BENARD_LEVELS || grid->levels % 2 != 0) {
        return -1;
    }
    const BenardGrid half = {grid->walls, grid->levels / 2};
    BenardOnset fine = lowest(grid), coarse = lowest(&half);
    onset->rayleigh = (4.0 * fine.rayleigh - coarse.rayleigh) / 3.0;
    onset->wavenumber = (4.0 * fine.wavenumber - coarse.wavenumber) / 3.0;
    return 0;
}

/* ---- time stepping ---------------------------------------------------------------------- */

typedef double Field[BENARD_NX][BENARD_NZ + 1];

int benard_init(BenardCell *cell, const BenardSpec *spec)
{
    if (spec->nx < 8 || spec->nx > BENARD_NX || spec->nz < 8 || spec->nz > BENARD_NZ ||
        !(spec->length > 0.0) || !isfinite(spec->length) || !(spec->rayleigh >= 0.0) ||
        !isfinite(spec->rayleigh) || !(spec->prandtl > 0.0) || !isfinite(spec->prandtl)) {
        return -1;
    }
    memset(cell, 0, sizeof *cell);
    cell->spec = *spec;
    for (int m = 1; m < spec->nz; m++) {
        for (int j = 1; j < spec->nz; j++) {
            cell->sine[m][j] = sin(PI * m * j / spec->nz);
        }
    }
    return 0;
}

void benard_seed(BenardCell *cell, double amplitude)
{
    const BenardSpec *s = &cell->spec;
    for (int i = 0; i < s->nx; i++) {
        for (int j = 1; j < s->nz; j++) {
            cell->theta[i][j] +=
                amplitude * cos(2.0 * PI * i / s->nx) * sin(PI * (double)j / s->nz);
        }
    }
}

/* Solves laplacian psi = vort with psi = 0 on floor and ceiling, periodic along the layer:
 * a sine transform across the layer turns the five-point Laplacian into one periodic
 * three-point system per sine mode. */
static void poisson(BenardCell *cell)
{
    const BenardSpec *s = &cell->spec;
    int nx = s->nx, nz = s->nz;
    if (nx < 3 || nx > BENARD_NX || nz < 2 || nz > BENARD_NZ) {
        return;
    }
    double dx = s->length / nx, dz = 1.0 / nz;
    double rhs[BENARD_NX] = {0.0}, gamma[BENARD_NX] = {0.0}, z[BENARD_NX] = {0.0};
    static _Thread_local double hat[BENARD_NZ][BENARD_NX];
    for (int m = 1; m < nz; m++) {
        for (int i = 0; i < nx; i++) {
            double sum = 0.0;
            for (int j = 1; j < nz; j++) {
                sum += cell->vort[i][j] * cell->sine[m][j];
            }
            rhs[i] = sum * dx * dx;
        }
        /* -x[i-1] + diag x[i] - x[i+1] = -rhs[i], periodic; diag > 2. */
        double sh = sin(0.5 * PI * m / nz);
        double diag = 2.0 + 4.0 * sh * sh * dx * dx / (dz * dz);
        /* Sherman-Morrison around the corner entries. */
        double corner = -diag, first = diag - corner, last = diag - 1.0 / corner;
        double beta = first;
        rhs[0] = -rhs[0] / beta;
        z[0] = corner / beta;
        for (int i = 1; i < nx; i++) {
            double d = i == nx - 1 ? last : diag;
            gamma[i] = -1.0 / beta;
            beta = d + gamma[i];
            rhs[i] = (-rhs[i] + rhs[i - 1]) / beta;
            double u = i == nx - 1 ? -1.0 : 0.0;
            z[i] = (u + z[i - 1]) / beta;
        }
        for (int i = nx - 2; i >= 0; i--) {
            rhs[i] -= gamma[i + 1] * rhs[i + 1];
            z[i] -= gamma[i + 1] * z[i + 1];
        }
        double fact = (rhs[0] - rhs[nx - 1] / corner) / (1.0 + z[0] - z[nx - 1] / corner);
        for (int i = 0; i < nx; i++) {
            hat[m][i] = rhs[i] - fact * z[i];
        }
    }
    for (int i = 0; i < nx; i++) {
        cell->psi[i][0] = 0.0;
        cell->psi[i][nz] = 0.0;
        for (int j = 1; j < nz; j++) {
            double sum = 0.0;
            for (int m = 1; m < nz; m++) {
                sum += hat[m][i] * cell->sine[m][j];
            }
            cell->psi[i][j] = 2.0 * sum / nz;
        }
    }
}

/* The vorticity on the walls: zero when they are free of shear; on a rigid wall the value that
 * makes the fluid next to it stand still (Thom's formula, from psi = d psi / dz = 0 there). */
static void wall_vorticity(BenardCell *cell)
{
    const BenardSpec *s = &cell->spec;
    double dz = 1.0 / s->nz;
    for (int i = 0; i < s->nx; i++) {
        if (s->walls == BENARD_RIGID) {
            cell->vort[i][0] = 2.0 * cell->psi[i][1] / (dz * dz);
            cell->vort[i][s->nz] = 2.0 * cell->psi[i][s->nz - 1] / (dz * dz);
        } else {
            cell->vort[i][0] = 0.0;
            cell->vort[i][s->nz] = 0.0;
        }
    }
}

/* Arakawa's nine-point Jacobian d(p)/dx d(q)/dz - d(p)/dz d(q)/dx at an inside point, times
 * 12 dx dz. col holds the columns to the west, here and to the east. */
typedef struct {
    const double *p;
    const double *q;
} Pair;

#define P(i, j) f->p[(i) * (BENARD_NZ + 1) + (j)]
#define Q(i, j) f->q[(i) * (BENARD_NZ + 1) + (j)]

static double jacobian(const Pair *f, const int col[3], int j)
{
    int w = col[0], c = col[1], e = col[2];
    return (P(e, j) - P(w, j)) * (Q(c, j + 1) - Q(c, j - 1)) -
           (P(c, j + 1) - P(c, j - 1)) * (Q(e, j) - Q(w, j)) +
           P(e, j) * (Q(e, j + 1) - Q(e, j - 1)) - P(w, j) * (Q(w, j + 1) - Q(w, j - 1)) -
           P(c, j + 1) * (Q(e, j + 1) - Q(w, j + 1)) + P(c, j - 1) * (Q(e, j - 1) - Q(w, j - 1)) +
           Q(c, j + 1) * (P(e, j + 1) - P(w, j + 1)) - Q(c, j - 1) * (P(e, j - 1) - P(w, j - 1)) -
           Q(e, j) * (P(e, j + 1) - P(e, j - 1)) + Q(w, j) * (P(w, j + 1) - P(w, j - 1));
}

typedef struct {
    Field theta;
    Field vort;
} Rates;

/* d theta / dt = J(psi, theta) - d psi / dx + laplacian theta,
 * d vort / dt = J(psi, vort) + Pr laplacian vort - Ra Pr d theta / dx. */
static void rates(BenardCell *cell, Rates *out)
{
    const BenardSpec *s = &cell->spec;
    int nx = s->nx, nz = s->nz;
    double dx = s->length / nx, dz = 1.0 / nz;
    poisson(cell);
    wall_vorticity(cell);
    const Pair heat = {&cell->psi[0][0], &cell->theta[0][0]};
    const Pair spin = {&cell->psi[0][0], &cell->vort[0][0]};
    for (int i = 0; i < nx; i++) {
        const int col[3] = {(i + nx - 1) % nx, i, (i + 1) % nx};
        int w = col[0], e = col[2];
        for (int j = 1; j < nz; j++) {
            double lap_t =
                (cell->theta[e][j] - 2.0 * cell->theta[i][j] + cell->theta[w][j]) / (dx * dx) +
                (cell->theta[i][j + 1] - 2.0 * cell->theta[i][j] + cell->theta[i][j - 1]) /
                    (dz * dz);
            double lap_v =
                (cell->vort[e][j] - 2.0 * cell->vort[i][j] + cell->vort[w][j]) / (dx * dx) +
                (cell->vort[i][j + 1] - 2.0 * cell->vort[i][j] + cell->vort[i][j - 1]) / (dz * dz);
            double jt = jacobian(&heat, col, j) / (12.0 * dx * dz);
            double jv = jacobian(&spin, col, j) / (12.0 * dx * dz);
            out->theta[i][j] = jt - (cell->psi[e][j] - cell->psi[w][j]) / (2.0 * dx) + lap_t;
            out->vort[i][j] =
                jv + s->prandtl * lap_v -
                s->rayleigh * s->prandtl * (cell->theta[e][j] - cell->theta[w][j]) / (2.0 * dx);
        }
    }
}

double benard_dt(const BenardCell *cell)
{
    const BenardSpec *s = &cell->spec;
    double dx = s->length / s->nx, dz = 1.0 / s->nz;
    double spread = fmax(1.0, s->prandtl) * (1.0 / (dx * dx) + 1.0 / (dz * dz));
    double dt = 0.3 / spread, fastest = 0.0;
    for (int i = 0; i < s->nx; i++) {
        int e = (i + 1) % s->nx, w = (i + s->nx - 1) % s->nx;
        for (int j = 1; j < s->nz; j++) {
            double u = (cell->psi[i][j + 1] - cell->psi[i][j - 1]) / (2.0 * dz);
            double v = (cell->psi[e][j] - cell->psi[w][j]) / (2.0 * dx);
            fastest = fmax(fastest, fabs(u) / dx + fabs(v) / dz);
        }
    }
    if (fastest > 0.0) {
        dt = fmin(dt, 0.4 / fastest);
    }
    return dt;
}

int benard_step(BenardCell *cell, double dt)
{
    if (!(dt > 0.0) || !isfinite(dt)) {
        return -1;
    }
    static _Thread_local Rates first, second;
    static _Thread_local Field theta0, vort0;
    const BenardSpec *s = &cell->spec;
    rates(cell, &first);
    for (int i = 0; i < s->nx; i++) {
        for (int j = 1; j < s->nz; j++) {
            theta0[i][j] = cell->theta[i][j];
            vort0[i][j] = cell->vort[i][j];
            cell->theta[i][j] += dt * first.theta[i][j];
            cell->vort[i][j] += dt * first.vort[i][j];
        }
    }
    rates(cell, &second);
    for (int i = 0; i < s->nx; i++) {
        for (int j = 1; j < s->nz; j++) {
            cell->theta[i][j] = theta0[i][j] + 0.5 * dt * (first.theta[i][j] + second.theta[i][j]);
            cell->vort[i][j] = vort0[i][j] + 0.5 * dt * (first.vort[i][j] + second.vort[i][j]);
        }
    }
    poisson(cell);
    wall_vorticity(cell);
    cell->time += dt;
    return 0;
}

double benard_mode(const BenardCell *cell)
{
    const BenardSpec *s = &cell->spec;
    double sum = 0.0;
    for (int i = 0; i < s->nx; i++) {
        for (int j = 1; j < s->nz; j++) {
            sum += cell->theta[i][j] * cos(2.0 * PI * i / s->nx) * sin(PI * (double)j / s->nz);
        }
    }
    return 4.0 * sum / ((double)s->nx * s->nz);
}

double benard_nusselt(const BenardCell *cell)
{
    const BenardSpec *s = &cell->spec;
    double sum = 0.0;
    for (int i = 0; i < s->nx; i++) {
        sum += (4.0 * cell->theta[i][1] - cell->theta[i][2]) * 0.5 * s->nz;
    }
    return 1.0 - sum / s->nx;
}
