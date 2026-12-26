#include "shear.h"

#include <math.h>
#include <string.h>

#define PI 3.14159265358979323846

/* ---- Rayleigh's equation ------------------------------------------------------------------ */

/* Rayleigh's equation (U - c)(phi'' - k^2 phi) = U'' phi in the variable g = phi' / phi:
 *     g' = k^2 + U'' / (U - c) - g^2.
 * For U = tanh y the growing wave does not travel (c = i ci), and g = a + i b obeys the two real
 * equations below. Returns the real part of g at the centre of the layer, starting from the
 * decaying solution g = k far below it. The wave fits the layer when that real part vanishes. */
typedef struct {
    double k;
    double ci;
} Wave;

static void slope(const Wave *w, double y, const double g[2], double out[2])
{
    double u = tanh(y), sech2 = 1.0 - u * u, curve = -2.0 * u * sech2;
    double denom = u * u + w->ci * w->ci;
    out[0] = w->k * w->k + curve * u / denom - g[0] * g[0] + g[1] * g[1];
    out[1] = curve * w->ci / denom - 2.0 * g[0] * g[1];
}

static double mismatch(const Wave *w, int steps)
{
    const double far = 12.0;
    double h = far / steps, g[2] = {w->k, 0.0};
    for (int n = 0; n < steps; n++) {
        double y = -far + n * h, k1[2], k2[2], k3[2], k4[2], t[2];
        slope(w, y, g, k1);
        t[0] = g[0] + 0.5 * h * k1[0];
        t[1] = g[1] + 0.5 * h * k1[1];
        slope(w, y + 0.5 * h, t, k2);
        t[0] = g[0] + 0.5 * h * k2[0];
        t[1] = g[1] + 0.5 * h * k2[1];
        slope(w, y + 0.5 * h, t, k3);
        t[0] = g[0] + h * k3[0];
        t[1] = g[1] + h * k3[1];
        slope(w, y + h, t, k4);
        g[0] += h * (k1[0] + 2.0 * k2[0] + 2.0 * k3[0] + k4[0]) / 6.0;
        g[1] += h * (k1[1] + 2.0 * k2[1] + 2.0 * k3[1] + k4[1]) / 6.0;
    }
    return g[0];
}

double shear_rayleigh(double k, int steps)
{
    if (!(k > 0.0) || !isfinite(k) || steps < 64 || steps > 100000) {
        return NAN;
    }
    if (k >= 1.0) {
        return 0.0;
    }
    Wave lo = {k, 1e-9}, hi = {k, 1.0};
    double flo = mismatch(&lo, steps), fhi = mismatch(&hi, steps);
    if (!(flo * fhi < 0.0)) {
        return NAN;
    }
    for (int it = 0; it < 60; it++) {
        Wave mid = {k, 0.5 * (lo.ci + hi.ci)};
        double fmid = mismatch(&mid, steps);
        if (fmid * flo > 0.0) {
            lo = mid;
            flo = fmid;
        } else {
            hi = mid;
        }
    }
    return k * 0.5 * (lo.ci + hi.ci);
}

int shear_fastest(int steps, ShearPeak *peak)
{
    if (steps < 64 || steps > 100000) {
        return -1;
    }
    const double golden = 0.5 * (sqrt(5.0) - 1.0);
    double lo = 0.1, hi = 0.9;
    double a = hi - golden * (hi - lo), b = lo + golden * (hi - lo);
    double fa = shear_rayleigh(a, steps), fb = shear_rayleigh(b, steps);
    while (hi - lo > 1e-7) {
        if (fa > fb) {
            hi = b;
            b = a;
            fb = fa;
            a = hi - golden * (hi - lo);
            fa = shear_rayleigh(a, steps);
        } else {
            lo = a;
            a = b;
            fa = fb;
            b = lo + golden * (hi - lo);
            fb = shear_rayleigh(b, steps);
        }
    }
    peak->wavenumber = 0.5 * (lo + hi);
    peak->rate = fmax(fa, fb);
    return 0;
}

/* ---- time stepping ------------------------------------------------------------------------ */

static void poisson(ShearFlow *flow)
{
    const ShearSpec *s = &flow->spec;
    int nx = s->nx, ny = s->ny;
    if (nx < 3 || nx > SHEAR_NX || ny < 2 || ny > SHEAR_NY) {
        return;
    }
    double dx = s->length / nx, dy = s->height / ny;
    double rhs[SHEAR_NX] = {0.0}, gamma[SHEAR_NX] = {0.0}, z[SHEAR_NX] = {0.0};
    static _Thread_local double hat[SHEAR_NY][SHEAR_NX];
    for (int m = 1; m < ny; m++) {
        for (int i = 0; i < nx; i++) {
            double sum = 0.0;
            for (int j = 1; j < ny; j++) {
                sum += flow->vort[i][j] * flow->sine[m][j];
            }
            rhs[i] = sum * dx * dx;
        }
        double sh = sin(0.5 * PI * m / ny);
        double diag = 2.0 + 4.0 * sh * sh * dx * dx / (dy * dy);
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
        flow->psi[i][0] = 0.0;
        flow->psi[i][ny] = 0.0;
        for (int j = 1; j < ny; j++) {
            double sum = 0.0;
            for (int m = 1; m < ny; m++) {
                sum += hat[m][i] * flow->sine[m][j];
            }
            flow->psi[i][j] = 2.0 * sum / ny;
        }
    }
}

static double height_of(const ShearSpec *s, int j) { return ((double)j / s->ny - 0.5) * s->height; }

