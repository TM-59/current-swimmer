/* Regenerates every plotted figure of docs/theory and the table of measured values
 * (docs/theory/figures/values.md). Run with `make theory-figs`. Each figure is produced by the
 * same fluid solver (src/fluid.c), disc model (src/swimmer.c), browser adapter (src/view.c) and
 * story layer (src/journey.c) the program uses; nothing here changes them. */
#include "../src/benard.h"
#include "../src/darcy.h"
#include "../src/fluid.h"
#include "../src/journey.h"
#include "../src/pipe.h"
#include "../src/potential.h"
#include "../src/render.h"
#include "../src/shear.h"
#include "../src/stokes.h"
#include "../src/svg.h"
#include "../src/swimmer.h"
#include "../src/venturi.h"
#include "../src/view.h"
#include "../src/wake.h"
#include "../src/waves.h"
#include "story_run.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#define PI 3.14159265358979323846
#define MAXN 4096
#define AT(f, i, j) ((i) + ((f)->n + 2) * (j))

static char dir[512];
static FILE *values;
static float xs[MAXN], ya[MAXN], yb[MAXN], yc[MAXN];

static const char *path(const char *name)
{
    static char buf[640];
    (void)snprintf(buf, sizeof buf, "%s/%s", dir, name);
    return buf;
}

static void plot(const char *name, const char *title, const char *xl, const char *yl, int count,
                 const Series *s, int ns)
{
    if (svg_plot(path(name), &(Chart){title, xl, yl}, xs, count, s, ns) != 0) {
        (void)fprintf(stderr, "cannot write %s\n", name);
        exit(1);
    }
}

/* One row of the measured-values table: id | what | measured | theory | error (relative; absolute
 * when theory is 0). */
static void value(const char *id, const char *what, double measured, double theory)
{
    double err = theory != 0.0 ? fabs(measured / theory - 1.0) : fabs(measured - theory);
    (void)fprintf(values, "| `%s` | %s | %.6g | %.6g | %.2e |\n", id, what, measured, theory, err);
}

static void must(int failed)
{
    if (failed) {
        (void)fprintf(stderr, "out of memory\n");
        exit(1);
    }
}

/* The cell of streamfunction psi = A sin(pi x) sin(pi y): u = dpsi/dy, v = -dpsi/dx. It satisfies
 * the walls exactly (no flow through them, no shear on them) and is an exact decaying solution of
 * the Navier-Stokes equations. */
static void set_cell(Fluid *f, double amp)
{
    int n = f->n;
    double h = 1.0 / n;
    for (int j = 0; j <= n + 1; j++) {
        for (int i = 0; i <= n + 1; i++) {
            double x = (i - 0.5) * h, y = (j - 0.5) * h;
            f->u[AT(f, i, j)] = (float)(amp * PI * sin(PI * x) * cos(PI * y));
            f->v[AT(f, i, j)] = (float)(-amp * PI * cos(PI * x) * sin(PI * y));
        }
    }
}

static double momentum_x(const Fluid *f)
{
    double sum = 0.0;
    for (int j = 1; j <= f->n; j++) {
        for (int i = 1; i <= f->n; i++) {
            sum += f->u[AT(f, i, j)];
        }
    }
    return sum / ((double)f->n * f->n);
}

/* S03: the walls. A jet aimed at the right wall: the normal velocity is mirrored with its sign
 * flipped in the ghost cell (zero on the wall), the tangential velocity is copied (no shear on the
 * wall). */
static void fig_walls(void)
{
    Fluid f;
    must(fluid_init(&f, (FluidSpec){48, 0.0004f}));
    for (int k = 0; k < 150; k++) {
        fluid_add_force(&f, (ForceBlob){0.75f, 0.42f, 1.2f, 0.5f, 0.07f}, 0.02f);
        fluid_step(&f, 0.02f);
    }
    int n = f.n, row = 24, count = 0;
    for (int i = 30; i <= n + 1; i++, count++) {
        xs[count] = (float)((i - 0.5) / n);
        ya[count] = f.u[AT(&f, i, row)];
        yb[count] = f.v[AT(&f, i, row)];
    }
    double worst_normal = 0.0, worst_tangent = 0.0, flux = 0.0;
    for (int j = 1; j <= n; j++) {
        worst_normal =
            fmax(worst_normal, fabs((double)(f.u[AT(&f, n + 1, j)] + f.u[AT(&f, n, j)])));
        worst_normal = fmax(worst_normal, fabs((double)(f.u[AT(&f, 0, j)] + f.u[AT(&f, 1, j)])));
        worst_tangent =
            fmax(worst_tangent, fabs((double)(f.v[AT(&f, n + 1, j)] - f.v[AT(&f, n, j)])));
        flux += 0.5 * (f.u[AT(&f, n + 1, j)] + f.u[AT(&f, n, j)]) / n;
    }
    value("wall-normal",
          "largest sum u(ghost) + u(first cell), in size, on the left and right walls after 3 s of "
          "a jet (theory 0: no flow through the wall)",
          worst_normal, 0.0);
    value("wall-tangent",
          "largest difference v(ghost) - v(first cell), in size, on the right wall (theory 0: no "
          "shear, a free-slip wall)",
          worst_tangent, 0.0);
    value("wall-flux",
          "volume flux through the right wall, sum of the face velocities x h (theory 0)", flux,
          0.0);
    value("wall-slip",
          "tangential speed in the first cell at the wall where the jet strikes it: not zero, the "
          "wall does not hold the water",
          fabs((double)(f.v[AT(&f, n, row + 6)])), 0.0);
    Series s[] = {{"u (normal)", ya, "#1f77b4"}, {"v (tangential)", yb, "#d62728"}};
    plot("walls.svg", "A jet meeting the right wall (last point is the ghost cell)", "x [domain]",
         "velocity [domain/s]", count, s, 2);
    fluid_free(&f);
}

/* S04: implicit diffusion. A weak cell (so advection is negligible) decays as exp(-2 nu pi^2 t). */
static void fig_diffusion(void)
{
    Fluid f;
    float visc = 0.005f, dt = 0.02f;
    must(fluid_init(&f, (FluidSpec){48, visc}));
    set_cell(&f, 1e-3);
    int n = f.n, c = n / 4, count = 0;
    double h = 1.0 / n, u0 = f.u[AT(&f, n / 2, c)];
    double lambda = 2.0 * (2.0 - 2.0 * cos(PI * h)) /
                    (h * h); /* eigenvalue of the 5-point Laplacian for this mode */
    double per_step = 1.0 / (1.0 + visc * dt * lambda), meas = 1.0;
    for (int k = 0; k <= 1000; k++) {
        if (k % 10 == 0) {
            xs[count] = (float)k * dt;
            ya[count] = (float)(f.u[AT(&f, n / 2, c)] / u0);
            yb[count] = (float)exp(-2.0 * visc * PI * PI * k * dt);
            yc[count] = (float)pow(per_step, k);
            count++;
        }
        if (k == 500) {
            meas = f.u[AT(&f, n / 2, c)] / u0;
        }
        if (k < 1000) {
            fluid_step(&f, dt);
        }
    }
    value("diffusion-decay",
          "amplitude of a weak cell after 10 s, nu = 0.005, relative to the start (theory exp(-2 "
          "nu pi^2 t))",
          meas, exp(-2.0 * 0.005 * PI * PI * 10.0));
    value("diffusion-discrete",
          "the same against the backward-Euler factor 1 / (1 + nu dt lambda_h) to the 500th power",
          meas, pow(per_step, 500));
    /* Unconditional stability: a step 500 times the explicit limit h^2 / (4 nu). */
    Fluid g;
    must(fluid_init(&g, (FluidSpec){48, 0.05f}));
    set_cell(&g, 1e-3);
    double e0 = fluid_kinetic_energy(&g), worst = 0.0;
    float big = (float)(500.0 * h * h / (4.0 * 0.05));
    for (int k = 0; k < 20; k++) {
        fluid_step(&g, big);
        worst = fmax(worst, fluid_kinetic_energy(&g) / e0);
    }
    value("diffusion-big-step",
          "largest energy ratio over 20 steps of 500 x the explicit limit h^2 / (4 nu) (stable "
          "means it never exceeds 1)",
          worst, 0.0);
    Series s[] = {{"solver", ya, "#1f77b4"},
                  {"exp(-2 nu pi^2 t)", yb, "#d62728"},
                  {"backward Euler", yc, "#2ca02c"}};
    plot("diffusion.svg", "Viscous decay of a weak cell, nu = 0.005", "t [s]", "amplitude / start",
         count, s, 3);
    fluid_free(&f);
    fluid_free(&g);
}

/* S05: semi-Lagrangian advection. With no viscosity the energy should stay; the interpolation
 * removes some. */
static void fig_advection(void)
{
    int sizes[3] = {24, 48, 96};
    float *out[3] = {ya, yb, yc};
    double loss[3], resid[3], grew = 0.0;
    int count = 0;
    for (int m = 0; m < 3; m++) {
        Fluid f;
        must(fluid_init(&f, (FluidSpec){sizes[m], 0.0f}));
        set_cell(&f, 0.1);
        double e0 = fluid_kinetic_energy(&f), prev = e0, peak0 = fluid_max_abs_vorticity(&f);
        count = 0;
        for (int k = 0; k <= 500; k++) {
            double e = fluid_kinetic_energy(&f);
            if (k % 5 == 0) {
                xs[count] = (float)(k * 0.02);
                out[m][count] = (float)(e / e0);
                count++;
            }
            grew = fmax(grew, e / prev - 1.0);
            prev = e;
            if (k < 500) {
                fluid_step(&f, 0.02f);
            }
        }
        loss[m] = 1.0 - fluid_kinetic_energy(&f) / e0;
        resid[m] = fluid_max_divergence(&f) / fluid_max_abs_vorticity(&f);
        if (m == 1) {
            value("advection-max-principle",
                  "largest vorticity after 10 s over the largest at the start, n = 48, no "
                  "viscosity (bilinear interpolation cannot overshoot: at most 1)",
                  fluid_max_abs_vorticity(&f) / peak0, 1.0);
        }
        fluid_free(&f);
    }
    value("advection-loss-24",
          "energy lost in 10 s by a cell of speed 0.31 with zero viscosity, n = 24 (ideal 0; "
          "numerical diffusion)",
          loss[0], 0.0);
    value("advection-loss-48", "the same on the game's grid, n = 48", loss[1], 0.0);
    value("advection-loss-96", "the same, n = 96", loss[2], 0.0);
    value("residual-24",
          "divergence left over the largest vorticity at the end of that run, n = 24 (0 for an "
          "exact pressure solve)",
          resid[0], 0.0);
    value("residual-48", "the same, n = 48", resid[1], 0.0);
    value("residual-96", "the same, n = 96: 24 sweeps reach less far on a finer grid", resid[2],
          0.0);
    value("advection-nu-48",
          "viscosity that would cause the n = 48 loss, -ln(1 - loss) / (4 pi^2 t) (compare the "
          "game's 0.0004)",
          -log(1.0 - loss[1]) / (4.0 * PI * PI * 10.0), 0.0);
    value("advection-no-growth",
          "largest relative energy gain in any single step of those runs (theory: none)", grew,
          0.0);
    /* A step far beyond the CFL limit stays bounded. */
    Fluid g;
    must(fluid_init(&g, (FluidSpec){48, 0.0f}));
    set_cell(&g, 0.1);
    double e0 = fluid_kinetic_energy(&g), worst = 0.0;
    for (int k = 0; k < 20; k++) {
        fluid_step(&g, 1.0f);
        worst = fmax(worst, fluid_kinetic_energy(&g) / e0);
    }
    value("advection-big-step",
          "largest energy ratio over 20 steps of dt = 1 s, where the water crosses 15 cells per "
          "step (stable: never above 1)",
          worst, 0.0);
    fluid_free(&g);
    Series s[] = {
        {"n = 24", ya, "#d62728"}, {"n = 48 (game)", yb, "#1f77b4"}, {"n = 96", yc, "#2ca02c"}};
    plot("advection.svg", "Energy of an inviscid cell: lost to interpolation only", "t [s]",
         "energy / start", count, s, 3);
}

/* S06: projection. A force blob makes a divergent field; one step later the divergence is small. */
static void fig_projection(void)
{
    Fluid f;
    must(fluid_init(&f, (FluidSpec){48, 0.0004f}));
    int count = 0;
    double before1 = 0.0, after1 = 0.0, worst_ratio = 0.0;
    for (int k = 0; k < 250; k++) {
        fluid_add_force(&f, (ForceBlob){0.3f, 0.5f, 2.0f, 0.6f, 0.05f}, 0.02f);
        double before = fluid_max_divergence(&f);
        fluid_step(&f, 0.02f);
        double after = fluid_max_divergence(&f);
        if (k == 0) {
            before1 = before;
            after1 = after;
        }
        worst_ratio = fmax(worst_ratio, after / fluid_max_abs_vorticity(&f));
        xs[count] = (float)((k + 1) * 0.02);
        ya[count] = (float)before;
        yb[count] = (float)after;
        yc[count] = fluid_max_abs_vorticity(&f);
        count++;
    }
    value("projection-before",
          "largest divergence, in size, right after the first force blob, before the step [1/s]",
          before1, 0.0);
    value("projection-after",
          "the same after the step: 24 Gauss-Seidel sweeps, twice (an exact solve gives 0)", after1,
          0.0);
    value("projection-ratio",
          "after over before for that first step (the unit test requires below 0.1)",
          after1 / before1, 0.0);
    value("projection-vs-vorticity",
          "largest divergence over largest vorticity after any step of 5 s of forcing (0 for an "
          "exact projection)",
          worst_ratio, 0.0);
    Series s[] = {{"div after the force", ya, "#d62728"},
                  {"div after the step", yb, "#1f77b4"},
                  {"max |vorticity|", yc, "#888888"}};
    plot("projection.svg", "Divergence before and after each step under steady forcing", "t [s]",
         "[1/s]", count, s, 3);
    /* How far 24 sweeps get: the same right-hand side, projected again and again. */
    fluid_free(&f);
    must(fluid_init(&f, (FluidSpec){48, 0.0f}));
    fluid_add_force(&f, (ForceBlob){0.3f, 0.5f, 2.0f, 0.6f, 0.05f}, 0.02f);
    double d0 = fluid_max_divergence(&f);
    fluid_step(&f, 1e-6f);
    (void)d0;
    fluid_free(&f);
}

