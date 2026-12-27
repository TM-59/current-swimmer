/* Water waves (handbook S34) against the dispersion relation. Expectations and tolerances are fixed
 * before the model is written; every comparison is written so that NaN fails. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include "../src/waves.h"

static int failures;
#define CHECK(condition)                                                                           \
    do {                                                                                           \
        if (!(condition)) {                                                                        \
            (void)printf("FAIL line %d: %s\n", __LINE__, #condition);                              \
            failures++;                                                                            \
        }                                                                                          \
    } while (0)

static const double turn = 6.283185307179586476925;
static const double gravity = 9.81;

/* Phase speed of a wave with `number` crests on a ring of length 2 pi number (so k = 1), measured
 * from ten zero crossings of its standing wave. */
static double measured_speed(double depth, int number)
{
    static Waves w;
    CHECK(waves_init(&w, (WavesWater){turn * number, depth, gravity, 256}) == 0);
    for (int j = 0; j < w.water.nodes; j++) {
        w.height[j] = 0.01 * cos(j * w.dx);
    }
    /* Released at rest: the potential is 0 at the time 0, so half a step before it is +g h dt / 2.
     */
    for (int j = 0; j < w.water.nodes; j++) {
        w.potential[j] = 0.5 * w.dt * gravity * w.height[j];
    }
    double last = waves_mode(&w, number), crossing = 0.0;
    int crossings = 0;
    for (int step = 0; step < 100000 && crossings < 10; step++) {
        waves_step(&w);
        double now = waves_mode(&w, number);
        if (now * last < 0.0) {
            crossings++;
            crossing = w.time - w.dt * now / (now - last);
        }
        last = now;
    }
    CHECK(crossings == 10);
    return (10.0 - 0.5) * 0.5 * turn / crossing; /* omega / k with k = 1 */
}

static void test_phase_speed(void)
{
    const double depths[] = {0.1, 0.3, 1.0, 3.0, 6.0};
    for (int i = 0; i < 5; i++) {
        double speed = measured_speed(depths[i], 4);
        double want = sqrt(gravity * tanh(depths[i]));
        WavesWater water = {4.0 * turn, depths[i], gravity, 256};
        (void)printf("kd = %.1f: speed %.5f, relation %.5f\n", depths[i], speed, want);
        CHECK(fabs(speed / want - 1.0) <= 0.01);
        CHECK(fabs(waves_speed(&water, 4) / want - 1.0) <= 1e-12);
    }
}

static void test_limits(void)
{
    CHECK(fabs(measured_speed(0.1, 4) / sqrt(gravity * 0.1) - 1.0) <= 0.01);
    CHECK(fabs(measured_speed(6.0, 4) / sqrt(gravity) - 1.0) <= 0.01);
}

static void test_long_waves_lead(void)
{
    const double depths[] = {0.5, 1.0, 2.0, 5.0};
    int faster = 0;
    for (int i = 0; i < 4; i++) {
        /* k = 1 against k = 1/4: the same channel measured in units of the longer wave. */
        double small = measured_speed(depths[i], 4);
        double large = 2.0 * measured_speed(0.25 * depths[i], 4);
        faster += large > small;
    }
    CHECK(faster == 4);
}

static double splash(double x) { return 0.05 * exp(-0.5 * x * x / 0.09); }

static void test_nothing_overtakes(void)
{
    static Waves w;
    CHECK(waves_init(&w, (WavesWater){40.0, 1.0, gravity, 512}) == 0);
    for (int j = 0; j < w.water.nodes; j++) {
        w.height[j] = splash(j * w.dx - 20.0);
    }
    const double front = sqrt(gravity);
    double worst = 0.0;
    int looked = 0;
    while (w.time < 3.0) {
        waves_step(&w);
        for (int j = 0; j < w.water.nodes; j++) {
            /* The splash is five widths of 0.3 wide on each side, and the front itself spreads like
             * an Airy function of the width (c d^2 t / 2)^(1/3). */
            double soft = 1.5 + 3.0 * cbrt(0.5 * front * w.time);
            if (fabs(j * w.dx - 20.0) > front * w.time + soft) {
                worst = fmax(worst, fabs(w.height[j]));
                looked++;
            }
        }
        if (!(w.dt > 0.0)) {
            break;
        }
    }
    (void)printf("ahead of sqrt(g d) t: %.2g of the splash\n", worst / 0.05);
    CHECK(looked > 0 && worst <= 0.01 * 0.05);
}

static void test_conservation(void)
{
    static Waves w;
    CHECK(waves_init(&w, (WavesWater){40.0, 1.0, gravity, 256}) == 0);
    double volume = 0.0, after = 0.0;
    for (int j = 0; j < w.water.nodes; j++) {
        w.height[j] = splash(j * w.dx - 20.0);
        volume += w.height[j] * w.dx;
    }
    waves_step(&w);
    double energy = waves_energy(&w), worst = 0.0;
    for (int step = 0; step < 2000; step++) {
        waves_step(&w);
        double drift = fabs(waves_energy(&w) / energy - 1.0);
        worst = drift <= worst ? worst : drift;
    }
    for (int j = 0; j < w.water.nodes; j++) {
        after += w.height[j] * w.dx;
    }
    (void)printf("energy held within %.2g, volume within %.2g\n", worst, fabs(after - volume));
    CHECK(energy > 0.0 && worst <= 0.01);
    CHECK(fabs(after - volume) <= 1e-12);
}

static void test_invalid_waters(void)
{
    static Waves w;
    /* A refusal counts only when good water is accepted. */
    int accepted = waves_init(&w, (WavesWater){10.0, 1.0, gravity, 64}) == 0;
    CHECK(accepted && waves_init(&w, (WavesWater){10.0, 1.0, gravity, 4}) == -1);
    CHECK(accepted && waves_init(&w, (WavesWater){10.0, 1.0, gravity, WAVES_NODES + 1}) == -1);
    CHECK(accepted && waves_init(&w, (WavesWater){10.0, 0.0, gravity, 64}) == -1);
    CHECK(accepted && waves_init(&w, (WavesWater){NAN, 1.0, gravity, 64}) == -1);
}

int main(void)
{
    test_phase_speed();
    test_limits();
    test_long_waves_lead();
    test_nothing_overtakes();
    test_conservation();
    test_invalid_waters();
    (void)printf("waves: %d failure(s)\n", failures);
    return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
