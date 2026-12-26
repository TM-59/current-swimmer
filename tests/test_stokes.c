/* Stokes drag on a sphere (handbook S29) and the scallop theorem (S30): src/stokes.c against
 * F = 6 pi mu a U and the exact velocity field, the Stimson-Jeffery drag of two spheres, the
 * coasting distance m v / zeta, and the zero net travel of a reciprocal stroke.
 * Every comparison is written so that NaN fails, and each check counts the comparisons it made
 * so a loop that silently runs zero times fails too. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include "../src/stokes.h"

#define PI 3.14159265358979323846
#define DEPTH 0.3

static int failures;

#define CHECK(cond, ...)                                                                           \
    do {                                                                                           \
        if (!(cond)) {                                                                             \
            failures++;                                                                            \
            printf("FAIL %s:%d: ", __FILE__, __LINE__);                                            \
            printf(__VA_ARGS__);                                                                   \
            printf("\n");                                                                          \
        }                                                                                          \
    } while (0)

/* True when |got - want| <= tol * scale; false for NaN. */
static int near(double got, double want, double scale, double tol)
{
    return fabs(got - want) <= tol * fabs(scale);
}

static double norm(const double v[3])
{
    return sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
}

/* One sphere of radius a at the origin moving with velocity w in fluid of viscosity mu. */
static StokesSpec one_sphere(double a, double mu, const double w[3])
{
    StokesSpec s = {1, STOKES_POINTS, DEPTH, mu, {{{0}, a, {w[0], w[1], w[2]}}, {{0}, 0, {0}}}};
    return s;
}

/* Two spheres of radius 1 on the z axis, `apart` between their centres, both moving along z. */
static StokesSpec pair(int points, double apart)
{
    StokesSpec s = {2, points, DEPTH, 1.0, {{{0}, 1.0, {0, 0, 1.0}}, {{0}, 1.0, {0, 0, 1.0}}}};
    s.sphere[1].centre[2] = apart;
    return s;
}

static void test_drag_follows_stokes_law(void)
{
    const double radii[] = {0.5, 1.0, 2.0}, viscosities[] = {1.0, 3.0};
    const double moves[][3] = {{0.7, 0.0, 0.0}, {0.21, -0.35, 0.567}};
    StokesFlow *flow = malloc(sizeof *flow);
    CHECK(flow != NULL, "no memory");
    int compared = 0;
    for (int i = 0; flow && i < 3; i++) {
        for (int j = 0; j < 2; j++) {
            for (int k = 0; k < 2; k++) {
                StokesSpec s = one_sphere(radii[i], viscosities[j], moves[k]);
                CHECK(stokes_solve(&s, flow) == 0, "valid sphere refused");
                double drag[3], miss[3], law = 6.0 * PI * viscosities[j] * radii[i];
                stokes_drag(flow, 0, drag);
                for (int c = 0; c < 3; c++) {
                    miss[c] = drag[c] + law * moves[k][c];
                }
                CHECK(near(norm(miss), 0.0, law * norm(moves[k]), 1e-3),
                      "a = %g, mu = %g, move %d: drag off Stokes' law by %g of it", radii[i],
                      viscosities[j], k, norm(miss) / (law * norm(moves[k])));
                compared++;
            }
        }
    }
    CHECK(compared >= 12, "compared %d cases, need at least 12", compared);
    free(flow);
}

/* Stokes' solution for a sphere of radius 1 moving with velocity w, at x from its centre. */
static void exact_field(const double w[3], const double x[3], double u[3])
{
    double r = norm(x), dot = w[0] * x[0] + w[1] * x[1] + w[2] * x[2];
    for (int c = 0; c < 3; c++) {
        u[c] = 0.75 * (w[c] / r + dot * x[c] / (r * r * r)) +
               0.25 * (w[c] / (r * r * r) - 3.0 * dot * x[c] / (r * r * r * r * r));
    }
}