/* S07: the force blob, and S13: what the closed box does with the momentum. */
static void fig_force(void)
{
    Fluid f;
    must(fluid_init(&f, (FluidSpec){48, 0.0004f}));
    float sigma = 0.04f, fx = 0.006f;
    double area = 2.0 * PI * sigma * sigma;
    fluid_add_force(&f, (ForceBlob){0.5f, 0.5f, (float)(fx / area), 0.0f, sigma}, 0.02f);
    int n = f.n, count = 0;
    for (int i = 1; i <= n; i++, count++) {
        double x = (i - 0.5) / n, y = (24 - 0.5) / n,
               r2 = (x - 0.5) * (x - 0.5) + (y - 0.5) * (y - 0.5);
        xs[count] = (float)x;
        ya[count] = f.u[AT(&f, i, 24)];
        yb[count] = (float)(fx / area * 0.02 * exp(-r2 / (2.0 * sigma * sigma)));
    }
    double put = momentum_x(&f);
    value(
        "force-impulse",
        "momentum added by one blob of force 0.006 for 0.02 s, summed over the grid (theory F dt)",
        put, 0.006 * 0.02);
    value("force-peak",
          "velocity added at the centre cell (theory F dt / (2 pi sigma^2), half a cell off the "
          "centre)",
          f.u[AT(&f, 24, 24)],
          fx / area * 0.02 * exp(-2.0 * (0.5 / n) * (0.5 / n) / (2.0 * sigma * sigma)));
    fluid_step(&f, 0.02f);
    value("box-momentum-1",
          "net x momentum of the water one step later, over the momentum put in (an exact "
          "projection in a closed box leaves 0)",
          momentum_x(&f) / put, 0.0);
    for (int k = 1; k < 100; k++) {
        fluid_step(&f, 0.02f);
    }
    value("box-momentum-100", "the same after 100 steps (2 s)", momentum_x(&f) / put, 0.0);
    for (int k = 100; k < 1000; k++) {
        fluid_step(&f, 0.02f);
    }
    value("box-momentum-1000", "the same after 1000 steps (20 s)", momentum_x(&f) / put, 0.0);
    Series s[] = {{"u added", ya, "#1f77b4"}, {"Gaussian", yb, "#d62728"}};
    plot("force.svg", "One force blob: velocity added along the row through its centre",
         "x [domain]", "u [domain/s]", count, s, 2);
    fluid_free(&f);
}

/* S08, S09: energy, vorticity and circulation of the cell, against the closed forms. */
static void fig_vorticity(void)
{
    Fluid f;
    must(fluid_init(&f, (FluidSpec){48, 0.0004f}));
    set_cell(&f, 0.1);
    int n = f.n, count = 0;
    for (int i = 1; i <= n; i++, count++) {
        double x = (i - 0.5) / n, y = (24 - 0.5) / n;
        xs[count] = (float)x;
        ya[count] = fluid_vorticity_at(&f, i, 24);
        yb[count] = (float)(0.1 * 2.0 * PI * PI * sin(PI * x) * sin(PI * y));
    }
    value("energy-cell", "fluid_kinetic_energy of the cell A = 0.1 (theory A^2 pi^2 / 4)",
          fluid_kinetic_energy(&f), 0.01 * PI * PI / 4.0);
    value("vorticity-centre", "fluid_vorticity_at next to the centre (theory 2 A pi^2 sin sin)",
          fluid_vorticity_at(&f, 24, 24),
          0.1 * 2.0 * PI * PI * sin(PI * 23.5 / 48) * sin(PI * 23.5 / 48));
    value("vorticity-max", "fluid_max_abs_vorticity (theory 2 A pi^2 at the centre)",
          fluid_max_abs_vorticity(&f), 0.2 * PI * PI);
    value("circulation-cell",
          "fluid_total_circulation, the mean vorticity (theory A x 8: the line integral of the "
          "velocity round the walls)",
          fluid_total_circulation(&f), 0.8);
    value("divergence-cell",
          "fluid_max_divergence of the analytic cell (theory 0; central differences of a sine)",
          fluid_max_divergence(&f), 0.0);
    Series s[] = {{"fluid_vorticity_at", ya, "#1f77b4"}, {"2 A pi^2 sin sin", yb, "#d62728"}};
    plot("vorticity.svg", "Vorticity of the cell along the middle row", "x [domain]",
         "vorticity [1/s]", count, s, 2);
    /* Energy of the game's water after one second of strokes, then left alone. */
    Fluid g;
    Swimmer sw;
    must(fluid_init(&g, (FluidSpec){48, 0.0004f}));
    swimmer_init(&sw, (Vec2f){0.2f, 0.5f}, 0.0f);
    count = 0;
    double peak = 0.0, prev = 0.0, grew = 0.0;
    for (int k = 0; k < 1500; k++) {
        Controls c = {0.0f, k < 50};
        swimmer_step(&sw, &g, &c, 0.02f);
        fluid_step(&g, 0.02f);
        double e = fluid_kinetic_energy(&g);
        if (k >= 400 && prev > 0.0) {
            grew = fmax(grew, e / prev - 1.0); /* the disc has stopped pushing by then */
        }
        prev = e;
        peak = fmax(peak, e);
        if (k % 5 == 0) {
            xs[count] = (float)((k + 1) * 0.02);
            ya[count] = (float)(e * 1e6);
            count++;
        }
    }
    value("energy-after-stroke",
          "water energy 30 s after a 1 s stroke over its peak (it only decays once nothing pushes)",
          prev / peak, 0.0);
    value("energy-no-growth",
          "largest relative energy gain in a step from 8 s on, the disc at rest (theory: none)",
          grew, 0.0);
    Series e[] = {{"kinetic energy x 1e6", ya, "#1f77b4"}};
    plot("energy.svg", "Water energy after a one-second stroke", "t [s]",
         "mean u^2/2 x 1e6 [domain^2/s^2]", count, e, 1);
    fluid_free(&f);
    fluid_free(&g);
}

/* S10..S13: the disc. */
static void fig_swimmer(void)
{
    Fluid f;
    Swimmer s;
    must(fluid_init(&f, (FluidSpec){48, 0.0004f}));
    swimmer_init(&s, (Vec2f){0.08f, 0.5f}, 0.0f);
    double meff = 2.0 * PI * 0.03 * 0.03, a0 = 0.006 / meff;
    double wt = (-0.002 + sqrt(0.002 * 0.002 + 4.0 * 0.03 * 0.006)) / (2.0 * 0.03);
    int count = 0;
    double v1 = 0.0, top = 0.0, rel_top = 0.0, re_top = 0.0, drag_top = 0.0, x_stop = 0.0;
    for (int k = 0; k < 400; k++) {
        Controls c = {0.0f, k < 90};
        float uf, vf;
        {
            const Vec2f water = fluid_sample(&f, (Vec2f){s.x, s.y});
            uf = water.x;
            vf = water.y;
        }
        double rel = hypot((double)(s.vx - uf), (double)(s.vy - vf));
        swimmer_step(&s, &f, &c, 0.02f);
        fluid_step(&f, 0.02f);
        if (k == 0) {
            v1 = s.vx;
        }
        if (k < 90 && swimmer_speed(&s) > top) {
            top = swimmer_speed(&s);
            rel_top = rel;
            re_top = reynolds_number((float)top, 2.0f * s.radius, f.visc);
            drag_top = s.drag;
        }
        xs[count] = (float)((k + 1) * 0.02);
        ya[count] = swimmer_speed(&s);
        yb[count] = (float)fmin(a0 * (k + 1) * 0.02, 0.6);
        yc[count] = (float)wt;
        count++;
        x_stop = s.x;
    }
    value("mass-disc", "mass of the disc, area x unit density (theory pi r^2)", s.mass,
          PI * 0.0009);
    value("first-step-speed",
          "speed after the first 0.02 s stroke from rest (theory F dt / (2 m): added mass doubles "
          "the inertia)",
          v1, a0 * 0.02);
    value("terminal-relative",
          "speed through the local water when the disc is fastest (theory: thrust = (0.002 + 0.03 "
          "w) w, w = 0.4152)",
          rel_top, wt);
    value("terminal-speed",
          "speed over the ground at that moment (the disc drags water along with it, so this is "
          "not the same number)",
          top, wt);
    value("drag-at-top",
          "drag force the model reports there (theory: equal to the thrust 0.006 when the speed "
          "has settled)",
          drag_top, 0.006);
    value("reynolds-top",
          "Reynolds number at that speed, diameter 0.06, nu = 0.0004 (theory U D / nu)", re_top,
          top * 0.06 / 0.0004);
    (void)x_stop;
    Series p[] = {{"speed", ya, "#1f77b4"},
                  {"F t / (2 m)", yb, "#2ca02c"},
                  {"terminal 0.415", yc, "#d62728"}};
    plot("swimmer-speed.svg", "Stroke for 1.8 s, then coast", "t [s]", "speed [domain/s]", count, p,
         3);

    /* Drag law: force against relative speed, read back from the model in still water (no time to
     * drag water along). */
    count = 0;
    for (int i = 0; i <= 60; i++) {
        Fluid g;
        Swimmer q;
        must(fluid_init(&g, (FluidSpec){16, 0.0004f}));
        swimmer_init(&q, (Vec2f){0.5f, 0.5f}, 0.0f);
        q.vx = 0.01f * (float)i;
        Controls c = {0.0f, 0};
        swimmer_step(&q, &g, &c, 1e-6f);
        xs[count] = 0.01f * (float)i;
        ya[count] = q.drag * 1000.0f;
        yb[count] = (float)(1000.0 * (0.002 + 0.03 * 0.01 * i) * 0.01 * i);
        yc[count] = 6.0f;
        count++;
        if (i == 50) {
            value("drag-at-0.5",
                  "drag at a relative speed of 0.5 (theory (0.002 + 0.03 x 0.5) x 0.5)", q.drag,
                  0.0085);
        }
        fluid_free(&g);
    }
    Series d[] = {{"drag x 1000", ya, "#1f77b4"},
                  {"(0.002 + 0.03 w) w", yb, "#d62728"},
                  {"thrust x 1000", yc, "#888888"}};
    plot("drag.svg", "Drag on the disc against its speed through the water",
         "relative speed w [domain/s]", "force x 1000", count, d, 3);

    /* Third law: the momentum the two blobs put into the water in one step is minus what the body
     * gained. */
    Fluid g;
    Swimmer q;
    must(fluid_init(&g, (FluidSpec){48, 0.0004f}));
    swimmer_init(&q, (Vec2f){0.5f, 0.5f}, 0.0f);
    q.vx = 0.2f;
    Controls c = {0.0f, 1};
    double before = meff * q.vx;
    swimmer_step(&q, &g, &c, 0.02f);
    value("third-law",
          "momentum given to the water in one step over minus the momentum the disc gained (2 m "
          "dv) (theory 1)",
          momentum_x(&g) / -(meff * q.vx - before), 1.0);
    fluid_free(&g);

    /* Heading and walls. */
    Swimmer t;
    must(fluid_init(&g, (FluidSpec){16, 0.0004f}));
    swimmer_init(&t, (Vec2f){0.5f, 0.5f}, 0.0f);
    Controls turn = {1.0f, 0};
    for (int k = 0; k < 50; k++) {
        swimmer_step(&t, &g, &turn, 0.02f);
    }
    value("turn-rate", "heading after 1 s of full turn (theory 2.5 rad)", t.heading, 2.5);
    swimmer_init(&t, (Vec2f){0.9f, 0.5f}, 0.0f);
    t.vx = 3.0f;
    Controls none = {0.0f, 0};
    for (int k = 0; k < 10; k++) {
        swimmer_step(&t, &g, &none, 0.02f);
    }
    value("wall-clamp-x", "x of a disc thrown at the right wall at speed 3 (theory 1 - radius)",
          t.x, 0.97);
    value("wall-clamp-v",
          "its speed into the wall afterwards (theory 0: the wall takes it all, no bounce)", t.vx,
          0.0);
    fluid_free(&g);
    fluid_free(&f);
}

/* S14: Reynolds number. */
static void fig_reynolds(void)
{
    int count = 0;
    for (int i = 0; i <= 60; i++, count++) {
        xs[count] = 0.01f * (float)i;
        ya[count] = reynolds_number(0.01f * (float)i, 0.06f, 0.0004f);
        yb[count] = reynolds_number(0.01f * (float)i, 0.06f, 0.0004f + 0.0018f);
    }
    value("reynolds-default", "reynolds_number(0.5, 0.06, 0.0004) (theory 75)",
          reynolds_number(0.5f, 0.06f, 0.0004f), 75.0);
    Series s[] = {{"nu = 0.0004 (set)", ya, "#1f77b4"}, {"with numerical 0.0018", yb, "#d62728"}};
    plot("reynolds.svg", "Reynolds number of the disc against its speed", "speed [domain/s]",
         "Re = U D / nu", count, s, 2);
}

