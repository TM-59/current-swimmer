/* Hagen-Poiseuille flow (handbook S27): src/pipe.c against u(r) = G (R^2 - r^2) / (4 mu) and
 * Q = pi G R^4 / (8 mu). Every comparison is written so that NaN fails, and each check counts the
 * comparisons it made so a loop that silently runs zero times fails too. */
#include <math.h>
#include <stdio.h>

#include "../src/pipe.h"

#define PI 3.14159265358979323846
#define RINGS 32
#define TOL 0.02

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

/* True when got is within tol of want relative to scale; false for NaN in any argument. */
static int near(double got, double want, double scale, double tol)
{
    return fabs(got - want) <= tol * fabs(scale);
}

static double theory_speed(PipeSpec s, double r)
{
    return s.gradient * (s.radius * s.radius - r * r) / (4.0 * s.visc);
}

static double theory_flow(PipeSpec s)
{
    return PI * s.gradient * pow(s.radius, 4.0) / (8.0 * s.visc);
}

static double solved_flow(PipeSpec s)
{
    double u[RINGS];
    if (pipe_solve(s, u) != 0) {
        return NAN;
    }
    return pipe_flow_rate(s, u);
}

static void test_parabolic_profile(void)
{
    PipeSpec s = {RINGS, 1.0, 1.0, 1.0};
    double u[RINGS];
    CHECK(pipe_solve(s, u) == 0, "pipe_solve refused a valid spec");
    double umax = theory_speed(s, 0.0);
    int compared = 0;
    for (int i = 0; i < RINGS; i++) {
        double r = ((double)i + 0.5) * s.radius / RINGS;
        double want = theory_speed(s, r);
        CHECK(near(u[i], want, umax, TOL), "ring %d: u = %g, theory %g (u_max %g)", i, u[i], want,
              umax);
        compared++;
    }
    CHECK(compared >= RINGS, "compared %d rings, need at least %d", compared, RINGS);
}

static void test_flow_rate_fourth_power(void)
{
    const double radii[] = {0.25, 0.5, 0.75, 1.0, 1.5, 2.0};
    const int count = (int)(sizeof radii / sizeof radii[0]);
    double q0 = solved_flow((PipeSpec){RINGS, 1.0, 1.0, 1.0});
    int compared = 0;
    for (int k = 0; k < count; k++) {
        PipeSpec s = {RINGS, radii[k], 1.0, 1.0};
        double q = solved_flow(s);
        double want = theory_flow(s);
        CHECK(near(q, want, want, TOL), "R = %g: Q = %g, theory %g", radii[k], q, want);
        double ratio = q / q0, fourth = pow(radii[k], 4.0);
        CHECK(near(ratio, fourth, fourth, TOL), "R = %g: Q/Q0 = %g, (R/R0)^4 = %g", radii[k],
              ratio, fourth);
        compared++;
    }
    CHECK(compared >= 6, "compared %d radii, need at least 6", compared);
}

static void test_flow_rate_linear_in_drive(void)
{
    double q = solved_flow((PipeSpec){RINGS, 1.0, 1.0, 1.0});
    double q_drive = solved_flow((PipeSpec){RINGS, 1.0, 1.0, 2.0});
    double q_thick = solved_flow((PipeSpec){RINGS, 1.0, 2.0, 1.0});
    CHECK(near(q_drive / q, 2.0, 2.0, TOL), "doubling G: Q ratio %g, theory 2", q_drive / q);
    CHECK(near(q_thick / q, 0.5, 0.5, TOL), "doubling mu: Q ratio %g, theory 0.5", q_thick / q);
}

static void test_rejects_bad_spec(void)
{
    double u[RINGS];
    CHECK(pipe_solve((PipeSpec){1, 1.0, 1.0, 1.0}, u) == -1, "one ring was accepted");
    CHECK(pipe_solve((PipeSpec){RINGS, 0.0, 1.0, 1.0}, u) == -1, "zero radius was accepted");
    CHECK(pipe_solve((PipeSpec){RINGS, 1.0, -1.0, 1.0}, u) == -1, "negative mu was accepted");
}

int main(void)
{
    test_parabolic_profile();
    test_flow_rate_fourth_power();
    test_flow_rate_linear_in_drive();
    test_rejects_bad_spec();
    if (failures) {
        printf("%d failure(s)\n", failures);
        return 1;
    }
    printf("pipe: all tests passed\n");
    return 0;
}
