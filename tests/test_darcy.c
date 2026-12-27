/* Darcy's law (handbook S33). Expectations and tolerances are fixed before the model is written;
 * every comparison is written so that NaN fails. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include "../src/darcy.h"

static int failures;
#define CHECK(condition)                                                                           \
    do {                                                                                           \
        if (!(condition)) {                                                                        \
            (void)printf("FAIL line %d: %s\n", __LINE__, #condition);                              \
            failures++;                                                                            \
        }                                                                                          \
    } while (0)

static Darcy bed;

/* A column of 100 cells lying on its side, fed and drained through the ground above its two ends.
 */
static void test_flux_is_linear(void)
{
    const double pairs[3][2] = {{1.0, 1.0}, {2e-3, 0.5}, {7.0, 30.0}};
    for (int i = 0; i < 3; i++) {
        double k = pairs[i][0], mu = pairs[i][1];
        double gg = 0.0, gq = 0.0, worst = 0.0;
        for (int n = 1; n <= 5; n++) {
            CHECK(darcy_init(&bed, (DarcyBed){100, 1, 0.02, k, mu}) == 0);
            double dp = 0.4 * n;
            bed.ground[0] = dp;
            bed.ground[99] = 0.0;
            CHECK(darcy_solve(&bed) > 0);
            /* Between the middles of the end cells the flow is that of a straight column. */
            double gradient = (bed.p[0] - bed.p[99]) / (99.0 * 0.02);
            double flux = darcy_flow(&bed, (DarcyRange){0, 50}) / 0.02;
            gg += gradient * gradient;
            gq += gradient * flux;
            worst = fmax(worst, fabs(flux / (k / mu * gradient) - 1.0));
            CHECK(gradient > 0.0);
            CHECK(fabs(flux * mu / k - gradient) <= 1e-8 * gradient);
            /* Two half cells up to the ground add the resistance of one cell. */
            CHECK(fabs(gradient * 100.0 * 0.02 / dp - 1.0) <= 1e-8);
        }
        double slope = gq / gg;
        (void)printf("k = %g, mu = %g: slope %.9g, k/mu %.9g, worst point %.1e\n", k, mu, slope,
                     k / mu, worst);
        CHECK(fabs(slope / (k / mu) - 1.0) <= 1e-8);
    }
}

static void test_layers(void)
{
    CHECK(darcy_init(&bed, (DarcyBed){90, 1, 1.0 / 90.0, 1.0, 1.0}) == 0);
    for (int i = 0; i < 90; i++) {
        double layer = i < 60 ? 0.1 : 5.0;
        bed.k[i] = i < 30 ? 1.0 : layer;
    }
    bed.ground[0] = 1.0;
    bed.ground[89] = 0.0;
    CHECK(darcy_solve(&bed) > 0);
    double flux = darcy_flow(&bed, (DarcyRange){0, 45}) * 90.0;
    /* The layers in a row, each a third long. */
    double want = 1.0 / (1.0 / 3.0 / 1.0 + 1.0 / 3.0 / 0.1 + 1.0 / 3.0 / 5.0);
    CHECK(fabs(flux / want - 1.0) <= 1e-8);
}

/* Error of the seepage under a dam of half width `half` on a bed of depth 1 and width 8. */
static double dam_error(double half, int cells)
{
    CHECK(darcy_init(&bed, (DarcyBed){8 * cells, cells, 1.0 / cells, 1.0, 1.0}) == 0);
    int edge = (int)lround(half * cells);
    for (int i = 0; i < bed.nx; i++) {
        if (i < 4 * cells - edge) {
            bed.ground[i] = 1.0;
        } else if (i >= 4 * cells + edge) {
            bed.ground[i] = 0.0;
        }
    }
    CHECK(darcy_solve(&bed) > 0);
    double flow = darcy_flow(&bed, (DarcyRange){0, 4 * cells});
    double want = darcy_dam_formula((DarcyDam){half, 1.0});
    (void)printf("b/T = %.2f, %d cells: Q %.5f, formula %.5f\n", half, cells, flow, want);
    return fabs(flow / want - 1.0);
}

static void test_dam(void)
{
    const double halves[] = {0.25, 0.5, 1.0};
    for (int i = 0; i < 3; i++) {
        double coarse = dam_error(halves[i], 40), fine = dam_error(halves[i], 80);
        CHECK(coarse <= 0.02);
        CHECK(coarse / fine >= 1.6);
    }
    /* A wide dam: a straight stretch of length 2b and depth T, Q = T / 2b with a small addition. */
    CHECK(fabs(darcy_dam_formula((DarcyDam){20.0, 1.0}) * 40.0 - 1.0) <= 0.05);
}

static void test_balance(void)
{
    CHECK(darcy_init(&bed, (DarcyBed){120, 30, 0.1, 1.0, 2.0}) == 0);
    for (int c = 0; c < bed.nx * bed.nz; c++) {
        bed.k[c] = c % 7 == 0 || (c / 120 > 10 && c % 120 > 50 && c % 120 < 60) ? 0.01 : 1.0;
    }
    for (int i = 0; i < bed.nx; i++) {
        if (i < 40 || i >= 80) {
            bed.ground[i] = i < 40 ? 3.0 : -1.0;
        }
    }
    CHECK(darcy_solve(&bed) > 0);
    double in = darcy_flow(&bed, (DarcyRange){0, 40}),
           out = darcy_flow(&bed, (DarcyRange){80, 120});
    CHECK(in > 0.0);
    CHECK(fabs(in + out) <= 1e-8 * in);
}

static void test_invalid_beds(void)
{
    /* A refusal counts only when a good bed is accepted. */
    int accepted = darcy_init(&bed, (DarcyBed){10, 5, 0.1, 1.0, 1.0}) == 0;
    CHECK(accepted && darcy_solve(&bed) == -1); /* the ground is covered everywhere */
    CHECK(accepted && darcy_init(&bed, (DarcyBed){0, 5, 0.1, 1.0, 1.0}) == -1);
    CHECK(accepted && darcy_init(&bed, (DarcyBed){10, DARCY_NZ + 1, 0.1, 1.0, 1.0}) == -1);
    CHECK(accepted && darcy_init(&bed, (DarcyBed){10, 5, 0.1, -1.0, 1.0}) == -1);
    CHECK(accepted && darcy_init(&bed, (DarcyBed){10, 5, 0.1, 1.0, NAN}) == -1);
    CHECK(accepted && isnan(darcy_dam_formula((DarcyDam){0.0, 1.0})));
}

int main(void)
{
    test_flux_is_linear();
    test_layers();
    test_dam();
    test_balance();
    test_invalid_beds();
    (void)printf("darcy: %d failure(s)\n", failures);
    return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
