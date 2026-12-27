#include "darcy.h"

#include <math.h>
#include <string.h>

static int positive(double x) { return x > 0.0 && isfinite(x); }

int darcy_init(Darcy *bed, DarcyBed spec)
{
    if (spec.nx < 1 || spec.nx > DARCY_NX || spec.nz < 1 || spec.nz > DARCY_NZ ||
        !positive(spec.cell) || !positive(spec.permeability) || !positive(spec.viscosity)) {
        return -1;
    }
    memset(bed, 0, sizeof *bed);
    bed->nx = spec.nx;
    bed->nz = spec.nz;
    bed->cell = spec.cell;
    bed->viscosity = spec.viscosity;
    for (int c = 0; c < spec.nx * spec.nz; c++) {
        bed->k[c] = spec.permeability;
    }
    for (int i = 0; i < spec.nx; i++) {
        bed->ground[i] = NAN;
    }
    return 0;
}

/* Flow through the face of two square cells for a unit pressure difference, times the viscosity. */
static double between(double ka, double kb) { return 2.0 * ka * kb / (ka + kb); }

/* out = minus the net inflow of every cell for the pressures p and an open ground at pressure 0. */
static void balance(const Darcy *bed, const double *p, double *out)
{
    int nx = bed->nx, nz = bed->nz;
    memset(out, 0, sizeof(double) * (size_t)(nx * nz));
    for (int j = 0; j < nz; j++) {
        for (int i = 0; i < nx; i++) {
            int c = i + nx * j;
            if (i + 1 < nx) {
                double flow = between(bed->k[c], bed->k[c + 1]) * (p[c] - p[c + 1]);
                out[c] += flow;
                out[c + 1] -= flow;
            }
            if (j + 1 < nz) {
                double flow = between(bed->k[c], bed->k[c + nx]) * (p[c] - p[c + nx]);
                out[c] += flow;
                out[c + nx] -= flow;
            }
            if (j == 0 && !isnan(bed->ground[i])) {
                out[c] += 2.0 * bed->k[c] * p[c]; /* half a cell to the ground */
            }
        }
    }
}

static double dot(const double *a, const double *b, int n)
{
    double sum = 0.0;
    for (int c = 0; c < n; c++) {
        sum += a[c] * b[c];
    }
    return sum;
}

int darcy_solve(Darcy *bed)
{
    static double r[DARCY_CELLS], d[DARCY_CELLS], ad[DARCY_CELLS];
    int n = bed->nx * bed->nz, open = 0;
    balance(bed, bed->p, ad);
    double scale = 0.0;
    for (int c = 0; c < n; c++) {
        double source = 0.0;
        if (c < bed->nx && !isnan(bed->ground[c])) {
            source = 2.0 * bed->k[c] * bed->ground[c];
            open = 1;
        }
        r[c] = d[c] = source - ad[c];
        scale += source * source;
    }
    if (!open) {
        return -1;
    }
    double rr = dot(r, r, n), goal = 1e-24 * scale;
    for (int k = 0; k < 20 * (bed->nx + bed->nz) + 1000; k++) {
        if (rr <= goal) {
            return k;
        }
        balance(bed, d, ad);
        double step = rr / dot(d, ad, n);
        for (int c = 0; c < n; c++) {
            bed->p[c] += step * d[c];
            r[c] -= step * ad[c];
        }
        double next = dot(r, r, n);
        for (int c = 0; c < n; c++) {
            d[c] = r[c] + next / rr * d[c];
        }
        rr = next;
    }
    return -1;
}

double darcy_flow(const Darcy *bed, DarcyRange columns)
{
    double sum = 0.0;
    for (int i = columns.first; i < columns.last; i++) {
        if (!isnan(bed->ground[i])) {
            sum += 2.0 * bed->k[i] * (bed->ground[i] - bed->p[i]) / bed->viscosity;
        }
    }
    return sum;
}

/* K(m) from its complementary modulus, by the arithmetic-geometric mean. */
static double elliptic(double complement)
{
    double a = 1.0, g = complement;
    for (int k = 0; k < 40 && a - g > 1e-16 * a; k++) {
        double mean = 0.5 * (a + g);
        g = sqrt(a * g);
        a = mean;
    }
    return 1.57079632679489661923 / a;
}

double darcy_dam_formula(DarcyDam dam)
{
    if (!positive(dam.half_base) || !positive(dam.depth)) {
        return NAN;
    }
    double angle = 1.57079632679489661923 * dam.half_base / dam.depth;
    double m = tanh(angle), complement = 1.0 / cosh(angle);
    return elliptic(m) / (2.0 * elliptic(complement));
}