int shear_init(ShearFlow *flow, const ShearSpec *spec)
{
    if (spec->nx < 8 || spec->nx > SHEAR_NX || spec->ny < 16 || spec->ny > SHEAR_NY ||
        !(spec->length > 0.0) || !isfinite(spec->length) || !(spec->height > 0.0) ||
        !isfinite(spec->height) || !(spec->viscosity >= 0.0) || !isfinite(spec->viscosity)) {
        return -1;
    }
    memset(flow, 0, sizeof *flow);
    flow->spec = *spec;
    for (int m = 1; m < spec->ny; m++) {
        for (int j = 1; j < spec->ny; j++) {
            flow->sine[m][j] = sin(PI * m * j / spec->ny);
        }
    }
    shear_seed(flow, 0.0);
    return 0;
}

void shear_seed(ShearFlow *flow, double amplitude)
{
    const ShearSpec *s = &flow->spec;
    for (int i = 0; i < s->nx; i++) {
        double shift = amplitude * cos(2.0 * PI * i / s->nx);
        for (int j = 0; j <= s->ny; j++) {
            double c = cosh(height_of(s, j) - shift);
            flow->vort[i][j] = 1.0 / (c * c);
        }
    }
    poisson(flow);
}

typedef struct {
    const double *p;
    const double *q;
} Pair;

#define P(i, j) f->p[(i) * (SHEAR_NY + 1) + (j)]
#define Q(i, j) f->q[(i) * (SHEAR_NY + 1) + (j)]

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

typedef double Field[SHEAR_NX][SHEAR_NY + 1];

/* d vort / dt = J(psi, vort) + nu laplacian vort; the walls keep their vorticity. */
static void rate(ShearFlow *flow, Field out)
{
    const ShearSpec *s = &flow->spec;
    int nx = s->nx, ny = s->ny;
    double dx = s->length / nx, dy = s->height / ny;
    poisson(flow);
    const Pair spin = {&flow->psi[0][0], &flow->vort[0][0]};
    for (int i = 0; i < nx; i++) {
        const int col[3] = {(i + nx - 1) % nx, i, (i + 1) % nx};
        int w = col[0], e = col[2];
        for (int j = 1; j < ny; j++) {
            double lap =
                (flow->vort[e][j] - 2.0 * flow->vort[i][j] + flow->vort[w][j]) / (dx * dx) +
                (flow->vort[i][j + 1] - 2.0 * flow->vort[i][j] + flow->vort[i][j - 1]) / (dy * dy);
            out[i][j] = jacobian(&spin, col, j) / (12.0 * dx * dy) + s->viscosity * lap;
        }
    }
}

double shear_dt(const ShearFlow *flow)
{
    const ShearSpec *s = &flow->spec;
    double dx = s->length / s->nx, dy = s->height / s->ny, fastest = 1.0 / dx;
    for (int i = 0; i < s->nx; i++) {
        int e = (i + 1) % s->nx, w = (i + s->nx - 1) % s->nx;
        for (int j = 1; j < s->ny; j++) {
            double u = (flow->psi[i][j + 1] - flow->psi[i][j - 1]) / (2.0 * dy);
            double v = (flow->psi[e][j] - flow->psi[w][j]) / (2.0 * dx);
            fastest = fmax(fastest, fabs(u) / dx + fabs(v) / dy);
        }
    }
    double dt = 0.5 / fastest;
    if (s->viscosity > 0.0) {
        dt = fmin(dt, 0.4 / (s->viscosity * (1.0 / (dx * dx) + 1.0 / (dy * dy))));
    }
    return dt;
}

/* Third-order strong-stability-preserving Runge-Kutta (Shu and Osher). */
int shear_step(ShearFlow *flow, double dt)
{
    if (!(dt > 0.0) || !isfinite(dt)) {
        return -1;
    }
    static _Thread_local Field start, slope_now;
    const ShearSpec *s = &flow->spec;
    const double keep[3] = {0.0, 0.75, 1.0 / 3.0};
    for (int i = 0; i < s->nx; i++) {
        for (int j = 1; j < s->ny; j++) {
            start[i][j] = flow->vort[i][j];
        }
    }
    for (int stage = 0; stage < 3; stage++) {
        rate(flow, slope_now);
        for (int i = 0; i < s->nx; i++) {
            for (int j = 1; j < s->ny; j++) {
                flow->vort[i][j] = keep[stage] * start[i][j] +
                                   (1.0 - keep[stage]) * (flow->vort[i][j] + dt * slope_now[i][j]);
            }
        }
    }
    poisson(flow);
    flow->time += dt;
    return 0;
}

double shear_wave_energy(const ShearFlow *flow)
{
    const ShearSpec *s = &flow->spec;
    double dx = s->length / s->nx, total = 0.0;
    for (int j = 1; j < s->ny; j++) {
        double re = 0.0, im = 0.0;
        for (int i = 0; i < s->nx; i++) {
            int e = (i + 1) % s->nx, w = (i + s->nx - 1) % s->nx;
            double v = -(flow->psi[e][j] - flow->psi[w][j]) / (2.0 * dx);
            re += v * cos(2.0 * PI * i / s->nx);
            im += v * sin(2.0 * PI * i / s->nx);
        }
        total += (re * re + im * im) / ((double)s->nx * s->nx);
    }
    return total / s->ny;
}

double shear_circulation(const ShearFlow *flow)
{
    const ShearSpec *s = &flow->spec;
    double total = 0.0;
    for (int i = 0; i < s->nx; i++) {
        for (int j = 0; j <= s->ny; j++) {
            total += (j == 0 || j == s->ny ? 0.5 : 1.0) * flow->vort[i][j];
        }
    }
    return total * s->height / ((double)s->nx * s->ny);
}