static void test_velocity_field_matches_stokes_solution(void)
{
    const double move[3] = {0.0, 0.0, 1.0}, shells[] = {1.0, 1.05, 1.5, 3.0};
    StokesSpec s = one_sphere(1.0, 1.0, move);
    StokesFlow *flow = malloc(sizeof *flow);
    CHECK(flow != NULL, "no memory");
    CHECK(flow && stokes_solve(&s, flow) == 0, "valid sphere refused");
    int compared = 0;
    double worst = 0.0;
    for (int k = 0; flow && k < 4; k++) {
        for (int i = 0; i < 25; i++) { /* directions between the lattice points of the solver */
            double z = 1.0 - (2.0 * i + 1.0) / 25.0, phi = 1.0 + 2.1 * i, rho = sqrt(1.0 - z * z);
            double x[3] = {shells[k] * rho * cos(phi), shells[k] * rho * sin(phi), shells[k] * z};
            double got[3], want[3], miss[3];
            stokes_velocity(flow, x, got);
            exact_field(move, x, want);
            for (int c = 0; c < 3; c++) {
                miss[c] = got[c] - want[c];
            }
            CHECK(near(norm(miss), 0.0, 1.0, 2e-3), "r = %g, point %d: velocity off by %g U",
                  shells[k], i, norm(miss));
            worst = fmax(worst, norm(miss));
            compared++;
        }
    }
    CHECK(compared >= 100, "compared %d points, need at least 100", compared);
    CHECK(worst > 0.0, "the field is not the formula copied: largest miss %g", worst);
    free(flow);
}

/* Stimson & Jeffery (1926): drag on each of two equal spheres moving together along their line of
 * centres, as a share of Stokes' law; the centres are 2 a cosh(alpha) apart. */
static double stimson_jeffery(double alpha)
{
    double sum = 0.0;
    for (int n = 1; n < 200; n++) {
        double weight = n * (n + 1.0) / ((2.0 * n - 1.0) * (2.0 * n + 3.0));
        double top = 4.0 * pow(sinh((n + 0.5) * alpha), 2) -
                     pow((2.0 * n + 1.0) * sinh(alpha), 2);
        double bottom = 2.0 * sinh((2.0 * n + 1.0) * alpha) + (2.0 * n + 1.0) * sinh(2.0 * alpha);
        double term = weight * (1.0 - top / bottom);
        sum += term;
        if (fabs(term) < 1e-16) {
            break;
        }
    }
    return 4.0 / 3.0 * sinh(alpha) * sum;
}

static void test_two_spheres_shield_each_other(void)
{
    const double alphas[] = {0.5, 1.0, 2.0};
    StokesFlow *flow = malloc(sizeof *flow);
    CHECK(flow != NULL, "no memory");
    int compared = 0;
    for (int i = 0; flow && i < 3; i++) {
        StokesSpec s = pair(64, 2.0 * cosh(alphas[i]));
        CHECK(stokes_solve(&s, flow) == 0, "valid pair refused");
        double want = stimson_jeffery(alphas[i]), share[2];
        for (int k = 0; k < 2; k++) {
            double drag[3];
            stokes_drag(flow, k, drag);
            share[k] = -drag[2] / (6.0 * PI);
            CHECK(near(share[k], want, want, 5e-3), "alpha = %g, sphere %d: %g, theory %g",
                  alphas[i], k, share[k], want);
            compared++;
        }
        CHECK(share[0] < 1.0 && share[1] < 1.0, "alpha = %g: a neighbour must lower the drag",
              alphas[i]);
    }
    CHECK(compared >= 6, "compared %d drags, need at least 6", compared);
    free(flow);
}

