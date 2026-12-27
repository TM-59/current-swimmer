#include "waves.h"

#include <math.h>
#include <string.h>

static const double turn = 6.283185307179586476925;

static int positive(double x) { return x > 0.0 && isfinite(x); }

/* Vertical speed of the surface for a potential of height 1 whose second difference along the
 * channel is -bend: the water column is cut into layers and the balance of each cell is followed
 * from the bottom, keeping the ratio of the potentials of neighbouring levels. */
typedef struct {
    double bend, depth;
} Column;

static double surface_speed(Column column)
{
    double dz = column.depth / WAVES_LAYERS, s = column.bend * dz * dz;
    /* below / here, starting with the bottom cell, which is half as high and closed below */
    double ratio = 1.0 / (1.0 + 0.5 * s);
    for (int level = 1; level < WAVES_LAYERS; level++) {
        ratio = 1.0 / (2.0 + s - ratio);
    }
    return (1.0 - ratio + 0.5 * s) / dz;
}

int waves_init(Waves *w, WavesWater water)
{
    if (water.nodes < 8 || water.nodes > WAVES_NODES || !positive(water.length) ||
        !positive(water.depth) || !positive(water.gravity)) {
        return -1;
    }
    memset(w, 0, sizeof *w);
    int n = water.nodes;
    w->water = water;
    w->dx = water.length / n;
    double fastest = 0.0;
    for (int m = 0; m < n; m++) {
        double bend = 2.0 * (1.0 - cos(turn * m / n)) / (w->dx * w->dx);
        double speed = surface_speed((Column){bend, water.depth});
        fastest = fmax(fastest, speed);
        for (int j = 0; j < n; j++) {
            int phase = (int)((long)m * j % n);
            w->weight[j] += speed * cos(turn * phase / n) / n;
        }
    }
    w->dt = 0.8 / sqrt(water.gravity * fastest); /* the limit is 2 */
    return 0;
}

/* The vertical speed of the surface at node j. The weights add up to 0, so only differences of the
 * potential count; written that way an even potential moves nothing, whatever its size. */
static double rise(const Waves *w, int j)
{
    int n = w->water.nodes;
    double sum = 0.0;
    for (int i = 0; i < n; i++) {
        int away = i - j;
        sum += w->weight[away < 0 ? away + n : away] * (w->potential[i] - w->potential[j]);
    }
    return sum;
}

void waves_step(Waves *w)
{
    int n = w->water.nodes;
    for (int j = 0; j < n; j++) {
        w->potential[j] -= w->dt * w->water.gravity * w->height[j];
    }
    for (int j = 0; j < n; j++) {
        w->height[j] += w->dt * rise(w, j);
    }
    w->time += w->dt;
}

double waves_energy(const Waves *w)
{
    double sum = 0.0;
    for (int j = 0; j < w->water.nodes; j++) {
        /* The potential at the time of the height is half a step further on. */
        double height = w->height[j];
        sum += 0.5 * w->water.gravity * height * height + 0.5 * w->potential[j] * rise(w, j) -
               0.5 * w->dt * w->water.gravity * height * rise(w, j);
    }
    return sum * w->dx;
}

double waves_mode(const Waves *w, int number)
{
    int n = w->water.nodes;
    double sum = 0.0;
    for (int j = 0; j < n; j++) {
        sum += 2.0 / n * w->height[j] * cos(turn * number * j / n);
    }
    return sum;
}

double waves_speed(const WavesWater *water, int number)
{
    double k = turn * number / water->length;
    return sqrt(water->gravity / k * tanh(k * water->depth));
}
