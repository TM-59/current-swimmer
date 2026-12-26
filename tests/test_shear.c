/* Kelvin-Helmholtz instability (handbook S32): src/shear.c against the fastest-growing wave of
 * the tanh shear layer (0.1897 U / delta at k delta = 0.4446, Michalke 1964), the vortex-sheet
 * limit sigma = k U for long waves, the end of the unstable band at k delta = 1, and the early
 * growth of a wave in the time-stepping model against Rayleigh's equation.
 * Every comparison is written so that NaN fails, and each check counts the comparisons it made
 * so a loop that silently runs zero times fails too. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include "../src/shear.h"

#define PI 3.14159265358979323846
#define STEPS 2000
#define PEAK_RATE 0.1897 /* Michalke (1964): 0.0949 in units of the full velocity difference */
#define PEAK_K 0.4446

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

static void test_rayleigh_peak_matches_michalke(void)
{
    ShearPeak peak = {NAN, NAN};
    CHECK(shear_fastest(STEPS, &peak) == 0, "valid search refused");
    CHECK(within(peak.rate, PEAK_RATE, 1e-3), "fastest wave grows at %g, not 0.1897", peak.rate);
    CHECK(within(peak.wavenumber, PEAK_K, 2e-3), "fastest wave at k = %g, not 0.4446",
          peak.wavenumber);
    double at = shear_rayleigh(PEAK_K, STEPS);
    CHECK(within(at, PEAK_RATE, 1e-3), "rate at k = 0.4446 is %g, not 0.1897", at);
    CHECK(at <= peak.rate, "rate at 0.4446 (%g) above the maximum (%g)", at, peak.rate);
}

static void test_long_waves_follow_the_vortex_sheet(void)
{
    /* sigma / (k U) is 1 for the vortex sheet; the tanh layer approaches it as the wave gets long
     * and falls away steadily as the wave gets shorter. */
    CHECK(within(shear_rayleigh(0.002, STEPS), 0.002, 0.01), "k = 0.002: rate %g, not k U",
          shear_rayleigh(0.002, STEPS));
    CHECK(within(shear_rayleigh(0.01, STEPS), 0.01, 0.03), "k = 0.01: rate %g, not k U",
          shear_rayleigh(0.01, STEPS));
    const double waves[] = {0.002, 0.01, 0.05, 0.1, 0.2, 0.4, 0.6, 0.8, 0.9};
    int compared = 0;
    double before = 1.0;
    for (int i = 0; i < 9; i++) {
        double ratio = shear_rayleigh(waves[i], STEPS) / waves[i];
        CHECK(ratio < before, "k = %g: sigma / k = %g, not below %g", waves[i], ratio, before);
        CHECK(ratio > 0.0, "k = %g: no growth", waves[i]);
        before = ratio;
        compared++;
    }
    CHECK(compared >= 8, "only %d wavenumbers compared", compared);
}

static void test_short_waves_do_not_grow(void)
{
    double near = shear_rayleigh(0.99, STEPS);
    CHECK(near > 0.0 && near < 0.01, "k = 0.99: rate %g, not just above 0", near);
    CHECK(shear_rayleigh(1.0, STEPS) == 0.0, "k = 1 grows");
    CHECK(shear_rayleigh(1.5, STEPS) == 0.0, "k = 1.5 grows");
}

/* Growth rate of one wave in the time-stepping model: half the rate of its energy between t = 12
 * and t = 24, from a displacement of 1e-5, without viscosity. NaN when anything fails. */
static double growth(double k)
{
    ShearFlow *flow = malloc(sizeof *flow);
    const ShearSpec spec = {24, 96, 2.0 * PI / k, 16.0, 0.0};
    if (!flow || shear_init(flow, &spec) != 0) {
        free(flow);
        return NAN;
    }
    shear_seed(flow, 1e-5);
    double start = NAN, since = NAN;
    while (flow->time < 24.0) {
        if (isnan(start) && flow->time >= 12.0) {
            start = shear_wave_energy(flow);
            since = flow->time;
        }
        if (shear_step(flow, shear_dt(flow)) != 0) {
            free(flow);
            return NAN;
        }
    }
    double rate = 0.5 * log(shear_wave_energy(flow) / start) / (flow->time - since);
    free(flow);
    return rate;
}