static void test_coasting_stops_within_a_hair(void)
{
    const double mass = 2.5, speed = 0.8, move[3] = {1.0, 0.0, 0.0};
    StokesSpec s = one_sphere(1.0, 1.0, move);
    StokesFlow *flow = malloc(sizeof *flow);
    CHECK(flow != NULL, "no memory");
    CHECK(flow && stokes_solve(&s, flow) == 0, "valid sphere refused");
    double drag[3] = {NAN, NAN, NAN};
    if (flow) {
        stokes_drag(flow, 0, drag);
    }
    double zeta = -drag[0], tau = mass / zeta;
    double want = mass * speed / (6.0 * PI);
    double far = stokes_coast(zeta, mass, speed, tau / 50.0, 2000);
    CHECK(near(far, want, want, 1e-3), "coasted %g, theory m v / (6 pi mu a) = %g", far, want);
    /* doubling the viscosity halves the distance: no coasting in syrup */
    double thick = stokes_coast(2.0 * zeta, mass, speed, tau / 100.0, 2000);
    CHECK(near(thick, 0.5 * far, far, 1e-6), "twice the drag: %g, half of %g expected", thick, far);
    CHECK(isnan(stokes_coast(0.0, mass, speed, 0.1, 10)), "zero drag accepted");
    free(flow);
}

static void test_reciprocal_stroke_goes_nowhere(void)
{
    const StokesSwimmer swimmer = {{1.0, 0.5}, 1.0, 48, DEPTH};
    const double span[2] = {2.5, 4.5};
    const int paces[][2] = {{6, 24}, {24, 6}}; /* open fast and close slowly, and the reverse */
    int compared = 0;
    for (int i = 0; i < 2; i++) {
        double opened = NAN, closed = NAN;
        CHECK(stokes_stroke(&swimmer, span, paces[i], &opened, &closed) == 0, "stroke refused");
        /* the big sphere is pushed back while the rod opens: a fifth of the stroke at least */
        CHECK(opened < -0.2 * (span[1] - span[0]), "pace %d: moved only %g while opening", i,
              opened);
        CHECK(near(closed, 0.0, opened, 2e-3), "pace %d: net travel %g after moving %g", i, closed,
              opened);
        compared++;
    }
    CHECK(compared >= 2, "compared %d strokes, need at least 2", compared);
}

static void test_rejects_bad_input(void)
{
    const double still[3] = {0.0, 0.0, 0.0};
    StokesFlow *flow = malloc(sizeof *flow);
    CHECK(flow != NULL, "no memory");
    if (!flow) {
        return;
    }
    StokesSpec few = one_sphere(1.0, 1.0, still), shallow = one_sphere(1.0, 1.0, still);
    StokesSpec inviscid = one_sphere(1.0, 0.0, still);
    few.points = 4;
    shallow.depth = 1.0;
    CHECK(stokes_solve(&few, flow) == -1, "four points accepted");
    CHECK(stokes_solve(&shallow, flow) == -1, "forces on the surface accepted");
    CHECK(stokes_solve(&inviscid, flow) == -1, "zero viscosity accepted");
    StokesSpec touching = pair(48, 2.0);
    CHECK(stokes_solve(&touching, flow) == -1, "touching spheres accepted");
    const StokesSwimmer swimmer = {{1.0, 0.5}, 1.0, 48, DEPTH};
    const double span[2] = {2.5, 4.5}, backwards[2] = {4.5, 2.5};
    const int none[2] = {0, 8}, some[2] = {4, 4};
    double opened, closed;
    CHECK(stokes_stroke(&swimmer, span, none, &opened, &closed) == -1, "zero steps accepted");
    CHECK(stokes_stroke(&swimmer, backwards, some, &opened, &closed) == -1,
          "closing stroke accepted as an opening");
    free(flow);
}

int main(void)
{
    test_drag_follows_stokes_law();
    test_velocity_field_matches_stokes_solution();
    test_two_spheres_shield_each_other();
    test_coasting_stops_within_a_hair();
    test_reciprocal_stroke_goes_nowhere();
    test_rejects_bad_input();
    if (failures) {
        printf("%d failure(s)\n", failures);
        return 1;
    }
    printf("stokes: all tests passed\n");
    return 0;
}