/* S15: bilinear sampling. */
static void fig_sample(void)
{
    Fluid f;
    must(fluid_init(&f, (FluidSpec){48, 0.0004f}));
    int n = f.n;
    for (int j = 0; j <= n + 1; j++) {
        for (int i = 0; i <= n + 1; i++) {
            double x = (i - 0.5) / n, y = (j - 0.5) / n;
            f.u[AT(&f, i, j)] = (float)(0.3 + 0.7 * x - 0.2 * y);
            f.v[AT(&f, i, j)] = (float)(0.1 * x + 0.4 * y);
        }
    }
    double worst = 0.0;
    for (int k = 0; k < 500; k++) {
        float x = 0.02f + 0.96f * (float)((k * 37) % 500) / 500.0f,
              y = 0.02f + 0.96f * (float)((k * 91) % 500) / 500.0f, u, v;
        {
            const Vec2f water = fluid_sample(&f, (Vec2f){x, y});
            u = water.x;
            v = water.y;
        }
        worst = fmax(worst, fabs(u - (0.3 + 0.7 * x - 0.2 * y)));
        worst = fmax(worst, fabs(v - (0.1 * x + 0.4 * y)));
    }
    value("sample-linear",
          "largest error of fluid_sample on a linear field at 500 points (theory 0: bilinear "
          "interpolation is exact for it)",
          worst, 0.0);
    set_cell(&f, 0.1);
    int count = 0;
    double worst_sine = 0.0;
    for (int k = 0; k <= 480; k++, count++) {
        float x = (float)k / 480.0f, u = fluid_sample(&f, (Vec2f){x, 0.25f}).x;
        double exact = 0.1 * PI * sin(PI * x) * cos(PI * 0.25);
        xs[count] = x;
        ya[count] = u;
        yb[count] = (float)exact;
        if (x > 0.02f && x < 0.98f) {
            worst_sine = fmax(worst_sine, fabs(u - exact));
        }
    }
    value("sample-sine",
          "largest error sampling the cell's u along y = 0.25 (second order: about (pi h)^2 / 8 of "
          "the amplitude 0.22)",
          worst_sine, 0.0);
    float u, v;
    {
        const Vec2f water = fluid_sample(&f, (Vec2f){-3.0f, 9.0f});
        u = water.x;
        v = water.y;
    }
    value("sample-clamped",
          "u sampled far outside the square: clamped to the corner cell, finite (1 = finite)",
          isfinite(u) && isfinite(v), 1.0);
    Series s[] = {{"fluid_sample", ya, "#1f77b4"}, {"exact", yb, "#d62728"}};
    plot("sample.svg", "Sampling between cell centres: u of the cell along y = 0.25", "x [domain]",
         "u [domain/s]", count, s, 2);
    fluid_free(&f);
}

/* S16: the browser adapter reads the same model. */
static void val_view(void)
{
    if (view_init()) {
        (void)fprintf(stderr, "view_init failed\n");
        exit(1);
    }
    for (int k = 0; k < 50; k++) {
        view_step(0.0f, 1);
    }
    const float *st = view_state();
    Fluid f;
    Swimmer s;
    must(fluid_init(&f, (FluidSpec){VIEW_GRID, 0.0004f}));
    swimmer_init(&s, (Vec2f){0.5f, 0.5f}, 0.0f);
    Controls c = {0.0f, 1};
    for (int k = 0; k < 50; k++) {
        swimmer_step(&s, &f, &c, 0.02f);
        fluid_step(&f, 0.02f);
    }
    value("view-time", "VIEW_TIME after 50 calls of view_step (theory 50 x 0.02 s)", st[VIEW_TIME],
          1.0);
    value("view-speed",
          "VIEW_SPEED after 1 s of strokes, against the same 50 steps made directly (the adapter "
          "starts the disc where it starts it; speed only)",
          st[VIEW_SPEED], swimmer_speed(&s));
    value("view-radius", "VIEW_RADIUS (theory 0.03, the disc that collides and drags)",
          st[VIEW_RADIUS], 0.03);
    fluid_free(&f);
}

/* S17: the sluice jet after its 10 s spin-up, for three strengths. */
static void fig_jet(void)
{
    float flows[3] = {0.30f, 0.45f, 0.62f};
    float *out[3] = {ya, yb, yc};
    int count = 0;
    double at_start[3], peak[3];
    for (int m = 0; m < 3; m++) {
        Fluid f;
        must(fluid_init(&f, (FluidSpec){48, 0.0004f}));
        for (int k = 0; k < 500; k++) {
            fluid_add_force(&f, (ForceBlob){0.96f, 0.5f, -flows[m], 0.0f, 0.07f}, 0.02f);
            fluid_step(&f, 0.02f);
        }
        count = 0;
        peak[m] = 0.0;
        for (int k = 0; k <= 96; k++, count++) {
            float x = (float)k / 96.0f, u = fluid_sample(&f, (Vec2f){x, 0.5f}).x;
            xs[count] = x;
            out[m][count] = -u;
            peak[m] = fmax(peak[m], -u);
        }
        float u = fluid_sample(&f, (Vec2f){0.12f, 0.5f}).x;
        at_start[m] = -u;
        fluid_free(&f);
    }
    Journey j;
    if (journey_init(&j, JE_ALL)) {
        exit(1);
    }
    journey_answer(&j, 0);
    float u = fluid_sample(&j.water, (Vec2f){0.12f, 0.5f}).x;
    value("jet-game-start",
          "current against the swimmer where reach 1 starts, from the game layer itself (against "
          "the stand-alone spin-up at strength 0.45)",
          -u, at_start[1]);
    value("jet-flow-reach1", "sluice strength of reach 1 (theory BASE_FLOW[0])", j.flow, 0.45);
    value("jet-peak-0.45",
          "fastest water on the centre line at strength 0.45 [domain/s] (the disc's terminal speed "
          "through water is 0.415)",
          peak[1], 0.0);
    value("jet-peak-0.62", "the same at strength 0.62, the last reach", peak[2], 0.0);
    value("jet-linear",
          "peak at 0.62 over peak at 0.30, against the ratio of the strengths (a jet is not linear "
          "in its forcing)",
          peak[2] / peak[0], 0.62 / 0.30);
    journey_free(&j);
    Series s[] = {{"strength 0.30", ya, "#2ca02c"},
                  {"0.45 (reach 1)", yb, "#1f77b4"},
                  {"0.62 (reach 5)", yc, "#d62728"}};
    plot("jet.svg", "The sluice jet after 10 s: speed towards the swimmer on the centre line",
         "x [domain]", "current [domain/s]", count, s, 3);
}

/* S18: stamina. */
static void fig_stamina(void)
{
    Journey a, b;
    if (journey_init(&a, JE_ALL) || journey_init(&b, 0u)) {
        exit(1);
    }
    journey_answer(&a, 0);
    journey_answer(&b, 0);
    a.fish.heading = b.fish.heading =
        (float)PI; /* facing the left wall: the tail beats, the swimmer goes nowhere */
    int count = 0;
    double empty_a = -1.0, empty_b = -1.0, back_a = -1.0;
    for (int k = 0; k < 600; k++) {
        int stroke = k < 250 || k >= 420;
        journey_step(&a, (JourneyInput){0.0f, stroke});
        journey_step(&b, (JourneyInput){0.0f, stroke});
        double t = (k + 1) * 0.02;
        if (empty_a < 0.0 && a.winded) {
            empty_a = t;
        }
        if (empty_b < 0.0 && b.winded) {
            empty_b = t;
        }
        if (empty_a > 0.0 && back_a < 0.0 && !a.winded) {
            back_a = t;
        }
        xs[count] = (float)t;
        ya[count] = a.stamina;
        yb[count] = b.stamina;
        yc[count] = 0.35f;
        count++;
    }
    value("stamina-empty-pace",
          "seconds of strokes until the swimmer is winded, with Silt setting the pace (theory 1 / "
          "(0.50 x 0.60))",
          empty_a, 1.0 / 0.30);
    value("stamina-empty-alone", "the same with the pace effect off (theory 1 / 0.50)", empty_b,
          2.0);
    value("stamina-back", "seconds winded before strokes work again (theory 0.35 / 0.25)",
          back_a - empty_a, 1.4);
    journey_free(&a);
    journey_free(&b);
    Series s[] = {{"with Silt's pace", ya, "#1f77b4"},
                  {"alone", yb, "#d62728"},
                  {"winded until 0.35", yc, "#888888"}};
    plot("stamina.svg", "Stamina: stroke held for 5 s, coast 3.4 s, stroke again", "t [s]",
         "stamina", count, s, 3);
}

/* S19, S20: marks, holds, sweeps and the easing of the jet. */
static void fig_rules(void)
{
    Journey j;
    if (journey_init(&j, JE_ALL)) {
        exit(1);
    }
    journey_answer(&j, 0);
    int count = 0;
    double first_ease = -1.0, flow0 = j.flow;
    for (int k = 0; k < 1750; k++) {
        journey_step(&j, (JourneyInput){0.0f, 0});
        if (first_ease < 0.0 && j.flow < flow0) {
            first_ease = (k + 1) * 0.02;
        }
        if (k % 5 == 0) {
            xs[count] = (float)((k + 1) * 0.02);
            ya[count] = j.flow;
            yb[count] = j.fish.x;
            count++;
        }
    }
    value("ease-time",
          "seconds a coasting swimmer waits for the jet to weaken the first time (theory "
          "EASE_SECONDS 10)",
          first_ease, 10.0);
    value("ease-factor", "jet strength after 35 s of coasting over the start (theory 0.85^3)",
          j.flow / flow0, 0.85 * 0.85 * 0.85);
    value("coast-drift-x",
          "x of the disc after coasting for 35 s from 0.12: the eddies beside the jet carry it",
          j.fish.x, 0.0);
    value("ease-no-sweep",
          "sweeps counted in those 35 s (the coasting disc is carried round by the return flow and "
          "never loses 0.20 of ground)",
          j.sweeps, 0.0);
    Series s[] = {{"jet strength", ya, "#1f77b4"}, {"swimmer x", yb, "#888888"}};
    plot("easing.svg", "A swimmer who only coasts: the jet eases every 10 s", "t [s]",
         "strength, x [domain]", count, s, 2);
    /* A sweep, on a fresh reach: put the swimmer at 0.60, then let the bookkeeping see it 0.26
     * back. */
    journey_free(&j);
    if (journey_init(&j, JE_ALL)) {
        exit(1);
    }
    journey_answer(&j, 0);
    j.fish.x = 0.60f;
    j.fish.vx = 0.0f;
    journey_step(&j, (JourneyInput){0.0f, 0});
    double flow1 = j.flow;
    int sweeps1 = j.sweeps;
    j.fish.x = 0.34f;
    journey_step(&j, (JourneyInput){0.0f, 0});
    value("sweep-count",
          "sweeps added when the swimmer is found 0.26 behind its best x (theory 1; the rule is a "
          "loss above 0.20)",
          j.sweeps - sweeps1, 1.0);
    value("sweep-on-teleport",
          "sweeps counted before that, when the test moved the swimmer forward by hand (theory 0)",
          sweeps1, 0.0);
    value("sweep-ease", "jet strength after the sweep over before (theory EASE_FLOW 0.85)",
          j.flow / flow1, 0.85);
    value("sweep-banner", "banner raised (theory JB_SWEPT = 2)", j.banner, 2.0);
    /* The gate: within 0.07 of (0.82, 0.5) clears reach 1 and opens the next scene. */
    j.fish.x = 0.80f;
    j.fish.y = 0.52f;
    j.fish.vx = j.fish.vy = 0.0f;
    journey_step(&j, (JourneyInput){0.0f, 0});
    value("gate-clears",
          "reach index after a step taken 0.028 from the gate (theory 1: reach 1 cleared)", j.reach,
          1.0);
    value("gate-scene", "scene opened (theory JS_CULVERT = 1)", j.scene, 1.0);
    /* The ditch: three marks and an 18 s hold at the second. */
    journey_answer(&j, 1);
    value("ditch-marks", "marks on the ditch route (theory 3)", j.marks, 3.0);
    value("ditch-flow", "jet strength in the ditch (theory 0.60 x 0.60)", j.flow, 0.36);
    j.fish.x = j.mark_x[0];
    j.fish.y = j.mark_y[0];
    journey_step(&j, (JourneyInput){0.0f, 0});
    value("weir-hold-need", "journey_hold_need at the weir (theory WEIR_HOLD 18 s)",
          journey_hold_need(&j), 18.0);
    value("hold-radius", "journey_hold_radius (theory 0.14)", journey_hold_radius(), 0.14);
    int steps = 0;
    while (j.mark == 1 && steps < 2000) {
        j.fish.x = j.mark_x[1];
        j.fish.y = j.mark_y[1];
        j.fish.vx = j.fish.vy = 0.0f;
        journey_step(&j, (JourneyInput){0.0f, 0});
        steps++;
    }
    value("weir-hold-time", "seconds held on the weir mark before the next mark opens (theory 18)",
          steps * 0.02, 18.0);
    journey_free(&j);
}

/* S21: scenes and whole journeys, flown by the bench's policy. */
static void val_story(void)
{
    RunResult stay, leave;
    run_journey(&(RunPlan){sub_seed(20261111ULL, 0, 9), JE_ALL, {0, 0}}, &stay);
    run_journey(&(RunPlan){sub_seed(20261111ULL, 0, 9), JE_ALL, {0, 1}}, &leave);
    value("scenes-shown",
          "scenes opened in one whole journey (theory 8: outlet, culvert, eddy, warm, taste, "
          "reeds, surge, spring)",
          stay.order_len, 8.0);
    value("ending-stay", "journey_ending after staying with Silt (theory 0)", stay.ending, 0.0);
    value("ending-leave", "journey_ending after leaving at once (theory 1)", leave.ending, 1.0);
    value("journey-time-stay",
          "swimming seconds of that journey, staying (one run of the bench policy; no theory)",
          stay.seconds, 0.0);
    value("journey-time-leave", "the same policy leaving at once", leave.seconds, 0.0);
    value("heavy-scenes", "scenes that journey_heavy marks (theory 2: reeds, surge)",
          journey_heavy(JS_REEDS) + journey_heavy(JS_SURGE) + journey_heavy(JS_OUTLET) +
              journey_heavy(JS_CULVERT) + journey_heavy(JS_EDDY) + journey_heavy(JS_WARM) +
              journey_heavy(JS_TASTE) + journey_heavy(JS_SPRING),
          2.0);
    value("choice-scenes", "scenes with two options (theory 2: culvert, reeds)",
          (journey_options(JS_CULVERT) == 2) + (journey_options(JS_REEDS) == 2) +
              (journey_options(JS_OUTLET) == 2) + (journey_options(JS_SPRING) == 2),
          2.0);
    Journey j;
    if (journey_init(&j, JE_ALL)) {
        exit(1);
    }
    value("scene-first", "scene open right after journey_init (theory JS_OUTLET = 0)", j.scene,
          0.0);
    value("ending-before", "journey_ending before the spring (theory -1)", journey_ending(&j),
          -1.0);
    journey_free(&j);
}

