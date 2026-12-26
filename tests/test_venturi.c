/* Bernoulli in a Venturi tube (handbook S28): src/venturi.c against
 * p1 - p2 = Q^2 (1/a^2 - 1) / 2, recovery downstream and the unsteady push dQ/dt int dx/A.
 * Every comparison is written so that NaN fails, and each check counts the comparisons it made
 * so a loop that silently runs zero times fails too. */
#include <math.h>
#include <stdio.h>

#include "../src/venturi.h"

#define CELLS 400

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

static void test_throat_drop_follows_bernoulli(void)
{
    const double throats[] = {0.3, 0.5, 0.8}, flows[] = {0.5, 1.0};
    int compared = 0;
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 2; j++) {
            VenturiSpec s = {CELLS, throats[i], 0.5};
            double p[CELLS + 1];
            CHECK(venturi_pressure(s, flows[j], 0.0, p) == 0, "valid tube refused");
            double want = 0.5 * flows[j] * flows[j] * (1.0 / (throats[i] * throats[i]) - 1.0);
            double drop = p[0] - p[CELLS / 2];
            CHECK(near(drop, want, want, 0.01), "a = %g, Q = %g: drop %g, Bernoulli %g", throats[i],
                  flows[j], drop, want);
            compared++;
        }
    }
    CHECK(compared >= 6, "compared %d cases, need at least 6", compared);
}

static void test_pressure_recovers_downstream(void)
{
    VenturiSpec s = {CELLS, 0.5, 0.5};
    double p[CELLS + 1];
    CHECK(venturi_pressure(s, 1.0, 0.0, p) == 0, "valid tube refused");
    /* outlet pressure as a share of the computed throat drop: NaN (and a failure) if there is
     * no drop at all */
    double share = p[CELLS] / (p[0] - p[CELLS / 2]);
    CHECK(fabs(share) <= 1e-3, "outlet pressure %g is %g of the throat drop", p[CELLS], share);
}

static void test_acceleration_needs_extra_push(void)
{
    VenturiSpec s = {CELLS, 0.5, 0.5}, fine = {4000, 0.5, 0.5};
    double p[CELLS + 1];
    CHECK(venturi_pressure(s, 0.0, 1.0, p) == 0, "valid tube refused");
    double integral = 0.0; /* Simpson's rule for the integral of 1 / A on 4000 cells */
    for (int i = 0; i <= fine.n; i++) {
        double w = i == 0 || i == fine.n ? 1.0 : (i % 2 ? 4.0 : 2.0);
        integral += w / venturi_area(fine, (double)i / fine.n);
    }
    integral /= 3.0 * fine.n;
    CHECK(near(p[CELLS], -integral, integral, 0.01), "outlet %g, theory %g", p[CELLS], -integral);
    CHECK(integral > 1.0, "the narrowing lengthens the water column: integral %g", integral);
}

static void test_rejects_bad_tube(void)
{
    double p[CELLS + 1];
    CHECK(venturi_pressure((VenturiSpec){1, 0.5, 0.5}, 1.0, 0.0, p) == -1, "one cell accepted");
    CHECK(venturi_pressure((VenturiSpec){CELLS, 0.0, 0.5}, 1.0, 0.0, p) == -1,
          "zero throat accepted");
}

int main(void)
{
    test_throat_drop_follows_bernoulli();
    test_pressure_recovers_downstream();
    test_acceleration_needs_extra_push();
    test_rejects_bad_tube();
    if (failures) {
        printf("%d failure(s)\n", failures);
        return 1;
    }
    printf("venturi: all tests passed\n");
    return 0;
}