static void test_early_growth_matches_linear_theory(void)
{
    const double waves[] = {0.3, PEAK_K, 0.6};
    double rates[3] = {NAN, NAN, NAN};
    int compared = 0;
    for (int i = 0; i < 3; i++) {
        double want = shear_rayleigh(waves[i], STEPS);
        rates[i] = growth(waves[i]);
        CHECK(within(rates[i], want, 0.05), "k = %g: growth rate %g, Rayleigh's equation %g",
              waves[i], rates[i], want);
        compared++;
    }
    CHECK(compared >= 3, "only %d growth rates compared", compared);
    CHECK(rates[1] > rates[0] && rates[1] > rates[2], "k = 0.4446 is not the fastest of three");
    double shorter = growth(1.2);
    CHECK(shorter < 0.01, "k = 1.2 grows at %g", shorter);
}

static void test_layer_rolls_up(void)
{
    ShearFlow *flow = malloc(sizeof *flow);
    const ShearSpec spec = {32, 64, 2.0 * PI / PEAK_K, 16.0, 0.002};
    CHECK(flow != NULL && shear_init(flow, &spec) == 0, "valid channel refused");
    if (!flow || flow->spec.nx != 32) {
        free(flow);
        return;
    }
    CHECK(within(shear_circulation(flow), 2.0, 1e-6), "circulation %g at the start, not 2 U",
          shear_circulation(flow));
    shear_seed(flow, 0.05);
    double energy[7] = {NAN, NAN, NAN, NAN, NAN, NAN, NAN};
    for (int mark = 1; mark <= 6; mark++) {
        while (flow->time < 10.0 * mark) {
            if (shear_step(flow, shear_dt(flow)) != 0) {
                break;
            }
        }
        energy[mark] = shear_wave_energy(flow);
    }
    CHECK(energy[3] > 20.0 * energy[1], "wave energy rose only %g times from t = 10 to 30",
          energy[3] / energy[1]);
    int compared = 0;
    for (int mark = 4; mark <= 6; mark++) {
        CHECK(energy[mark] > energy[3] / 3.0 && energy[mark] < 1.5 * energy[3],
              "t = %d: wave energy %g, not saturated near %g", 10 * mark, energy[mark], energy[3]);
        compared++;
    }
    CHECK(compared >= 3, "only %d times compared", compared);
    /* The billow rearranges the vorticity; it cannot change the difference between the streams. */
    CHECK(within(shear_circulation(flow), 2.0, 1e-6), "circulation %g after the roll-up, not 2 U",
          shear_circulation(flow));
    free(flow);
}

static void test_rejects_bad_input(void)
{
    ShearPeak peak;
    CHECK(isnan(shear_rayleigh(0.0, STEPS)), "zero wavenumber accepted");
    CHECK(isnan(shear_rayleigh(0.5, 8)), "eight steps accepted");
    CHECK(shear_fastest(8, &peak) == -1, "eight steps accepted for the search");
    ShearFlow *flow = malloc(sizeof *flow);
    CHECK(flow != NULL, "no memory");
    if (!flow) {
        return;
    }
    const ShearSpec good = {16, 32, 14.0, 16.0, 0.0};
    ShearSpec wide = good, flat = good, thin = good, sticky = good;
    wide.nx = SHEAR_NX + 1;
    flat.length = 0.0;
    thin.height = 0.0;
    sticky.viscosity = -1.0;
    CHECK(shear_init(flow, &wide) == -1, "too many columns accepted");
    CHECK(shear_init(flow, &flat) == -1, "zero length accepted");
    CHECK(shear_init(flow, &thin) == -1, "zero height accepted");
    CHECK(shear_init(flow, &sticky) == -1, "negative viscosity accepted");
    CHECK(shear_init(flow, &good) == 0, "valid channel refused");
    CHECK(shear_step(flow, 0.0) == -1, "zero time step accepted");
    CHECK(shear_step(flow, -0.1) == -1, "negative time step accepted");
    free(flow);
}

int main(void)
{
    test_rayleigh_peak_matches_michalke();
    test_long_waves_follow_the_vortex_sheet();
    test_short_waves_do_not_grow();
    test_early_growth_matches_linear_theory();
    test_layer_rolls_up();
    test_rejects_bad_input();
    if (failures) {
        printf("%d failure(s)\n", failures);
        return 1;
    }
    printf("shear: all tests passed\n");
    return 0;
}