/* ------------------------------------------------------------------ M2: the cylinder wake (page 5)
 * Every run starts from the same nudged uniform flow and measures over the second half of the run
 * (wake_stats). The runs are independent, so they go to child processes (at most WAKE_JOBS at a
 * time); each child writes its result into a pipe. Order and values do not depend on the
 * scheduling. */
#define WAKE_JOBS 4
#define TRACE 1024
#define TRACE_EVERY 4
#define CV_HALF 1.5f

typedef struct {
    WakeSetup setup;
    int first_order, split;
    float t_end, dt_scale;
    const char *svg, *title;
} WakeJob;

typedef struct {
    WakeStats s;
    float lr, maxdiv, sweeps, cpu, dt, mass, cd_cv, inside;
    int steps, traced;
    float t[TRACE], cl[TRACE], cd[TRACE];
} WakeOut;

/* The default channel (16 x 8 D, centre 4 D from the inflow) on `cells` per diameter, 100 D/U. */
static WakeJob wjob(int cells, float re)
{
    WakeJob j = {{cells, re, WAKE_LX, WAKE_LY, WAKE_CX, 0.0f, 0}, 0, 0, 100.0f, 1.0f, NULL, NULL};
    return j;
}

/* Channel size in diameters: total length, cylinder distance from the inlet, height. */
typedef struct {
    int length, upstream, height;
} Channel;

static WakeJob wdomain(float re, Channel channel)
{
    int length = channel.length, upstream = channel.upstream, height = channel.height;
    WakeJob j = wjob(8, re);
    j.setup.length = length;
    j.setup.upstream = upstream;
    j.setup.height = height;
    return j;
}

static void wake_job(const WakeJob *job, WakeOut *out)
{
    Wake w;
    memset(out, 0, sizeof *out);
    if (wake_init_setup(&w, &job->setup)) {
        exit(1);
    }
    w.first_order = job->first_order;
    w.split_penalty = job->split;
    clock_t start = clock();
    float dt = wake_dt(&w) * job->dt_scale;
    int steps = (int)(job->t_end / dt + 0.5f);
    float *cl = malloc((size_t)steps * sizeof(float)), *cd = malloc((size_t)steps * sizeof(float));
    float *cv = malloc((size_t)steps * sizeof(float));
    if (!cl || !cd || !cv) {
        exit(1);
    }
    double sweeps = 0.0;
    for (int k = 0; k < steps; k++) {
        wake_step(&w, dt);
        cl[k] = wake_lift_coefficient(&w);
        cd[k] = wake_drag_coefficient(&w);
        cv[k] = wake_control_volume_drag(&w, CV_HALF);
        sweeps += w.sweeps;
        if (k % TRACE_EVERY == 0 && out->traced < TRACE) {
            out->t[out->traced] = (float)w.t;
            out->cl[out->traced] = cl[k];
            out->cd[out->traced] = cd[k];
            out->traced++;
        }
    }
    out->s = wake_stats(cl, cd, (WakeWindow){steps, steps / 2, dt});
    out->cd_cv = wake_stats(cl, cv, (WakeWindow){steps, steps / 2, dt}).cd_mean;
    out->lr = wake_recirculation_length(&w);
    out->maxdiv = wake_max_divergence(&w);
    out->sweeps = (float)(sweeps / steps);
    out->steps = steps;
    out->dt = dt;
    float ui, vi;
    {
        const Vec2f flow = wake_sample(&w, (Vec2f){w.cx, w.cy});
        ui = flow.x;
        vi = flow.y;
    }
    out->inside = sqrtf(ui * ui + vi * vi);
    double in = 0.0, outflow = 0.0;
    for (int j = 0; j < w.ny; j++) {
        float u = wake_sample(&w, (Vec2f){0.0f, ((float)j + 0.5f) * w.h}).x;
        in += u;
        u = wake_sample(&w, (Vec2f){(float)w.length, ((float)j + 0.5f) * w.h}).x;
        outflow += u;
    }
    out->mass = (float)(outflow / in - 1.0);
    out->cpu = (float)((double)(clock() - start) / CLOCKS_PER_SEC);
    if (job->svg && render_wake_svg(&w, (SvgFigure){path(job->svg), job->title})) {
        exit(1);
    }
    free(cl);
    free(cd);
    free(cv);
    wake_free(&w);
}

static void wake_run_all(const WakeJob *jobs, WakeOut *outs, int count)
{
    int next = 0, running = 0, fds[64];
    pid_t pids[64];
    int done = 0;
    while (done < count) {
        while (running < WAKE_JOBS && next < count) {
            int fd[2];
            if (pipe(fd)) {
                exit(1);
            }
            pid_t pid = fork();
            if (pid < 0) {
                exit(1);
            }
            if (pid == 0) {
                close(fd[0]);
                static WakeOut out;
                wake_job(&jobs[next], &out);
                const char *p = (const char *)&out;
                size_t left = sizeof out;
                while (left > 0) {
                    ssize_t wrote = write(fd[1], p, left);
                    if (wrote <= 0) {
                        _exit(1);
                    }
                    p += wrote;
                    left -= (size_t)wrote;
                }
                _exit(0);
            }
            close(fd[1]);
            fds[next] = fd[0];
            pids[next] = pid;
            next++;
            running++;
        }
        /* Collect the oldest running job (reading drains its pipe so the child can finish). */
        int k = done;
        char *p = (char *)&outs[k];
        size_t left = sizeof outs[k];
        while (left > 0) {
            ssize_t got = read(fds[k], p, left);
            if (got <= 0) {
                (void)fprintf(stderr, "wake job %d failed\n", k);
                exit(1);
            }
            p += got;
            left -= (size_t)got;
        }
        close(fds[k]);
        int status;
        waitpid(pids[k], &status, 0);
        if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) {
            (void)fprintf(stderr, "wake job %d failed\n", k);
            exit(1);
        }
        const WakeSetup *s = &jobs[k].setup;
        (void)fprintf(
            stderr,
            "wake: Re %.0f n %d %dx%d up %d shift %.2f%s%s dt x%.2f: St %.4f C_D %.4f (box "
            "%.4f) C_L amp %.4f L %.3f (%.0f s)\n",
            s->reynolds, s->cells, s->length, s->height, s->upstream, s->wall_shift,
            jobs[k].first_order ? " first-order" : "", jobs[k].split ? " split" : "",
            jobs[k].dt_scale, outs[k].s.strouhal, outs[k].s.cd_mean, outs[k].cd_cv,
            outs[k].s.cl_amp, outs[k].lr, outs[k].cpu);
        done++;
        running--;
    }
}

/* Roshko (1954), NACA Report 1191, eq. (2a), 50 < Re < 150: St = 0.212 (1 - 21.2 / Re). Used at 150
 * and above only as a guide. */
static float roshko(float re) { return 0.212f * (1.0f - 21.2f / re); }
/* Williamson (1989), J. Fluid Mech. 206, eq. (6), parallel shedding, data for Re 49..178. */
static float williamson(float re) { return -3.3265f / re + 0.1816f + 1.6e-4f * re; }

/* Two-dimensional computations in very wide domains, Qu et al. (2013), J. Fluids Struct. 39, Table
 * 3: mean C_D and St at Re 100, 150, 200. */
static const float QU_CD[3] = {1.317f, 1.305f, 1.316f};
static const float QU_ST[3] = {0.1649f, 0.1841f, 0.1958f};
/* Steady flow: C_D and closed-wake length L/D. Re 20: Dennis & Chang (1970) as tabulated by Fujii &
 * Omori (2025); Re 40: Gautier, Biau & Lamballais (2013), Table 2. */
#define LIT_CD20 2.05
#define LIT_LR20 0.94
#define LIT_CD40 1.4931
#define LIT_LR40 2.2360

