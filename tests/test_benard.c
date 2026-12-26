/* Rayleigh-Benard convection (handbook S31): src/benard.c against the critical Rayleigh number of
 * a layer between rigid walls (1707.762 at k = 3.117), the exact marginal curve between free
 * walls ((pi^2 + k^2)^3 / k^2, lowest 27 pi^4 / 4 at pi / sqrt 2), the growth rate of rolls in the
 * time-stepping model against the linear dispersion relation, and the heat flux on both sides of
 * the onset.
 * Every comparison is written so that NaN fails, and each check counts the comparisons it made
 * so a loop that silently runs zero times fails too. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include "../src/benard.h"

#define PI 3.14159265358979323846
#define RIGID_RA 1707.762 /* Chandrasekhar (1961), table III; Reid & Harris (1958) */
#define RIGID_K 3.117

static const BenardGrid RIGID = {BENARD_RIGID, 128}, FREE = {BENARD_FREE, 128};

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

/* True when |got - want| <= tol * |want|; false for NaN. */
static int within(double got, double want, double tol)
{
    return fabs(got - want) <= tol * fabs(want);
}

/* Growth rate of one pair of rolls in the time-stepping model: seeds the layer with amplitude
 * 1e-6, lets the decaying part of the disturbance die until `from`, and measures the logarithm
 * of the mode's amplitude over the next `span` time units. NaN when anything fails. */
typedef struct {
    double from;
    double span;
} Window;

static double growth(const BenardSpec *spec, Window window)
{
    BenardCell *cell = malloc(sizeof *cell);
    if (!cell || benard_init(cell, spec) != 0) {
        free(cell);
        return NAN;
    }
    benard_seed(cell, 1e-6);
    double dt = benard_dt(cell), start = NAN;
    int first = (int)ceil(window.from / dt), last = first + (int)ceil(window.span / dt);
    for (int n = 0; n < last; n++) {
        if (n == first) {
            start = benard_mode(cell);
        }
        if (benard_step(cell, dt) != 0) {
            free(cell);
            return NAN;
        }
    }
    double rate = log(benard_mode(cell) / start) / ((last - first) * dt);
    free(cell);
    return rate;
}

/* The larger root of (s + Pr K^2)(s + K^2) K^2 = Ra Pr k^2, K^2 = pi^2 + k^2: the growth rate of
 * a disturbance of wavenumber k between free walls. */
static double free_rate(const BenardSpec *spec)
{
    double k = 2.0 * PI / spec->length, big = PI * PI + k * k, pr = spec->prandtl;
    double sum = (1.0 + pr) * big, product = pr * big * big - spec->rayleigh * pr * k * k / big;
    return 0.5 * (-sum + sqrt(sum * sum - 4.0 * product));
}

static void test_rigid_walls_onset_at_1708(void)
{
    BenardOnset onset = {NAN, NAN};
    CHECK(benard_onset(&RIGID, &onset) == 0, "valid search refused");
    CHECK(within(onset.rayleigh, 1708.0, 0.1), "onset at Ra = %g, more than 10 %% from 1708",
          onset.rayleigh);
    CHECK(within(onset.rayleigh, RIGID_RA, 1e-3), "onset at Ra = %g, not 1707.762", onset.rayleigh);
    CHECK(within(onset.wavenumber, RIGID_K, 1e-3), "onset at k = %g, not 3.117", onset.wavenumber);
    /* The marginal curve rises on both sides of its lowest point. */
    double low = benard_marginal(&RIGID, RIGID_K);
    CHECK(benard_marginal(&RIGID, 2.0) > 1.1 * low, "no rise towards long waves");
    CHECK(benard_marginal(&RIGID, 4.5) > 1.1 * low, "no rise towards short waves");
}

static void test_free_walls_follow_the_exact_curve(void)
{
    BenardOnset onset = {NAN, NAN};
    CHECK(benard_onset(&FREE, &onset) == 0, "valid search refused");
    CHECK(within(onset.rayleigh, 27.0 * pow(PI, 4.0) / 4.0, 1e-4),
          "onset at Ra = %.6f, not 27 pi^4 / 4 = %.6f", onset.rayleigh, 27.0 * pow(PI, 4.0) / 4.0);
    CHECK(within(onset.wavenumber, PI / sqrt(2.0), 1e-3), "onset at k = %g, not pi / sqrt 2",
          onset.wavenumber);
    int compared = 0;
    for (int i = 1; i <= 5; i++) {
        double k = (double)i, exact = pow(PI * PI + k * k, 3.0) / (k * k);
        double got = benard_marginal(&FREE, k);
        CHECK(within(got, exact, 1e-3), "k = %g: marginal Ra = %g, exact %g", k, got, exact);
        /* Rigid walls hold the fluid back, so the layer stays stable to a higher Ra. */
        CHECK(benard_marginal(&RIGID, k) > 1.2 * got,
              "k = %g: rigid walls no more stable than free ones", k);
        compared++;
    }
    CHECK(compared >= 5, "only %d wavenumbers compared", compared);
}

