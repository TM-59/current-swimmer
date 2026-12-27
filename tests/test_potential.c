/* Potential flow and d'Alembert's paradox (handbook S35). Expectations and tolerances are fixed
 * before the model is written; every comparison is written so that NaN fails. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include "../src/potential.h"

static int failures;
#define CHECK(condition)                                                                           \
    do {                                                                                           \
        if (!(condition)) {                                                                        \
            (void)printf("FAIL line %d: %s\n", __LINE__, #condition);                              \
            failures++;                                                                            \
        }                                                                                          \
    } while (0)

static PotentialFlow flow;

static void test_pressure(void)
{
    CHECK(potential_solve(&flow, (PotentialBody){128, 1.0, 0.0}) == 0);
    double worst = 0.0;
    int compared = 0;
    for (int i = 0; i < flow.body.panels; i++) {
        double s = sin(potential_angle(&flow, i));
        double gap = fabs(flow.cp[i] - (1.0 - 4.0 * s * s));
        worst = gap <= worst ? worst : gap;
        compared += isfinite(gap) != 0;
    }
    (void)printf("largest pressure error on 128 panels %.2e\n", worst);
    CHECK(worst <= 0.01);
    CHECK(compared == 128);
}

static double drag_of(PotentialBody body)
{
    CHECK(potential_solve(&flow, body) == 0);
    return fabs(potential_drag(&flow));
}

static void test_no_drag(void)
{
    CHECK(drag_of((PotentialBody){128, 1.0, 0.0}) <= 1e-10);
    CHECK(drag_of((PotentialBody){128, 0.4, 0.0}) <= 1e-10);
    double coarse = drag_of((PotentialBody){128, 0.8, 0.25});
    double fine = drag_of((PotentialBody){256, 0.8, 0.25});
    (void)printf("drag of the egg %.2e on 128 panels, %.2e on 256\n", coarse, fine);
    /* Flat panels are of first order on a body that is not the same in front and behind: half the
     * panel, half the drag, and what is left for panels of size 0 is the drag of the body. */
    CHECK(fabs(coarse / fine / 2.0 - 1.0) <= 0.1);
    CHECK(fabs(2.0 * fine - coarse) <= 2e-3);
}

static void test_field(void)
{
    CHECK(potential_solve(&flow, (PotentialBody){128, 1.0, 0.0}) == 0);
    int good = 0;
    for (int k = 0; k < 60; k++) {
        double r = 1.2 + 0.1 * (k % 10), t = 0.1047 * k + 0.05;
        double at[2] = {r * cos(t), r * sin(t)}, v[2];
        potential_velocity(&flow, at, v);
        /* u - i v = 1 - 1 / z^2 */
        double u = 1.0 - cos(2.0 * t) / (r * r), w = -sin(2.0 * t) / (r * r);
        good += fabs(v[0] - u) <= 0.01 && fabs(v[1] - w) <= 0.01;
    }
    CHECK(good == 60);
}

static void test_tight_surface(void)
{
    CHECK(potential_solve(&flow, (PotentialBody){128, 1.0, 0.0}) == 0);
    double sum = 0.0;
    int working = 0;
    for (int i = 0; i < flow.body.panels; i++) {
        sum += flow.strength[i] * hypot(flow.x[i + 1] - flow.x[i], flow.y[i + 1] - flow.y[i]);
        working += fabs(flow.strength[i]) > 0.01;
    }
    CHECK(working > 100);
    CHECK(fabs(sum) <= 1e-10);
}

static void test_invalid_bodies(void)
{
    /* A refusal counts only when a good body is accepted. */
    int accepted = potential_solve(&flow, (PotentialBody){32, 1.0, 0.0}) == 0;
    CHECK(accepted && potential_solve(&flow, (PotentialBody){4, 1.0, 0.0}) == -1);
    CHECK(accepted &&
          potential_solve(&flow, (PotentialBody){POTENTIAL_PANELS + 1, 1.0, 0.0}) == -1);
    CHECK(accepted && potential_solve(&flow, (PotentialBody){32, 0.0, 0.0}) == -1);
    CHECK(accepted && potential_solve(&flow, (PotentialBody){32, 1.0, NAN}) == -1);
}

int main(void)
{
    test_pressure();
    test_no_drag();
    test_field();
    test_tight_surface();
    test_invalid_bodies();
    (void)printf("potential: %d failure(s)\n", failures);
    return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