static void fig_wake(void)
{
    enum { NRE = 9 };
    enum {
        J_FIRST = NRE,
        J_DT,
        J_N6,
        J_N12,
        J_N16,
        J_H16,
        J_H24,
        J_SPLIT,
        J_SPLIT_DT,
        J_SHIFT,
        J_UP,
        J_MID,
        J_WIDE,
        J_WIDE150,
        J_WIDE200,
        J_WIDE20,
        J_WIDE40,
        NJOBS
    };
    static const float res[NRE] = {20, 30, 40, 50, 60, 80, 100, 150, 200};
    static WakeJob jobs[NJOBS];
    static WakeOut outs[NJOBS];
    for (int k = 0; k < NRE; k++) {
        jobs[k] = wjob(8, res[k]);
    }
    jobs[1].svg = "wake-steady.svg";
    jobs[1].title = "Re 30: a steady pair of attached eddies, t = 100 D/U (8 cells per D)";
    jobs[7].svg = "wake-street.svg";
    jobs[7].title = "Re 150: a Karman vortex street, t = 100 D/U (8 cells per D)";
    jobs[J_FIRST] = wjob(8, 100.0f);
    jobs[J_FIRST].first_order = 1;
    jobs[J_DT] = wjob(8, 100.0f);
    jobs[J_DT].dt_scale = 0.5f;
    jobs[J_N6] = wjob(6, 100.0f);
    jobs[J_N12] = wjob(12, 100.0f);
    jobs[J_N16] = wjob(16, 100.0f);
    jobs[J_H16] = wdomain(100.0f, (Channel){WAKE_LX, WAKE_CX, 16});
    jobs[J_H24] = wdomain(100.0f, (Channel){WAKE_LX, WAKE_CX, 24});
    jobs[J_SPLIT] = wjob(8, 100.0f);
    jobs[J_SPLIT].split = 1;
    jobs[J_SPLIT_DT] = jobs[J_SPLIT];
    jobs[J_SPLIT_DT].dt_scale = 0.5f;
    jobs[J_SHIFT] = wjob(8, 100.0f);
    jobs[J_SHIFT].setup.wall_shift = -0.5f;
    jobs[J_UP] = wdomain(100.0f, (Channel){24, 8, WAKE_LY});
    jobs[J_MID] = wdomain(100.0f, (Channel){24, 8, 16});
    jobs[J_WIDE] = wdomain(100.0f, (Channel){32, 12, 24});
    jobs[J_WIDE150] = wdomain(150.0f, (Channel){32, 12, 24});
    jobs[J_WIDE200] = wdomain(200.0f, (Channel){32, 12, 24});
    jobs[J_WIDE20] = wdomain(20.0f, (Channel){32, 12, 24});
    jobs[J_WIDE40] = wdomain(40.0f, (Channel){32, 12, 24});
    /* Longest first so the pool finishes early. */
    static const int order[NJOBS] = {
        J_WIDE200, J_WIDE150, J_WIDE, J_N16,      J_MID,   J_WIDE40, J_WIDE20, J_N12, J_H24,
        J_UP,      J_H16,     J_DT,   J_SPLIT_DT, 0,       1,        2,        3,     4,
        5,         6,         7,      8,          J_FIRST, J_SPLIT,  J_SHIFT,  J_N6};
    static WakeJob queue[NJOBS];
    static WakeOut got[NJOBS];
    for (int k = 0; k < NJOBS; k++) {
        queue[k] = jobs[order[k]];
    }
    wake_run_all(queue, got, NJOBS);
    for (int k = 0; k < NJOBS; k++) {
        outs[order[k]] = got[k];
    }
    const WakeOut *r100 = &outs[6], *r150 = &outs[7], *r200 = &outs[8];
    const WakeOut *split = &outs[J_SPLIT], *wide = &outs[J_WIDE];

    /* S22: MacCormack against the plain semi-Lagrangian step of fluid.c, lift at Re 100. */
    int count = r100->traced < outs[J_FIRST].traced ? r100->traced : outs[J_FIRST].traced;
    for (int k = 0; k < count; k++) {
        xs[k] = r100->t[k];
        ya[k] = r100->cl[k];
        yb[k] = outs[J_FIRST].cl[k];
    }
    Series adv[] = {{"MacCormack (used)", ya, "#2471a3"},
                    {"first-order semi-Lagrangian", yb, "#c0392b"}};
    plot("wake-advection.svg", "Lift at Re 100: the first-order step damps the street", "t [D/U]",
         "C_L", count, adv, 2);
    value("wake-div",
          "largest |div u| in any cell after the last step of the Re 100 run [U/D] (theory 0; "
          "solver tolerance 1e-4)",
          r100->maxdiv, 0.0);
    value("wake-mass", "outflow / inflow - 1 at the end of the Re 100 run (theory 0)", r100->mass,
          0.0);
    value("wake-sweeps",
          "mean pressure sweeps per step, Re 100, 8 cells per D (no theory; warm start)",
          r100->sweeps, 0.0);
    value("wake-first-order-cl",
          "C_L amplitude at Re 100 with first-order advection over the MacCormack amplitude (no "
          "theory: smaller means more numerical damping)",
          outs[J_FIRST].s.cl_amp / r100->s.cl_amp, 1.0);
    value("wake-first-order-st",
          "Strouhal number at Re 100 with first-order advection (0 = no shedding found)",
          outs[J_FIRST].s.strouhal, roshko(100.0f));

    /* S23: forces on the cylinder against time at Re 100, and the solid-aware projection against
     * the M2 split. */
    for (int k = 0; k < r100->traced; k++) {
        xs[k] = r100->t[k];
        ya[k] = r100->cd[k];
        yb[k] = r100->cl[k];
    }
    Series forces[] = {{"C_D drag", ya, "#c0392b"}, {"C_L lift", yb, "#2471a3"}};
    plot("wake-forces.svg", "Forces on the cylinder at Re 100 (8 cells per D)", "t [D/U]",
         "coefficient", r100->traced, forces, 2);
    count = r100->traced < split->traced ? r100->traced : split->traced;
    int from = 0;
    while (from < count && r100->t[from] < 5.0f) {
        from++;
    }
    for (int k = from; k < count; k++) {
        xs[k - from] = r100->t[k];
        ya[k - from] = r100->cd[k];
        yb[k - from] = split->cd[k];
    }
    Series sp[] = {{"projection that knows the solid (used)", ya, "#c0392b"},
                   {"penalty, then a plain projection (M2)", yb, "#888888"}};
    plot("wake-splitting.svg", "Drag at Re 100: a plain projection after the penalty reads higher",
         "t [D/U]", "C_D", count - from, sp, 2);
    value("wake-cd-100",
          "mean C_D over whole lift periods, Re 100, 8 cells per D, default channel 16 x 8 D "
          "(theory: 1.317 in open water, Qu et al. 2013)",
          r100->s.cd_mean, QU_CD[0]);
    value("wake-cd-amp-100",
          "C_D amplitude over C_L amplitude at Re 100 (drag swings at twice the lift frequency, "
          "much smaller)",
          r100->s.cd_amp / r100->s.cl_amp, 0.0);
    value("wake-cd-split",
          "mean C_D at Re 100 with the M2 scheme (penalty, then a plain projection) over the value "
          "with the solid-aware projection (theory 1)",
          split->s.cd_mean / r100->s.cd_mean, 1.0);
    value("wake-cd-split-dt2",
          "the M2 scheme: C_D at half the time step over C_D at the full step (theory 1; a "
          "splitting error shrinks with the step)",
          outs[J_SPLIT_DT].s.cd_mean / split->s.cd_mean, 1.0);
    value("wake-inside",
          "speed at the cylinder centre after the last step, solid-aware projection [U] (theory 0)",
          r100->inside, 0.0);
    value("wake-inside-split",
          "speed at the cylinder centre after the last step, M2 scheme [U] (theory 0: this is the "
          "leak)",
          split->inside, 0.0);
    value("wake-cd-box",
          "mean C_D from the momentum balance of a 3 D box over the mean C_D from the force on the "
          "faces, Re 100 (theory 1)",
          r100->cd_cv / r100->s.cd_mean, 1.0);
    value("wake-cd-box-split", "the same ratio for the M2 scheme (theory 1)",
          split->cd_cv / split->s.cd_mean, 1.0);

    /* S24: the two regimes. */
    for (int k = 0; k < NRE; k++) {
        xs[k] = res[k];
        ya[k] = outs[k].s.cl_amp;
        yb[k] = outs[k].lr;
    }
    Series regimes[] = {{"C_L amplitude", ya, "#2471a3"},
                        {"eddy length L/D at t = 100 (when shedding)", yb, "#7d3c98"}};
    plot("wake-regimes.svg", "Steady below Re 47, shedding above (8 cells per D, t = 100 D/U)",
         "Re = U D / nu", "C_L amplitude, L/D", NRE, regimes, 2);
    value("wake-clamp-30", "C_L amplitude at Re 30 (theory 0: steady)", outs[1].s.cl_amp, 0.0);
    value("wake-clamp-40", "C_L amplitude at Re 40 (theory 0: steady)", outs[2].s.cl_amp, 0.0);
    value("wake-clamp-60", "C_L amplitude at Re 60 (shedding; no single theory value)",
          outs[4].s.cl_amp, 0.0);
    value("wake-lr-20",
          "closed wake L/D at Re 20, default channel (theory: 0.94 in open water, Dennis & Chang "
          "1970)",
          outs[0].lr, LIT_LR20);
    value("wake-lr-40",
          "closed wake L/D at Re 40, default channel (theory: 2.236 in open water, Gautier et al. "
          "2013)",
          outs[2].lr, LIT_LR40);
    value("wake-cd-20",
          "mean C_D at Re 20, default channel (theory: 2.05 in open water, Dennis & Chang 1970)",
          outs[0].s.cd_mean, LIT_CD20);
    value("wake-cd-40",
          "mean C_D at Re 40, default channel (theory: 1.493 in open water, Gautier et al. 2013)",
          outs[2].s.cd_mean, LIT_CD40);
    value("wake-lr-20-wide",
          "closed wake L/D at Re 20, channel 32 x 24 D, centre 12 D from the inflow (theory 0.94)",
          outs[J_WIDE20].lr, LIT_LR20);
    value("wake-lr-40-wide",
          "closed wake L/D at Re 40, channel 32 x 24 D at t = 100 D/U (theory 2.236)",
          outs[J_WIDE40].lr, LIT_LR40);
    value("wake-cd-20-wide", "mean C_D at Re 20, channel 32 x 24 D (theory 2.05)",
          outs[J_WIDE20].s.cd_mean, LIT_CD20);
    value("wake-cd-40-wide", "mean C_D at Re 40, channel 32 x 24 D (theory 1.493)",
          outs[J_WIDE40].s.cd_mean, LIT_CD40);

    /* S25: Strouhal number against Re over the shedding runs (Re >= 60); drag at Re 100, 150, 200.
     */
    int m = 0;
    static float fit2[NRE], lo[NRE], hi[NRE];
    for (int k = 4; k < NRE; k++, m++) {
        xs[m] = res[k];
        ya[m] = outs[k].s.strouhal;
        yb[m] = roshko(res[k]);
        fit2[m] = williamson(res[k]);
        lo[m] = 0.16f;
        hi[m] = 0.22f;
    }
    Series st[] = {{"measured St, default channel", ya, "#2471a3"},
                   {"Roshko 1954 fit", yb, "#888888"},
                   {"Williamson 1989 fit", fit2, "#7d3c98"},
                   {"band 0.16", lo, "#27ae60"},
                   {"band 0.22", hi, "#27ae60"}};
    plot("wake-strouhal.svg", "Strouhal number of the shed street against Re (8 cells per D)", "Re",
         "St = f D / U", m, st, 5);
    const WakeOut *chan[3] = {r100, r150, r200},
                  *open[3] = {wide, &outs[J_WIDE150], &outs[J_WIDE200]};
    static const char *const tag[3] = {"100", "150", "200"};
    for (int k = 0; k < 3; k++) {
        xs[k] = res[6 + k];
        ya[k] = chan[k]->s.cd_mean;
        yb[k] = open[k]->s.cd_mean;
        yc[k] = QU_CD[k];
    }
    Series cd[] = {{"measured, default channel 16 x 8 D", ya, "#c0392b"},
                   {"measured, channel 32 x 24 D", yb, "#e67e22"},
                   {"open water, Qu et al. 2013", yc, "#888888"}};
    plot("wake-drag.svg", "Mean drag coefficient against Re (8 cells per D)", "Re", "C_D", 3, cd,
         3);
    value("wake-st-100",
          "Strouhal number at Re 100, 8 cells per D, default channel (theory: Roshko 1954 fit "
          "0.212(1 - 21.2/Re))",
          r100->s.strouhal, roshko(100.0f));
    value("wake-st-150", "Strouhal number at Re 150 (theory: the fit extrapolated to 150)",
          r150->s.strouhal, roshko(150.0f));
    value("wake-st-200", "Strouhal number at Re 200 (theory: the fit taken past its range of 150)",
          r200->s.strouhal, roshko(200.0f));
    value("wake-cd-150",
          "mean C_D at Re 150, default channel (theory: 1.305 in open water, Qu et al. 2013)",
          r150->s.cd_mean, QU_CD[1]);
    value("wake-cd-200",
          "mean C_D at Re 200, default channel (theory: 1.316 in open water, Qu et al. 2013)",
          r200->s.cd_mean, QU_CD[2]);
    for (int k = 0; k < 3; k++) {
        char id[64], what[200];
        (void)snprintf(id, sizeof id, "wake-cd-%s-wide", tag[k]);
        (void)snprintf(
            what, sizeof what,
            "mean C_D at Re %s, channel 32 x 24 D, centre 12 D from the inflow (theory: open "
            "water, Qu et al. 2013)",
            tag[k]);
        value(id, what, open[k]->s.cd_mean, QU_CD[k]);
        (void)snprintf(id, sizeof id, "wake-st-%s-wide", tag[k]);
        (void)snprintf(
            what, sizeof what,
            "Strouhal number at Re %s, channel 32 x 24 D (theory: open water, Qu et al. 2013)",
            tag[k]);
        value(id, what, open[k]->s.strouhal, QU_ST[k]);
        (void)snprintf(id, sizeof id, "wake-clamp-%s-wide", tag[k]);
        (void)snprintf(
            what, sizeof what,
            "C_L amplitude at Re %s, channel 32 x 24 D (no theory column: see page 5 for the "
            "literature range)",
            tag[k]);
        value(id, what, open[k]->s.cl_amp, 0.0);
    }
    value("wake-clamp-100", "C_L amplitude at Re 100, default channel, 8 cells per D",
          r100->s.cl_amp, 0.0);

    /* S26: grid, time step, wall position, domain at Re 100. */
    const int grid[] = {J_N6, 6, J_N12, J_N16};
    const float cells[] = {6, 8, 12, 16};
    for (int k = 0; k < 4; k++) {
        xs[k] = cells[k];
        ya[k] = outs[grid[k]].s.strouhal * 10.0f;
        yb[k] = outs[grid[k]].s.cd_mean;
    }
    Series conv[] = {{"10 x St", ya, "#2471a3"}, {"mean C_D", yb, "#c0392b"}};
    plot("wake-convergence.svg", "Re 100 on finer grids (default channel, step 0.4 cell per U)",
         "cells per diameter", "10 x St, C_D", 4, conv, 2);
    value("wake-st-n6", "St at Re 100, 6 cells per D (the grid of make test)",
          outs[J_N6].s.strouhal, roshko(100.0f));
    value("wake-st-n12", "St at Re 100, 12 cells per D", outs[J_N12].s.strouhal, roshko(100.0f));
    value("wake-st-n16", "St at Re 100, 16 cells per D", outs[J_N16].s.strouhal, roshko(100.0f));
    value("wake-cd-n6", "C_D at Re 100, 6 cells per D, default channel (theory: open water)",
          outs[J_N6].s.cd_mean, QU_CD[0]);
    value("wake-cd-n12", "C_D at Re 100, 12 cells per D", outs[J_N12].s.cd_mean, QU_CD[0]);
    value("wake-cd-n16", "C_D at Re 100, 16 cells per D", outs[J_N16].s.cd_mean, QU_CD[0]);
    value("wake-clamp-n16", "C_L amplitude at Re 100, 16 cells per D, default channel",
          outs[J_N16].s.cl_amp, 0.0);
    value("wake-st-dt2",
          "St at Re 100, 8 cells per D, half the time step, over St at the full step (theory 1)",
          outs[J_DT].s.strouhal / r100->s.strouhal, 1.0);
    value("wake-cd-dt2", "C_D at Re 100, half the time step, over C_D at the full step (theory 1)",
          outs[J_DT].s.cd_mean / r100->s.cd_mean, 1.0);
    value("wake-cd-shift",
          "C_D at Re 100 with the wall moved half a cell inwards over C_D with the wall at the "
          "radius (no theory: sensitivity)",
          outs[J_SHIFT].s.cd_mean / r100->s.cd_mean, 1.0);
    value(
        "wake-st-shift",
        "St at Re 100 with the wall moved half a cell inwards over St with the wall at the radius",
        outs[J_SHIFT].s.strouhal / r100->s.strouhal, 1.0);
    const float blockage[] = {1.0f / 24.0f, 1.0f / 16.0f, 1.0f / 8.0f};
    const WakeOut *high[] = {&outs[J_H24], &outs[J_H16], r100};
    for (int k = 0; k < 3; k++) {
        xs[k] = blockage[k];
        ya[k] = high[k]->s.strouhal * 10.0f;
        yb[k] = high[k]->s.cd_mean;
    }
    Series blk[] = {{"10 x St", ya, "#2471a3"}, {"mean C_D", yb, "#c0392b"}};
    plot("wake-blockage.svg",
         "Re 100 in higher channels, centre 4 D from the inflow (8 cells per D)", "blockage D / H",
         "10 x St, C_D", 3, blk, 2);
    value("wake-st-h16",
          "St at Re 100 in a channel 16 D high (blockage 1/16), centre 4 D from the inflow",
          outs[J_H16].s.strouhal, roshko(100.0f));
    value("wake-st-h24",
          "St at Re 100 in a channel 24 D high (blockage 1/24), centre 4 D from the inflow",
          outs[J_H24].s.strouhal, roshko(100.0f));
    value("wake-cd-h16", "C_D at Re 100, blockage 1/16, centre 4 D from the inflow",
          outs[J_H16].s.cd_mean, QU_CD[0]);
    value("wake-cd-h24", "C_D at Re 100, blockage 1/24, centre 4 D from the inflow",
          outs[J_H24].s.cd_mean, QU_CD[0]);
    /* The domain: 16 x 8 (centre at 4 D), 24 x 8 (8 D), 24 x 16 (8 D), 32 x 24 (12 D). */
    const WakeOut *dom[] = {r100, &outs[J_UP], &outs[J_MID], wide};
    static float qcd[4], qst[4];
    for (int k = 0; k < 4; k++) {
        xs[k] = (float)(k + 1);
        ya[k] = dom[k]->s.strouhal * 10.0f;
        yb[k] = dom[k]->s.cd_mean;
        qcd[k] = QU_CD[0];
        qst[k] = QU_ST[0] * 10.0f;
    }
    Series ds[] = {{"mean C_D", yb, "#c0392b"},
                   {"C_D open water, Qu et al. 2013", qcd, "#888888"},
                   {"10 x St", ya, "#2471a3"},
                   {"10 x St open water, Qu et al. 2013", qst, "#27ae60"}};
    plot("wake-domain.svg",
         "Re 100 in larger domains: 1 = 16x8 D (inflow 4 D), 2 = 24x8 (8 D), 3 = 24x16 (8 D), 4 = "
         "32x24 (12 D)",
         "domain", "10 x St, C_D", 4, ds, 4);
    value("wake-cd-up8", "C_D at Re 100, channel 24 x 8 D, centre 8 D from the inflow",
          outs[J_UP].s.cd_mean, QU_CD[0]);
    value("wake-st-up8", "St at Re 100, channel 24 x 8 D, centre 8 D from the inflow",
          outs[J_UP].s.strouhal, QU_ST[0]);
    value("wake-cd-mid", "C_D at Re 100, channel 24 x 16 D, centre 8 D from the inflow",
          outs[J_MID].s.cd_mean, QU_CD[0]);
    value("wake-st-mid", "St at Re 100, channel 24 x 16 D, centre 8 D from the inflow",
          outs[J_MID].s.strouhal, QU_ST[0]);
    value("wake-cd-domain",
          "C_D at Re 100 in the default channel over C_D in the 32 x 24 D channel (theory 1: what "
          "the small domain adds)",
          r100->s.cd_mean / wide->s.cd_mean, 1.0);
    value("wake-st-domain",
          "St at Re 100 in the default channel over St in the 32 x 24 D channel (theory 1)",
          r100->s.strouhal / wide->s.strouhal, 1.0);
}