static void test_rolls_grow_at_the_linear_rate(void)
{
    const double rayleighs[] = {400.0, 900.0, 1500.0}, prandtls[] = {0.7, 3.0};
    const Window window = {0.3, 0.2};
    int compared = 0;
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 2; j++) {
            BenardSpec spec = {BENARD_FREE, 32, 16, 2.0 * sqrt(2.0), rayleighs[i], prandtls[j]};
            double got = growth(&spec, window), want = free_rate(&spec);
            CHECK(within(got, want, 0.02), "Ra = %g, Pr = %g: growth rate %g, theory %g",
                  rayleighs[i], prandtls[j], got, want);
            compared++;
        }
    }
    CHECK(compared >= 6, "only %d growth rates compared", compared);
    /* On either side of 27 pi^4 / 4 the same rolls decay and grow. */
    double onset = 27.0 * pow(PI, 4.0) / 4.0;
    BenardSpec below = {BENARD_FREE, 32, 16, 2.0 * sqrt(2.0), 0.95 * onset, 1.0}, above = below;
    above.rayleigh = 1.05 * onset;
    CHECK(growth(&below, window) < 0.0, "rolls grow 5 %% below the onset");
    CHECK(growth(&above, window) > 0.0, "rolls decay 5 %% above the onset");
}

static void test_rolls_appear_past_1708_between_rigid_walls(void)
{
    const Window window = {0.5, 0.5};
    BenardSpec below = {BENARD_RIGID, 32, 16, 2.0 * PI / RIGID_K, 0.9 * RIGID_RA, 1.0};
    BenardSpec above = below;
    above.rayleigh = 1.1 * RIGID_RA;
    double slow = growth(&below, window), fast = growth(&above, window);
    CHECK(slow < 0.0, "rolls grow at 0.9 of the critical Rayleigh number (rate %g)", slow);
    CHECK(fast > 0.0, "rolls decay at 1.1 of the critical Rayleigh number (rate %g)", fast);
    /* The growth rate is close to linear in Ra near the onset; where the line through the two
     * rates crosses zero is the model's own critical Rayleigh number. */
    double onset = below.rayleigh - slow * (above.rayleigh - below.rayleigh) / (fast - slow);
    CHECK(within(onset, RIGID_RA, 0.05), "time-stepping onset at Ra = %g, not within 5 %% of 1708",
          onset);
}

/* The Nusselt number after `until` time units from a seed of amplitude 0.05. NaN on failure. */
static double nusselt_after(const BenardSpec *spec, double until)
{
    BenardCell *cell = malloc(sizeof *cell);
    if (!cell || benard_init(cell, spec) != 0) {
        free(cell);
        return NAN;
    }
    benard_seed(cell, 0.05);
    while (cell->time < until) {
        if (benard_step(cell, benard_dt(cell)) != 0) {
            free(cell);
            return NAN;
        }
    }
    double nu = benard_nusselt(cell);
    free(cell);
    return nu;
}

static void test_convection_carries_extra_heat(void)
{
    BenardSpec calm = {BENARD_RIGID, 32, 16, 2.0 * PI / RIGID_K, 0.5 * RIGID_RA, 1.0};
    BenardSpec rolling = calm;
    rolling.rayleigh = 3.0 * RIGID_RA;
    double nu_calm = nusselt_after(&calm, 1.5);
    CHECK(fabs(nu_calm - 1.0) <= 1e-3, "below the onset Nu = %g, not 1", nu_calm);
    double nu_mid = nusselt_after(&rolling, 1.5), nu_end = nusselt_after(&rolling, 2.0);
    CHECK(nu_end > 1.5, "at three times the onset Nu = %g, no convection", nu_end);
    CHECK(nu_end < 6.0, "at three times the onset Nu = %g, far above a steady roll", nu_end);
    CHECK(fabs(nu_end - nu_mid) <= 0.01 * nu_end, "rolls not steady: Nu %g then %g", nu_mid,
          nu_end);
}

static void test_rejects_bad_input(void)
{
    BenardOnset onset;
    CHECK(isnan(benard_marginal(&RIGID, 0.0)), "zero wavenumber accepted");
    const BenardGrid four = {BENARD_RIGID, 4}, many = {BENARD_RIGID, BENARD_LEVELS + 1};
    const BenardGrid odd = {BENARD_RIGID, 33}, eight = {BENARD_RIGID, 8};
    CHECK(isnan(benard_marginal(&four, 3.0)), "four levels accepted");
    CHECK(isnan(benard_marginal(&many, 3.0)), "too many levels accepted");
    CHECK(benard_onset(&odd, &onset) == -1, "odd level count accepted");
    CHECK(benard_onset(&eight, &onset) == -1, "eight levels accepted for the search");
    BenardCell *cell = malloc(sizeof *cell);
    CHECK(cell != NULL, "no memory");
    if (!cell) {
        return;
    }
    const BenardSpec good = {BENARD_FREE, 16, 8, 2.0, 1000.0, 1.0};
    BenardSpec wide = good, flat = good, cold = good, inviscid = good;
    wide.nx = BENARD_NX + 1;
    flat.length = 0.0;
    cold.rayleigh = -1.0;
    inviscid.prandtl = 0.0;
    CHECK(benard_init(cell, &wide) == -1, "too many columns accepted");
    CHECK(benard_init(cell, &flat) == -1, "zero length accepted");
    CHECK(benard_init(cell, &cold) == -1, "negative Rayleigh number accepted");
    CHECK(benard_init(cell, &inviscid) == -1, "zero Prandtl number accepted");
    CHECK(benard_init(cell, &good) == 0, "valid layer refused");
    CHECK(benard_step(cell, 0.0) == -1, "zero time step accepted");
    CHECK(benard_step(cell, -1e-3) == -1, "negative time step accepted");
    free(cell);
}

int main(void)
{
    test_rigid_walls_onset_at_1708();
    test_free_walls_follow_the_exact_curve();
    test_rolls_grow_at_the_linear_rate();
    test_rolls_appear_past_1708_between_rigid_walls();
    test_convection_carries_extra_heat();
    test_rejects_bad_input();
    if (failures) {
        printf("%d failure(s)\n", failures);
        return 1;
    }
    printf("benard: all tests passed\n");
    return 0;
}
