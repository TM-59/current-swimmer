#ifndef POTENTIAL_H
#define POTENTIAL_H

/* Flow of a perfect fluid with the speed 1 in the direction of x round a closed body (handbook
 * S35). */
enum { POTENTIAL_PANELS = 256 };

/* The outline x = cos t + egg (cos 2t - 1) / 2, y = thickness sin t: a circle for thickness 1 and
 * egg 0. */
typedef struct {
    int panels; /* 8 to POTENTIAL_PANELS */
    double thickness, egg;
} PotentialBody;

typedef struct {
    PotentialBody body;
    double x[POTENTIAL_PANELS + 1], y[POTENTIAL_PANELS + 1]; /* corners, counterclockwise */
    double strength[POTENTIAL_PANELS];                       /* source per length of each panel */
    double cp[POTENTIAL_PANELS]; /* pressure coefficient at the middle of each panel */
} PotentialFlow;

/* Returns 0, or -1 for a number of panels out of range, a thickness outside (0, 4] or an egg
 * outside
 * [-0.3, 0.3]. */
int potential_solve(PotentialFlow *flow, PotentialBody body);

/* Velocity at a place outside the body. */
void potential_velocity(const PotentialFlow *flow, const double at[2], double velocity[2]);

/* Angle of the middle of a panel, 0 at the rear and pi at the front. */
double potential_angle(const PotentialFlow *flow, int panel);

/* Drag of the pressures over the panels, per height of the body. */
double potential_drag(const PotentialFlow *flow);

#endif