/* S27: Hagen-Poiseuille flow, pipe_solve on 32 rings against u = G (R^2 - r^2) / (4 mu), and the
 * flow rate against pi G R^4 / (8 mu) as the pipe is squeezed. */
static void fig_pipe(void)
{
    enum { RINGS = 32 };
    double u[RINGS];
    PipeSpec s = {RINGS, 1.0, 1.0, 1.0};
    must(pipe_solve(s, u) != 0);
    double worst = 0.0;
    int count = 0;
    for (int i = 0; i < RINGS; i++, count++) {
        double r = ((double)i + 0.5) / RINGS;
        double theory = (1.0 - r * r) / 4.0;
        xs[count] = (float)r;
        ya[count] = (float)(u[i] / 0.25);
        yb[count] = (float)(theory / 0.25);
        worst = fmax(worst, fabs(u[i] - theory) / 0.25);
    }
    value("pipe-centre",
          "pipe_solve, speed of the innermost of 32 rings / u_max (theory 1 - (1/64)^2)",
          u[0] / 0.25, 1.0 - 1.0 / 4096.0);
    value("pipe-profile", "largest abs(u - theory) / u_max over the 32 rings (limit 0.02)", worst,
          0.0);
    double q0 = pipe_flow_rate(s, u);
    value("pipe-flow", "pipe_flow_rate at R = R0 (theory pi / 8)", q0, PI / 8.0);
    Series sp[] = {{"pipe_solve, 32 rings", ya, "#1f77b4"},
                   {"G (R^2 - r^2) / 4 mu", yb, "#d62728"}};
    plot("pipe-profile.svg", "Hagen-Poiseuille: speed across the pipe", "r / R", "u / u_max", count,
         sp, 2);
    count = 0;
    double q_half = 0.0;
    for (int k = 4; k <= 20; k++, count++) {
        PipeSpec sq = {RINGS, k / 20.0, 1.0, 1.0};
        must(pipe_solve(sq, u) != 0);
        double q = pipe_flow_rate(sq, u) / q0;
        xs[count] = (float)(k / 20.0);
        ya[count] = (float)q;
        yb[count] = (float)pow(k / 20.0, 4.0);
        if (k == 10) {
            q_half = q;
        }
    }
    value("pipe-half", "Q(R0 / 2) / Q(R0) (theory 1/16)", q_half, 1.0 / 16.0);
    Series sq[] = {{"pipe_flow_rate / Q0", ya, "#1f77b4"}, {"(R / R0)^4", yb, "#d62728"}};
    plot("pipe-flow.svg", "Squeezing the pipe: flow rate against radius", "R / R0", "Q / Q0", count,
         sq, 2);
}

/* S28: Bernoulli in a Venturi tube, the momentum-equation pressure along the tube against
 * p = Q^2 (1 - 1/A^2) / 2, and the throat drop against the throat ratio. */
static void fig_venturi(void)
{
    enum { CELLS = 400 };
    double p[CELLS + 1];
    VenturiSpec s = {CELLS, 0.5, 0.5};
    must(venturi_pressure(s, 1.0, 0.0, p) != 0);
    int count = 0;
    for (int i = 0; i <= CELLS; i += 4, count++) {
        double x = (double)i / CELLS, a = venturi_area(s, x);
        xs[count] = (float)x;
        ya[count] = (float)p[i];
        yb[count] = (float)(0.5 * (1.0 - 1.0 / (a * a)));
        yc[count] = (float)a;
    }
    value("venturi-drop-0.5", "throat drop, throat 0.5, Q = 1, 400 cells (theory 1.5)",
          p[0] - p[CELLS / 2], 1.5);
    value("venturi-recovery", "outlet pressure / throat drop, throat 0.5 (theory 0)",
          p[CELLS] / (p[0] - p[CELLS / 2]), 0.0);
    Series sp[] = {{"venturi_pressure", ya, "#1f77b4"},
                   {"Bernoulli: (1 - 1/A^2) / 2", yb, "#d62728"},
                   {"area A", yc, "#7f7f7f"}};
    plot("venturi-pressure.svg", "Pressure along a Venturi tube, throat 0.5, Q = 1",
         "position x / L", "pressure / (rho Q^2 / A1^2)", count, sp, 3);
    count = 0;
    for (int k = 2; k <= 10; k++, count++) {
        VenturiSpec sk = {CELLS, k / 10.0, 0.5};
        must(venturi_pressure(sk, 1.0, 0.0, p) != 0);
        xs[count] = (float)(k / 10.0);
        ya[count] = (float)(p[0] - p[CELLS / 2]);
        yb[count] = (float)(0.5 * (100.0 / (k * k) - 1.0));
        if (k == 3) {
            value("venturi-drop-0.3", "throat drop, throat 0.3, Q = 1 (theory (1/0.09 - 1) / 2)",
                  p[0] - p[CELLS / 2], 0.5 * (1.0 / 0.09 - 1.0));
        }
    }
    must(venturi_pressure(s, 0.0, 1.0, p) != 0);
    value("venturi-push",
          "outlet pressure while dQ/dt = 1 from rest, throat 0.5 (theory -(1/2 + 1/sqrt 2))",
          p[CELLS], -(0.5 + 1.0 / sqrt(2.0)));
    Series sd[] = {{"venturi_pressure", ya, "#1f77b4"}, {"(1/a^2 - 1) / 2", yb, "#d62728"}};
    plot("venturi-drop.svg", "Throat pressure drop against throat area, Q = 1",
         "throat area a / A1", "drop / (rho Q^2 / A1^2)", count, sd, 2);
}

/* Stimson & Jeffery (1926): drag on each of two equal spheres moving together along their line of
 * centres, as a share of Stokes' law; the centres are 2 a cosh(alpha) apart. */
static double stimson_jeffery(double alpha)
{
    double sum = 0.0;
    for (int n = 1; n < 200; n++) {
        double weight = n * (n + 1.0) / ((2.0 * n - 1.0) * (2.0 * n + 3.0));
        double top = 4.0 * pow(sinh((n + 0.5) * alpha), 2) - pow((2.0 * n + 1.0) * sinh(alpha), 2);
        double bottom = 2.0 * sinh((2.0 * n + 1.0) * alpha) + (2.0 * n + 1.0) * sinh(2.0 * alpha);
        double term = weight * (1.0 - top / bottom);
        sum += term;
        if (fabs(term) < 1e-16) { /* before sinh overflows */
            break;
        }
    }
    return 4.0 / 3.0 * sinh(alpha) * sum;
}

/* Drag on a unit sphere moving along z at unit speed and viscosity, as a share of 6 pi. */
static double stokes_share(StokesFlow *flow, int points, double depth)
{
    StokesSpec s = {1, points, depth, 1.0, {{{0}, 1.0, {0, 0, 1.0}}, {{0}, 0, {0}}}};
    double drag[3];
    must(stokes_solve(&s, flow) != 0);
    stokes_drag(flow, 0, drag);
    return -drag[2] / (6.0 * PI);
}

/* S29: Stokes' law. The drag against the number of point forces, the velocity ahead of and
 * beside the sphere against Stokes' solution, and two spheres against Stimson and Jeffery. */
static void fig_stokes(void)
{
    const int sizes[] = {8, 12, 16, 24, 32, 48, 64, 80, 96};
    StokesFlow *flow = malloc(sizeof *flow);
    must(!flow);
    int count = 0;
    for (int i = 0; i < 9; i++, count++) {
        xs[count] = (float)sizes[i];
        ya[count] = (float)log10(fabs(stokes_share(flow, sizes[i], 0.3) - 1.0));
        yb[count] = (float)log10(fabs(stokes_share(flow, sizes[i], 0.5) - 1.0));
    }
    Series sc[] = {{"shell at 0.3 a", ya, "#1f77b4"}, {"shell at 0.5 a", yb, "#ff7f0e"}};
    plot("stokes-convergence.svg", "Drag on a sphere: error against the number of point forces",
         "point forces N", "log10 |F / (6 pi mu a U) - 1|", count, sc, 2);
    value("stokes-drag", "drag / (6 pi mu a U), 96 point forces on the shell at 0.3 a (theory 1)",
          stokes_share(flow, 96, 0.3), 1.0);
    value("stokes-drag-48", "drag / (6 pi mu a U), 48 point forces (theory 1)",
          stokes_share(flow, 48, 0.3), 1.0);
    (void)stokes_share(flow, 96, 0.3);
    double worst = 0.0;
    const double shells[] = {1.0, 1.05, 1.5, 3.0};
    for (int k = 0; k < 4; k++) {
        for (int i = 0; i < 25; i++) {
            double z = 1.0 - (2.0 * i + 1.0) / 25.0, phi = 1.0 + 2.1 * i, rho = sqrt(1.0 - z * z);
            double x[3] = {shells[k] * rho * cos(phi), shells[k] * rho * sin(phi), shells[k] * z};
            double u[3], r = shells[k], miss = 0.0;
            stokes_velocity(flow, x, u);
            for (int c = 0; c < 3; c++) {
                double w = c == 2 ? 1.0 : 0.0;
                double exact = 0.75 * (w / r + x[2] * x[c] / (r * r * r)) +
                               0.25 * (w / (r * r * r) - 3.0 * x[2] * x[c] / (r * r * r * r * r));
                miss += (u[c] - exact) * (u[c] - exact);
            }
            worst = fmax(worst, sqrt(miss));
        }
    }
    value("stokes-field",
          "largest abs(u - Stokes' solution) / U at 100 points on r / a = 1, 1.05, 1.5, 3 (limit "
          "0.002)",
          worst, 0.0);
    count = 0;
    for (int i = 0; i <= 50; i++, count++) {
        double r = 1.0 + 0.1 * i, ahead[3] = {0.0, 0.0, r}, beside[3] = {r, 0.0, 0.0}, u[3];
        xs[count] = (float)r;
        stokes_velocity(flow, ahead, u);
        ya[count] = (float)u[2];
        yb[count] = (float)(1.5 / r - 0.5 / (r * r * r));
        stokes_velocity(flow, beside, u);
        yc[count] = (float)u[2];
    }
    Series sf[] = {
        {"ahead", ya, "#1f77b4"}, {"3a/2r - a^3/2r^3", yb, "#d62728"}, {"beside", yc, "#2ca02c"}};
    plot("stokes-field.svg", "Fluid speed along the motion, ahead of and beside a moving sphere",
         "distance from the centre r / a", "u / U", count, sf, 3);
    value("stokes-beside", "u / U beside the sphere at r = 2 a (theory 3/8 + 1/32)", yc[10],
          0.375 + 0.03125);
    count = 0;
    for (int i = 0; i <= 18; i++, count++) {
        double alpha = 0.3 + 0.15 * i, drag[3];
        StokesSpec s = {2, 64, 0.3, 1.0, {{{0}, 1.0, {0, 0, 1.0}}, {{0}, 1.0, {0, 0, 1.0}}}};
        s.sphere[1].centre[2] = 2.0 * cosh(alpha);
        must(stokes_solve(&s, flow) != 0);
        stokes_drag(flow, 0, drag);
        xs[count] = (float)cosh(alpha);
        ya[count] = (float)(-drag[2] / (6.0 * PI));
        yb[count] = (float)stimson_jeffery(alpha);
        if (i == 0) {
            value("stokes-pair-near",
                  "drag share of each of two equal spheres, centres 2 a cosh 0.3 apart (theory: "
                  "Stimson-Jeffery series)",
                  -drag[2] / (6.0 * PI), stimson_jeffery(alpha));
        }
    }
    StokesSpec pair = {2, 64, 0.3, 1.0, {{{0}, 1.0, {0, 0, 1.0}}, {{0}, 1.0, {0, 0, 1.0}}}};
    double drag[3];
    pair.sphere[1].centre[2] = 2.0 * cosh(1.0);
    must(stokes_solve(&pair, flow) != 0);
    stokes_drag(flow, 0, drag);
    value("stokes-pair", "drag share of each of two equal spheres, alpha = 1 (theory: series)",
          -drag[2] / (6.0 * PI), stimson_jeffery(1.0));
    Series sp[] = {{"stokes_solve", ya, "#1f77b4"}, {"Stimson-Jeffery", yb, "#d62728"}};
    plot("stokes-pair.svg", "Two equal spheres moving together along their line of centres",
         "centre distance / diameter", "drag on each / (6 pi mu a U)", count, sp, 2);
    pair.spheres = 1;
    must(stokes_solve(&pair, flow) != 0);
    stokes_drag(flow, 0, drag);
    double mass = 2.5, zeta = -drag[2];
    value("stokes-coast",
          "distance coasted in 40 tau / (m v / (6 pi mu a)), drag from the solver (theory 1)",
          stokes_coast((StokesCoast){zeta, mass, 0.8, mass / zeta / 50.0, 2000}) /
              (mass * 0.8 / (6.0 * PI)),
          1.0);
    free(flow);
}

