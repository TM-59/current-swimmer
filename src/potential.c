#include "potential.h"

#include <math.h>
#include <string.h>

static const double pi = 3.14159265358979323846;

/* A panel as seen from one place: its direction and the velocity a unit source on it causes there.
 */
typedef struct {
    double tx, ty, length;
} Panel;

static Panel panel_of(const PotentialFlow *flow, int i)
{
    double dx = flow->x[i + 1] - flow->x[i], dy = flow->y[i + 1] - flow->y[i];
    double length = hypot(dx, dy);
    return (Panel){dx / length, dy / length, length};
}

static void push(const PotentialFlow *flow, int i, const double at[2], double v[2])
{
    Panel p = panel_of(flow, i);
    double rx = at[0] - flow->x[i], ry = at[1] - flow->y[i];
    /* along the panel and to its right, which is outwards */
    double s = rx * p.tx + ry * p.ty, n = rx * p.ty - ry * p.tx, e = s - p.length;
    double along = 0.25 / pi * log((s * s + n * n) / (e * e + n * n));
    double out = 0.5 / pi * (atan2(n, e) - atan2(n, s));
    v[0] = along * p.tx + out * p.ty;
    v[1] = along * p.ty - out * p.tx;
}

static void middle(const PotentialFlow *flow, int i, double at[2])
{
    at[0] = 0.5 * (flow->x[i] + flow->x[i + 1]);
    at[1] = 0.5 * (flow->y[i] + flow->y[i + 1]);
}

/* Gaussian elimination with row exchange; the answer replaces b. Returns -1 for a singular matrix.
 */
static int eliminate(double a[][POTENTIAL_PANELS], double *b, int n)
{
    for (int c = 0; c < n; c++) {
        int best = c;
        for (int r = c + 1; r < n; r++) {
            best = fabs(a[r][c]) > fabs(a[best][c]) ? r : best;
        }
        if (!(fabs(a[best][c]) > 1e-14)) {
            return -1;
        }
        for (int k = 0; k < n; k++) {
            double keep = a[c][k];
            a[c][k] = a[best][k];
            a[best][k] = keep;
        }
        double keep = b[c];
        b[c] = b[best];
        b[best] = keep;
        for (int r = c + 1; r < n; r++) {
            double share = a[r][c] / a[c][c];
            for (int k = c; k < n; k++) {
                a[r][k] -= share * a[c][k];
            }
            b[r] -= share * b[c];
        }
    }
    for (int r = n - 1; r >= 0; r--) {
        for (int k = r + 1; k < n; k++) {
            b[r] -= a[r][k] * b[k];
        }
        b[r] /= a[r][r];
    }
    return 0;
}

int potential_solve(PotentialFlow *flow, PotentialBody body)
{
    static double a[POTENTIAL_PANELS][POTENTIAL_PANELS];
    if (body.panels < 8 || body.panels > POTENTIAL_PANELS || !(body.thickness > 0.0) ||
        !(body.thickness <= 4.0) || !(fabs(body.egg) <= 0.3)) {
        return -1;
    }
    memset(flow, 0, sizeof *flow);
    flow->body = body;
    int n = body.panels;
    for (int i = 0; i <= n; i++) {
        double t = 2.0 * pi * (i % n) / n;
        flow->x[i] = cos(t) + 0.5 * body.egg * (cos(2.0 * t) - 1.0);
        flow->y[i] = body.thickness * sin(t);
    }
    /* No flow through the middle of any panel; a panel pushes half its strength out of its own
     * middle. */
    for (int i = 0; i < n; i++) {
        double at[2], v[2];
        Panel p = panel_of(flow, i);
        middle(flow, i, at);
        for (int j = 0; j < n; j++) {
            push(flow, j, at, v);
            a[i][j] = i == j ? 0.5 : v[0] * p.ty - v[1] * p.tx;
        }
        flow->strength[i] = -p.ty;
    }
    if (eliminate(a, flow->strength, n) != 0) {
        return -1;
    }
    for (int i = 0; i < n; i++) {
        double at[2], v[2];
        Panel p = panel_of(flow, i);
        middle(flow, i, at);
        potential_velocity(flow, at, v);
        double speed = v[0] * p.tx + v[1] * p.ty;
        flow->cp[i] = 1.0 - speed * speed;
    }
    return 0;
}

void potential_velocity(const PotentialFlow *flow, const double at[2], double velocity[2])
{
    velocity[0] = 1.0;
    velocity[1] = 0.0;
    for (int j = 0; j < flow->body.panels; j++) {
        double v[2];
        push(flow, j, at, v);
        velocity[0] += flow->strength[j] * v[0];
        velocity[1] += flow->strength[j] * v[1];
    }
}

double potential_angle(const PotentialFlow *flow, int panel)
{
    double at[2];
    middle(flow, panel, at);
    return atan2(at[1], at[0]);
}

double potential_drag(const PotentialFlow *flow)
{
    double sum = 0.0;
    for (int i = 0; i < flow->body.panels; i++) {
        /* The pressure pushes inwards; the outward normal has the x share dy / length. */
        sum -= flow->cp[i] * (flow->y[i + 1] - flow->y[i]);
    }
    return sum / (2.0 * flow->body.thickness);
}