/* S30: the scallop theorem. The big sphere of a two-sphere swimmer through one stroke, opening
 * four times faster than closing and the reverse, on a common clock of 30 steps. */
static void fig_scallop(void)
{
    const StokesSwimmer swimmer = {{1.0, 0.5}, 1.0, 48, 0.3};
    const double span[2] = {2.5, 4.5};
    const int paces[2][2] = {{6, 24}, {24, 6}};
    float *track[2] = {ya, yb};
    double opened[2] = {0.0, 0.0}, closed[2] = {0.0, 0.0};
    for (int p = 0; p < 2; p++) {
        double z = 0.0;
        int count = 0;
        xs[0] = 0.0f;
        track[p][count++] = 0.0f;
        for (int half = 0; half < 2; half++) {
            int steps = paces[p][half];
            double h = (span[1] - span[0]) / steps * (half ? -1.0 : 1.0);
            for (int i = 0; i < steps; i++, count++) {
                double rate;
                must(stokes_swimmer_rate(&swimmer, (half ? span[1] : span[0]) + (i + 0.5) * h,
                                         &rate) != 0);
                z += rate * h;
                xs[count] = (float)count / 30.0f;
                track[p][count] = (float)z;
            }
        }
        must(stokes_stroke(&swimmer, span, paces[p], &opened[p], &closed[p]) != 0);
    }
    const int fine[2] = {200, 200};
    double reference, back;
    must(stokes_stroke(&swimmer, span, fine, &reference, &back) != 0);
    value("scallop-open",
          "travel of the big sphere while the rod opens from 2.5 to 4.5 in 6 steps "
          "(theory: the same in 200 steps)",
          opened[0], reference);
    value("scallop-net", "net travel after closing in 24 steps / travel while opening (theory 0)",
          closed[0] / opened[0], 0.0);
    value("scallop-net-reverse", "the same, opening in 24 steps and closing in 6 (theory 0)",
          closed[1] / opened[1], 0.0);
    Series ss[] = {{"fast open", ya, "#1f77b4"}, {"slow open", yb, "#ff7f0e"}};
    plot("scallop-stroke.svg", "A reciprocal stroke: the swimmer comes back whatever the pace",
         "time / stroke period", "position of the big sphere / its radius", 31, ss, 2);
}

/* Growth rate of one pair of rolls in the time-stepping convection model, from the logarithm of
 * the mode's amplitude between `from` and `from + span`. */
typedef struct {
    double from;
    double span;
} BenardWindow;

static double benard_growth(const BenardSpec *spec, BenardWindow window)
{
    BenardCell *cell = malloc(sizeof *cell);
    must(!cell || benard_init(cell, spec) != 0);
    benard_seed(cell, 1e-6);
    double dt = benard_dt(cell), start = 0.0;
    int first = (int)ceil(window.from / dt), last = first + (int)ceil(window.span / dt);
    for (int n = 0; n < last; n++) {
        if (n == first) {
            start = benard_mode(cell);
        }
        must(benard_step(cell, dt) != 0);
    }
    double rate = log(benard_mode(cell) / start) / ((last - first) * dt);
    free(cell);
    return rate;
}

/* The larger root of (s + Pr K^2)(s + K^2) K^2 = Ra Pr k^2 for free walls. */
static double benard_free_rate(const BenardSpec *spec)
{
    double k = 2.0 * PI / spec->length, big = PI * PI + k * k, pr = spec->prandtl;
    double sum = (1.0 + pr) * big, product = pr * big * big - spec->rayleigh * pr * k * k / big;
    return 0.5 * (-sum + sqrt(sum * sum - 4.0 * product));
}

/* Worst relative error of the growth rate over the six cases of the test, on an nx by nx / 2
 * grid. */
static double benard_growth_error(int nx)
{
    const double rayleighs[] = {400.0, 900.0, 1500.0}, prandtls[] = {0.7, 3.0};
    double worst = 0.0;
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 2; j++) {
            BenardSpec spec = {BENARD_FREE, nx, nx / 2, 2.0 * sqrt(2.0), rayleighs[i], prandtls[j]};
            double want = benard_free_rate(&spec);
            worst = fmax(worst, fabs(benard_growth(&spec, (BenardWindow){0.3, 0.2}) / want - 1.0));
        }
    }
    return worst;
}

/* The Rayleigh number at which the line through the growth rates at 0.9 and 1.1 of the critical
 * value crosses zero, between rigid walls on an nx by nx / 2 grid. */
static double benard_march_onset(int nx)
{
    BenardSpec below = {BENARD_RIGID, nx, nx / 2, 2.0 * PI / 3.117, 0.9 * 1707.762, 1.0};
    BenardSpec above = below;
    above.rayleigh = 1.1 * 1707.762;
    const BenardWindow window = {0.5, 0.5};
    double slow = benard_growth(&below, window), fast = benard_growth(&above, window);
    return below.rayleigh - slow * (above.rayleigh - below.rayleigh) / (fast - slow);
}

static double benard_nusselt_after(const BenardSpec *spec, double until)
{
    BenardCell *cell = malloc(sizeof *cell);
    must(!cell || benard_init(cell, spec) != 0);
    benard_seed(cell, 0.05);
    while (cell->time < until) {
        must(benard_step(cell, benard_dt(cell)) != 0);
    }
    double nu = benard_nusselt(cell);
    free(cell);
    return nu;
}

static void fig_benard(void)
{
    const BenardGrid rigid = {BENARD_RIGID, 128}, loose = {BENARD_FREE, 128};
    const BenardGrid coarse = {BENARD_RIGID, 32};
    const double free_ra = 27.0 * pow(PI, 4.0) / 4.0, free_k = PI / sqrt(2.0);
    int count = 0;
    for (int i = 0; i <= 90; i++, count++) {
        double k = 1.5 + 0.05 * i;
        xs[count] = (float)k;
        ya[count] = (float)(benard_marginal(&rigid, k) / 1000.0);
        yb[count] = (float)(benard_marginal(&loose, k) / 1000.0);
        yc[count] = (float)(pow(PI * PI + k * k, 3.0) / (k * k) / 1000.0);
    }
    Series sm[] = {{"rigid walls", ya, "#1f77b4"},
                   {"free walls", yb, "#ff7f0e"},
                   {"(pi^2+k^2)^3/k^2", yc, "#d62728"}};
    plot("benard-marginal.svg", "Rayleigh number at which a disturbance neither grows nor decays",
         "wavenumber k d", "marginal Rayleigh number / 1000", count, sm, 3);
    BenardOnset onset;
    must(benard_onset(&rigid, &onset) != 0);
    value("benard-rigid-ra",
          "critical Rayleigh number, rigid walls, 128 and 64 intervals extrapolated (theory "
          "1707.762)",
          onset.rayleigh, 1707.762);
    value("benard-rigid-k", "its wavenumber (theory 3.117)", onset.wavenumber, 3.117);
    must(benard_onset(&coarse, &onset) != 0);
    value("benard-rigid-ra-32", "the same from 32 and 16 intervals (theory 1707.762)",
          onset.rayleigh, 1707.762);
    must(benard_onset(&loose, &onset) != 0);
    value("benard-free-ra", "critical Rayleigh number, free walls (theory 27 pi^4 / 4)",
          onset.rayleigh, free_ra);
    value("benard-free-k", "its wavenumber (theory pi / sqrt 2)", onset.wavenumber, free_k);
    double worst = 0.0;
    for (int i = 1; i <= 5; i++) {
        double k = (double)i, exact = pow(PI * PI + k * k, 3.0) / (k * k);
        worst = fmax(worst, fabs(benard_marginal(&loose, k) / exact - 1.0));
    }
    value("benard-marginal-free",
          "largest relative error of the free-wall marginal curve at k = 1 .. 5 on 128 intervals "
          "(limit 1e-3)",
          worst, 0.0);

    count = 0;
    for (int i = 0; i <= 20; i++, count++) {
        double ra = 200.0 + 100.0 * i;
        BenardSpec slip = {BENARD_FREE, 48, 24, 2.0 * sqrt(2.0), ra, 1.0};
        BenardSpec stick = {BENARD_RIGID, 48, 24, 2.0 * PI / 3.117, ra, 1.0};
        xs[count] = (float)(ra / 1000.0);
        ya[count] = (float)benard_growth(&slip, (BenardWindow){0.3, 0.2});
        yb[count] = (float)benard_free_rate(&slip);
        yc[count] = (float)benard_growth(&stick, (BenardWindow){0.5, 0.5});
    }
    Series sg[] = {{"free walls, model", ya, "#1f77b4"},
                   {"free walls, theory", yb, "#d62728"},
                   {"rigid walls, model", yc, "#2ca02c"}};
    plot("benard-growth.svg", "Growth rate of one pair of rolls (Pr = 1, 48 x 24 grid)",
         "Rayleigh number / 1000", "growth rate (kappa / d^2)", count, sg, 3);
    value("benard-growth",
          "largest relative error of the growth rate, free walls, Ra = 400, 900, 1500 and Pr = "
          "0.7, 3, on 32 x 16 (limit 0.02)",
          benard_growth_error(32), 0.0);
    value("benard-growth-48", "the same on 48 x 24", benard_growth_error(48), 0.0);
    value("benard-march-onset",
          "Rayleigh number where the growth rate of the time-stepping model crosses zero, rigid "
          "walls, 32 x 16 (theory 1707.762, limit 5 %)",
          benard_march_onset(32), 1707.762);
    value("benard-march-onset-48", "the same on 48 x 24", benard_march_onset(48), 1707.762);

    count = 0;
    for (int i = 0; i <= 14; i++, count++) {
        double ratio = 0.5 + 0.25 * i;
        BenardSpec stick = {BENARD_RIGID, 32, 16, 2.0 * PI / 3.117, ratio * 1707.762, 1.0};
        BenardSpec slip = {BENARD_FREE, 32, 16, 2.0 * sqrt(2.0), ratio * free_ra, 1.0};
        xs[count] = (float)ratio;
        ya[count] = (float)benard_nusselt_after(&stick, 8.0);
        yb[count] = (float)benard_nusselt_after(&slip, 8.0);
    }
    Series sn[] = {{"rigid walls", ya, "#1f77b4"}, {"free walls", yb, "#ff7f0e"}};
    plot("benard-nusselt.svg", "Heat carried across the layer (Pr = 1, 32 x 16 grid, t = 8)",
         "Rayleigh number / critical Rayleigh number", "Nusselt number", count, sn, 2);
    BenardSpec calm = {BENARD_RIGID, 32, 16, 2.0 * PI / 3.117, 0.5 * 1707.762, 1.0};
    BenardSpec rolling = calm;
    rolling.rayleigh = 3.0 * 1707.762;
    value("benard-nu-below",
          "Nusselt number at half the critical Rayleigh number, t = 1.5 (theory 1)",
          benard_nusselt_after(&calm, 1.5), 1.0);
    value("benard-nu-3",
          "Nusselt number at three times critical, rigid walls, t = 2 (theory: the same at t = "
          "1.5)",
          benard_nusselt_after(&rolling, 2.0), benard_nusselt_after(&rolling, 1.5));
}

/* Growth rate of one wave in the time-stepping shear layer on an nx by ny grid: half the rate of
 * its energy between t = 12 and t = 24, from a displacement of 1e-5, without viscosity. */
typedef struct {
    int nx;
    int ny;
} ShearGrid;

static double shear_growth(ShearGrid grid, double k)
{
    ShearFlow *flow = malloc(sizeof *flow);
    const ShearSpec spec = {grid.nx, grid.ny, 2.0 * PI / k, 16.0, 0.0};
    must(!flow || shear_init(flow, &spec) != 0);
    shear_seed(flow, 1e-5);
    double start = 0.0, since = 0.0;
    while (flow->time < 24.0) {
        if (start == 0.0 && flow->time >= 12.0) {
            start = shear_wave_energy(flow);
            since = flow->time;
        }
        must(shear_step(flow, shear_dt(flow)) != 0);
    }
    double rate = 0.5 * log(shear_wave_energy(flow) / start) / (flow->time - since);
    free(flow);
    return rate;
}

static void fig_shear(void)
{
    const int steps = 2000;
    const ShearGrid coarse = {24, 96}, fine = {32, 128};
    int count = 0;
    for (int i = 1; i <= 20; i++, count++) {
        double k = 0.05 * i;
        xs[count] = (float)k;
        ya[count] = (float)shear_rayleigh(k, steps);
        yb[count] = (float)fmax(shear_growth(coarse, k), 0.0);
    }
    Series sg[] = {{"Rayleigh's eq.", ya, "#1f77b4"}, {"model", yb, "#2ca02c"}};
    plot("shear-growth.svg", "Growth rate of a wave on the tanh shear layer (24 x 96 grid)",
         "wavenumber k delta", "growth rate (U / delta)", count, sg, 2);
    count = 0;
    for (int i = 1; i <= 30; i++, count++) {
        double k = 0.01 * i;
        xs[count] = (float)k;
        ya[count] = (float)shear_rayleigh(k, steps);
        yb[count] = (float)k;
    }
    Series ss[] = {{"tanh layer", ya, "#1f77b4"}, {"vortex sheet k U", yb, "#d62728"}};
    plot("shear-sheet.svg", "Long waves: the tanh layer against the vortex sheet",
         "wavenumber k delta", "growth rate (U / delta)", count, ss, 2);
    ShearPeak peak;
    must(shear_fastest(steps, &peak) != 0);
    value("shear-peak-rate",
          "growth rate of the fastest wave from Rayleigh's equation (theory: Michalke, 2 x 0.0949 "
          "rounded as 0.1897)",
          peak.rate, 0.1897);
    value("shear-peak-k", "its wavenumber (theory: Michalke, 0.4446)", peak.wavenumber, 0.4446);
    value("shear-rate-at-0.4446", "growth rate at k = 0.4446 (theory: the maximum found above)",
          shear_rayleigh(0.4446, steps), peak.rate);
    value("shear-long", "growth rate / (k U) at k = 0.002 (theory: vortex sheet, 1)",
          shear_rayleigh(0.002, steps) / 0.002, 1.0);
    value("shear-near-neutral", "growth rate at k = 0.99 (theory: 0 at k = 1)",
          shear_rayleigh(0.99, steps), 0.0);
    value("shear-march-0.3",
          "early growth rate in the time-stepping model, k = 0.3, 24 x 96 (theory: Rayleigh's "
          "equation, limit 5 %)",
          shear_growth(coarse, 0.3), shear_rayleigh(0.3, steps));
    value("shear-march-peak", "the same at k = 0.4446", shear_growth(coarse, 0.4446),
          shear_rayleigh(0.4446, steps));
    value("shear-march-0.6", "the same at k = 0.6", shear_growth(coarse, 0.6),
          shear_rayleigh(0.6, steps));
    value("shear-march-peak-128", "the same at k = 0.4446 on 32 x 128", shear_growth(fine, 0.4446),
          shear_rayleigh(0.4446, steps));
    value("shear-march-short", "early growth rate at k = 1.2, 24 x 96 (theory: no growth)",
          shear_growth(coarse, 1.2), 0.0);

    ShearFlow *flow = malloc(sizeof *flow);
    const ShearSpec free_run = {32, 96, 2.0 * PI / 0.4446, 16.0, 0.0};
    must(!flow || shear_init(flow, &free_run) != 0);
    shear_seed(flow, 1e-5);
    double rate = shear_rayleigh(0.4446, steps), anchor = 0.0;
    count = 0;
    for (int i = 0; i <= 144; i++, count++) {
        while (flow->time < 0.5 * i) {
            must(shear_step(flow, shear_dt(flow)) != 0);
        }
        xs[count] = (float)flow->time;
        ya[count] = (float)log10(fmax(shear_wave_energy(flow), 1e-30));
        if (i == 40) {
            anchor = ya[count] - 2.0 * rate * flow->time / log(10.0);
        }
    }
    for (int i = 0; i < count; i++) {
        yb[i] = (float)(anchor + 2.0 * rate * xs[i] / log(10.0));
    }
    ya[0] = ya[1];
    Series se[] = {{"time stepping", ya, "#1f77b4"}, {"Rayleigh's rate", yb, "#d62728"}};
    plot("shear-energy.svg", "Energy of the wave k = 0.4446 from a displacement of 1e-5",
         "time (delta / U)", "log10 wave energy", count, se, 2);

    const ShearSpec rolled = {32, 64, 2.0 * PI / 0.4446, 16.0, 0.002};
    must(shear_init(flow, &rolled) != 0);
    shear_seed(flow, 0.05);
    double at30 = 0.0;
    while (flow->time < 60.0) {
        if (at30 == 0.0 && flow->time >= 30.0) {
            at30 = shear_wave_energy(flow);
        }
        must(shear_step(flow, shear_dt(flow)) != 0);
    }
    value("shear-saturation",
          "wave energy at t = 60 over its value at t = 30, displacement 0.05, viscosity 0.002, "
          "32 x 64 (limits 1/3 and 1.5)",
          shear_wave_energy(flow) / at30, 1.0);
    value("shear-circulation", "circulation per unit length after the roll-up (theory 2 U)",
          shear_circulation(flow), 2.0);
    free(flow);
}

/* Seepage under a dam of half width `half` on a bed of depth 1 and width 8, in k dp / mu. */
static double seepage(Darcy *bed, double half, int cells)
{
    must(darcy_init(bed, (DarcyBed){8 * cells, cells, 1.0 / cells, 1.0, 1.0}) != 0);
    int edge = (int)lround(half * cells);
    for (int i = 0; i < bed->nx; i++) {
        if (i < 4 * cells - edge) {
            bed->ground[i] = 1.0;
        } else if (i >= 4 * cells + edge) {
            bed->ground[i] = 0.0;
        }
    }
    must(darcy_solve(bed) < 0);
    return darcy_flow(bed, (DarcyRange){0, 4 * cells});
}

static void fig_darcy(void)
{
    static Darcy bed;
    static float open[11], half[11], tight[11];
    float *const lines[] = {open, half, tight};
    const double permeability[] = {1.0, 0.5, 0.2};
    double gg = 0.0, gq = 0.0;
    for (int i = 0; i < 3; i++) {
        for (int n = 0; n <= 10; n++) {
            must(darcy_init(&bed, (DarcyBed){100, 1, 0.02, permeability[i], 1.0}) != 0);
            bed.ground[0] = 0.2 * n;
            bed.ground[99] = 0.0;
            must(darcy_solve(&bed) < 0);
            double gradient = (bed.p[0] - bed.p[99]) / (99.0 * 0.02);
            double flux = darcy_flow(&bed, (DarcyRange){0, 50}) / 0.02;
            xs[n] = (float)(0.1 * n);
            lines[i][n] = (float)flux;
            if (i == 1) {
                gg += gradient * gradient;
                gq += gradient * flux;
            }
        }
    }
    Series fluxes[] = {{"k/mu = 1", open, "#1f77b4"},
                       {"k/mu = 0.5", half, "#2ca02c"},
                       {"k/mu = 0.2", tight, "#d62728"}};
    plot("darcy-flux.svg", "Flux through a column against the pressure gradient",
         "pressure gradient", "flux", 11, fluxes, 3);
    value("darcy-slope", "slope of the flux against the gradient (theory k/mu)", gq / gg, 0.5);

    static float cells20[20], cells40[20], formula[20];
    for (int n = 0; n < 20; n++) {
        double b = 0.1 * (n + 1);
        xs[n] = (float)b;
        cells20[n] = (float)seepage(&bed, b, 20);
        cells40[n] = (float)seepage(&bed, b, 40);
        formula[n] = (float)darcy_dam_formula((DarcyDam){b, 1.0});
    }
    Series dams[] = {{"20 cells per depth", cells20, "#d62728"},
                     {"40 cells per depth", cells40, "#1f77b4"},
                     {"elliptic integrals", formula, "#7f7f7f"}};
    plot("darcy-dam.svg", "Seepage under a dam against the half width of its base",
         "half width over the depth of the bed", "seepage in k dp / mu", 20, dams, 3);
    value("darcy-dam", "seepage under a dam with b/T = 0.5, 80 cells per depth",
          seepage(&bed, 0.5, 80), darcy_dam_formula((DarcyDam){0.5, 1.0}));
}

/* Speed of a standing wave with four crests on a ring of length 8 pi (k = 1), from ten zero
 * crossings. */
static double timed_speed(Waves *w, double depth)
{
    must(waves_init(w, (WavesWater){8.0 * PI, depth, 9.81, 256}) != 0);
    for (int j = 0; j < w->water.nodes; j++) {
        w->height[j] = 0.01 * cos(j * w->dx);
        w->potential[j] = 0.5 * w->dt * 9.81 * w->height[j];
    }
    double last = waves_mode(w, 4), at = 0.0;
    for (int crossings = 0; crossings < 10;) {
        waves_step(w);
        double now = waves_mode(w, 4);
        if (now * last < 0.0) {
            crossings++;
            at = w->time - w->dt * now / (now - last);
        }
        last = now;
    }
    return 9.5 * PI / at;
}

static void fig_waves(void)
{
    static Waves w;
    static float timed[25], relation[25], shallow[25], deep[25];
    for (int n = 0; n < 25; n++) {
        double kd = 0.05 + 0.15 * n;
        xs[n] = (float)kd;
        timed[n] = (float)(timed_speed(&w, kd) / sqrt(9.81));
        relation[n] = (float)sqrt(tanh(kd));
        shallow[n] = (float)fmin(sqrt(kd), 1.3);
        deep[n] = 1.0F;
    }
    Series speeds[] = {{"timed in the model", timed, "#1f77b4"},
                       {"sqrt(tanh(k d))", relation, "#d62728"},
                       {"shallow water, sqrt(k d), cut at 1.3", shallow, "#2ca02c"},
                       {"deep water", deep, "#7f7f7f"}};
    plot("waves-speed.svg", "Speed of a wave against the depth of the water", "k d",
         "speed over sqrt(g / k)", 25, speeds, 4);
    const double depths[] = {0.1, 1.0, 6.0};
    for (int i = 0; i < 3; i++) {
        char id[32], what[64];
        (void)snprintf(id, sizeof id, "waves-speed-%.1f", depths[i]);
        (void)snprintf(what, sizeof what, "phase speed at k d = %.1f, k = 1, g = 9.81", depths[i]);
        value(id, what, timed_speed(&w, depths[i]), sqrt(9.81 * tanh(depths[i])));
    }

    static float early[512], late[512];
    must(waves_init(&w, (WavesWater){40.0, 1.0, 9.81, 512}) != 0);
    for (int j = 0; j < 512; j++) {
        double x = j * w.dx - 20.0;
        w.height[j] = 0.05 * exp(-0.5 * x * x / 0.09);
        xs[j] = (float)x;
    }
    while (w.time < 2.0) {
        waves_step(&w);
    }
    for (int j = 0; j < 512; j++) {
        early[j] = (float)(1000.0 * w.height[j]);
    }
    while (w.time < 4.0) {
        waves_step(&w);
    }
    for (int j = 0; j < 512; j++) {
        late[j] = (float)(1000.0 * w.height[j]);
    }
    Series splash[] = {{"after 2 s, front at 6.3 m", early, "#7f7f7f"},
                       {"after 4 s, front at 12.5 m", late, "#1f77b4"}};
    plot("waves-splash.svg", "A splash of 50 mm on water 1 m deep draws itself out", "place [m]",
         "height [mm]", 512, splash, 2);
}

static void fig_potential(void)
{
    static PotentialFlow flow;
    static float panels[128], formula[128], egg[128];
    must(potential_solve(&flow, (PotentialBody){128, 0.8, 0.25}) != 0);
    for (int i = 0; i < 128; i++) {
        egg[i] = (float)flow.cp[i];
    }
    must(potential_solve(&flow, (PotentialBody){128, 1.0, 0.0}) != 0);
    double worst = 0.0;
    for (int i = 0; i < 128; i++) {
        double angle = potential_angle(&flow, i), s = sin(angle);
        xs[i] = (float)((angle < 0.0 ? angle + 2.0 * PI : angle) * 180.0 / PI);
        panels[i] = (float)flow.cp[i];
        formula[i] = (float)(1.0 - 4.0 * s * s);
        worst = fmax(worst, fabs(flow.cp[i] - (1.0 - 4.0 * s * s)));
    }
    Series pressures[] = {{"circle, 128 panels", panels, "#1f77b4"},
                          {"1 - 4 sin^2", formula, "#d62728"},
                          {"egg, blunt in front", egg, "#7f7f7f"}};
    plot("potential-pressure.svg",
         "Pressure round a body in a perfect fluid (front at 180 degrees)",
         "angle from the rear [degrees]", "pressure coefficient", 128, pressures, 3);
    value("potential-pressure", "largest error of the pressure of the circle, 128 panels", worst,
          0.0);
    value("potential-drag-circle", "drag coefficient of the circle", 0.5 * potential_drag(&flow),
          0.0);

    static float drags[15], none[15];
    for (int n = 0; n < 15; n++) {
        int count = 32 + 16 * n;
        must(potential_solve(&flow, (PotentialBody){count, 0.8, 0.25}) != 0);
        xs[n] = 1.0F / (float)count;
        drags[n] = (float)fabs(potential_drag(&flow));
        none[n] = 0.0F;
    }
    Series eggs[] = {{"egg", drags, "#1f77b4"}, {"d'Alembert", none, "#d62728"}};
    plot("potential-drag.svg", "The false drag of the egg goes to 0 with the panels",
         "one over the number of panels", "size of the drag", 15, eggs, 2);
    value("potential-drag-egg", "drag of the egg extrapolated from 128 and 256 panels",
          2.0 * drags[14] - drags[6], 0.0);
}

int main(int argc, char **argv)
{
    (void)snprintf(dir, sizeof dir, "%s", argc > 1 ? argv[1] : "docs/theory/figures");
    values = fopen(path("values.md"), "w");
    if (!values) {
        (void)fprintf(stderr, "cannot write %s/values.md\n", dir);
        return 1;
    }
    (void)fprintf(
        values,
        "# Measured values\n\nWritten by `make theory-figs` (tests/theory_figs.c) from the "
        "program's own functions. Do not edit by hand.\n"
        "Units: the pond is the unit square (lengths in domain widths), times in seconds, "
        "density 1. The last column is the relative error; where the theory column is 0 it is "
        "the absolute value.\n\n"
        "| id | what is measured | measured | theory | error |\n|---|---|---|---|---|\n");
    fig_walls();
    fig_diffusion();
    fig_advection();
    fig_projection();
    fig_force();
    fig_vorticity();
    fig_swimmer();
    fig_reynolds();
    fig_sample();
    val_view();
    fig_jet();
    fig_stamina();
    fig_rules();
    val_story();
    fig_wake();
    fig_pipe();
    fig_venturi();
    fig_stokes();
    fig_scallop();
    fig_benard();
    fig_shear();
    fig_darcy();
    fig_waves();
    fig_potential();
    int bad = ferror(values) != 0;
    if (fclose(values) != 0 || bad) {
        return 1;
    }
    return 0;
}
