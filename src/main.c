
#include <math.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>

#include "benard.h"
#include "darcy.h"
#include "fluid.h"
#include "gif.h"
#include "pipe.h"
#include "potential.h"
#include "render.h"
#include "shear.h"
#include "stokes.h"
#include "svg.h"
#include "swimmer.h"
#include "venturi.h"
#include "wake.h"
#include "waves.h"

#define GRID 48
#define VISC 0.0004f
#define DT 0.02f

static volatile sig_atomic_t stop_flag;
static struct termios saved_tty;
static int tty_saved;

static void restore_tty(void)
{
    if (tty_saved) {
        tcsetattr(STDIN_FILENO, TCSANOW, &saved_tty);
        (void)fputs("\x1b[0m\x1b[?25h\n", stdout);
        (void)fflush(stdout);
        tty_saved = 0;
    }
}

static void on_signal(int sig)
{
    (void)sig;
    stop_flag = 1;
}

/* Deterministic route used by --headless and --snapshot: beat the tail, coast, and trace two
 * opposite loops. */
static void scripted(float t, Controls *c)
{
    float phase = fmodf(t, 2.4f);
    c->stroke = phase < 0.5f;
    c->turn = t < 7.0f ? 0.5f : -0.5f;
}

typedef struct {
    float *t, *speed, *energy, *vort, *re, *x, *y;
    int count;
} Log;

/* Frees the logged columns and the water of run_headless. */
static void release(Fluid *f, float **const *cols, size_t n)
{
    for (size_t i = 0; i < n; i++) {
        free(*cols[i]);
        *cols[i] = NULL;
    }
    fluid_free(f);
}

static int run_headless(const char *dir)
{
    int steps = (int)(18.0f / DT);
    Fluid f;
    Swimmer s;
    Log log = {0};
    if (fluid_init(&f, (FluidSpec){GRID, VISC})) {
        return 1;
    }
    swimmer_init(&s, (Vec2f){0.3f, 0.5f}, 0.0f);
    float **cols[] = {&log.t, &log.speed, &log.energy, &log.vort, &log.re, &log.x, &log.y};
    for (size_t i = 0; i < sizeof cols / sizeof *cols; i++) {
        *cols[i] = calloc((size_t)steps, sizeof(float));
        if (!*cols[i]) {
            release(&f, cols, sizeof cols / sizeof *cols);
            return 1;
        }
    }

    char path[512];
    (void)snprintf(path, sizeof path, "%s/run.csv", dir);
    FILE *csv = fopen(path, "w");
    if (!csv) {
        (void)fprintf(stderr, "cannot write %s\n", path);
        release(&f, cols, sizeof cols / sizeof *cols);
        return 1;
    }
    (void)fputs("t,x,y,speed,thrust,drag,fluid_energy,max_vorticity,reynolds\n", csv);

    for (int k = 0; k < steps; k++) {
        Controls c;
        float t = (float)k * DT;
        scripted(t, &c);
        swimmer_step(&s, &f, &c, DT);
        fluid_step(&f, DT);
        float speed = swimmer_speed(&s);
        float re = reynolds_number(speed, 2.0f * s.radius, f.visc);
        log.t[k] = t;
        log.speed[k] = speed;
        log.energy[k] = fluid_kinetic_energy(&f);
        log.vort[k] = fluid_max_abs_vorticity(&f);
        log.re[k] = re;
        log.x[k] = s.x;
        log.y[k] = s.y;
        (void)fprintf(csv, "%.2f,%.4f,%.4f,%.5f,%.5f,%.5f,%.6g,%.4f,%.2f\n", t, s.x, s.y, speed,
                      s.thrust, s.drag, log.energy[k], log.vort[k], re);
    }
    if (fclose(csv) != 0) {
        release(&f, cols, sizeof cols / sizeof *cols);
        return 1;
    }
    log.count = steps;

    struct {
        const char *file, *title, *ylabel, *name, *color;
        const float *y;
    } plots[] = {
        {"speed.svg", "Swimmer speed", "speed [domain/s]", "speed", "#1f77b4", log.speed},
        {"vorticity.svg", "Peak vorticity in the wake", "max |vorticity| [1/s]", "max |w|",
         "#d62728", log.vort},
        {"reynolds.svg", "Reynolds number of the swimmer", "Re = U * 2r / nu", "Re", "#2ca02c",
         log.re},
        {"energy.svg", "Kinetic energy of the water", "energy per cell", "fluid energy", "#9467bd",
         log.energy},
    };
    for (size_t i = 0; i < sizeof plots / sizeof *plots; i++) {
        (void)snprintf(path, sizeof path, "%s/%s", dir, plots[i].file);
        Series one = {plots[i].name, plots[i].y, plots[i].color};
        if (svg_plot(path, &(Chart){plots[i].title, "time [s]", plots[i].ylabel}, log.t, steps,
                     &one, 1)) {
            release(&f, cols, sizeof cols / sizeof *cols);
            return 1;
        }
    }
    (void)snprintf(path, sizeof path, "%s/track.svg", dir);
    Series track = {"path", log.y, "#ff7f0e"};
    if (svg_plot(path, &(Chart){"Swimmer track (top view)", "x", "y"}, log.x, steps, &track, 1)) {
        release(&f, cols, sizeof cols / sizeof *cols);
        return 1;
    }

    (void)snprintf(path, sizeof path, "%s/wake.svg", dir);
    if (render_field_svg(&f, &s, path)) {
        release(&f, cols, sizeof cols / sizeof *cols);
        return 1;
    }

    float peak = 0.0f;
    for (int k = 0; k < steps; k++) {
        if (log.speed[k] > peak) {
            peak = log.speed[k];
        }
    }
    printf("steps=%d peak_speed=%.3f peak_re=%.0f final_energy=%.3g max_div=%.3g\n", steps, peak,
           reynolds_number(peak, 2.0f * s.radius, f.visc), log.energy[steps - 1],
           fluid_max_divergence(&f));
    release(&f, cols, sizeof cols / sizeof *cols);
    return 0;
}

static int run_snapshot(void)
{
    Fluid f;
    Swimmer s;
    if (fluid_init(&f, (FluidSpec){GRID, VISC})) {
        return 1;
    }
    swimmer_init(&s, (Vec2f){0.3f, 0.5f}, 0.0f);
    for (int k = 0; k < (int)(6.0f / DT); k++) {
        Controls c;
        scripted((float)k * DT, &c);
        swimmer_step(&s, &f, &c, DT);
        fluid_step(&f, DT);
    }
    size_t cap = (size_t)GRID * (size_t)GRID * 48u;
    char *buf = malloc(cap);
    if (!buf) {
        return 1;
    }
    size_t used = render_frame(&f, &s, buf, cap);
    (void)fwrite(buf, 1, used, stdout);
    free(buf);
    fluid_free(&f);
    return used ? 0 : 1;
}

/* Palette: 0 still water, 1..6 clockwise (blue), 7..12 counter-clockwise (red), 13 body, 14 nose.
 */
static int vorticity_index(float w, float ref)
{
    float t = tanhf(w / ref);
    int level = (int)(fabsf(t) * 6.0f + 0.5f);
    if (level > 6) {
        level = 6;
    }
    return level == 0 ? 0 : (t < 0.0f ? level : 6 + level);
}

/* Pixels of one frame: n x n cells, `scale` pixels per cell, row 0 of the fluid at the bottom. */
static void paint_frame(const Fluid *f, const Swimmer *s, int scale, unsigned char *px)
{
    int n = f->n, size = n * scale;
    float ref = fluid_max_abs_vorticity(f);
    if (ref < 1.0f) {
        ref = 1.0f;
    }
    ref *= 0.5f;
    for (int j = 0; j < n; j++) {
        for (int i = 0; i < n; i++) {
            unsigned char c =
                (unsigned char)vorticity_index(fluid_vorticity_at(f, i + 1, j + 1), ref);
            for (int dy = 0; dy < scale; dy++) {
                memset(px + (size_t)((n - 1 - j) * scale + dy) * (size_t)size +
                           (size_t)i * (size_t)scale,
                       c, (size_t)scale);
            }
        }
    }
    float bx = s->x * (float)size, by = (1.0f - s->y) * (float)size, rad = s->radius * (float)size;
    float nx = bx + cosf(s->heading) * (rad + (float)scale),
          ny = by - sinf(s->heading) * (rad + (float)scale);
    for (int y = 0; y < size; y++) {
        for (int x = 0; x < size; x++) {
            float dx = (float)x + 0.5f - bx, dy = (float)y + 0.5f - by;
            float ex = (float)x + 0.5f - nx, ey = (float)y + 0.5f - ny;
            if (dx * dx + dy * dy <= rad * rad) {
                px[y * size + x] = 13;
            } else if (ex * ex + ey * ey <= (float)(scale * scale)) {
                px[y * size + x] = 14;
            }
        }
    }
}

/* Scripted swim (the --headless route) as an animated GIF of the vorticity field. */
static int run_gif(const char *path)
{
    enum { SCALE = 8, STRIDE = 9 };
    Fluid f;
    Swimmer s;
    if (fluid_init(&f, (FluidSpec){GRID, VISC})) {
        return 1;
    }
    swimmer_init(&s, (Vec2f){0.3f, 0.5f}, 0.0f);
    unsigned char pal[GIF_COLOURS][3] = {
        {12, 16, 30},    {30, 50, 100},   {40, 75, 150},   {55, 105, 195},  {80, 140, 230},
        {120, 175, 250}, {170, 210, 255}, {100, 40, 40},   {150, 50, 45},   {200, 70, 55},
        {235, 105, 60},  {250, 150, 85},  {255, 200, 130}, {245, 245, 245}, {255, 220, 40}};
    int size = GRID * SCALE;
    unsigned char *px = malloc((size_t)size * (size_t)size);
    Gif *g = px ? gif_open(path, size, size, pal, 6) : NULL;
    if (!g) {
        free(px);
        fluid_free(&f);
        return 1;
    }
    int steps = (int)(18.0f / DT), rc = 0;
    for (int k = 0; k <= steps && !rc; k++) {
        if (k % STRIDE == 0 || k == steps) {
            paint_frame(&f, &s, SCALE, px);
            rc = gif_frame(g, px, k == steps ? 250 : 0);
        }
        Controls c;
        scripted((float)k * DT, &c);
        swimmer_step(&s, &f, &c, DT);
        fluid_step(&f, DT);
    }
    if (gif_close(g)) {
        rc = 1;
    }
    printf("final position (%.3f, %.3f), speed %.3f\n", s.x, s.y, swimmer_speed(&s));
    free(px);
    fluid_free(&f);
    return rc;
}

static int run_interactive(void)
{
    if (!isatty(STDIN_FILENO)) {
        (void)fputs("interactive mode needs a terminal; try --snapshot or --headless\n", stderr);
        return 1;
    }
    tcgetattr(STDIN_FILENO, &saved_tty);
    tty_saved = 1;
    if (atexit(restore_tty) != 0) {
        restore_tty();
        return 1;
    }
    struct termios raw = saved_tty;
    raw.c_lflag &= ~((tcflag_t)ICANON | (tcflag_t)ECHO);
    raw.c_cc[VMIN] = 0;
    raw.c_cc[VTIME] = 0;
    tcsetattr(STDIN_FILENO, TCSANOW, &raw);
    if (signal(SIGINT, on_signal) == SIG_ERR || signal(SIGTERM, on_signal) == SIG_ERR) {
        return 1;
    }

    Fluid f;
    Swimmer s;
    if (fluid_init(&f, (FluidSpec){GRID, VISC})) {
        return 1;
    }
    swimmer_init(&s, (Vec2f){0.3f, 0.5f}, 0.0f);
    size_t cap = (size_t)GRID * (size_t)GRID * 48u;
    char *buf = malloc(cap);
    if (!buf) {
        return 1;
    }

    float stroke_left = 0.0f, turn_left = 0.0f, turn_dir = 0.0f, t = 0.0f;
    int paused = 0;
    (void)fputs("\x1b[2J\x1b[?25l", stdout);
    while (!stop_flag) {
        char key;
        while (read(STDIN_FILENO, &key, 1) == 1) {
            if (key == 'q') {
                stop_flag = 1;
            } else if (key == 'p') {
                paused = !paused;
            } else if (key == ' ' || key == 'w') {
                stroke_left = 0.2f;
            } else if (key == 'a') {
                turn_dir = 1.0f;
                turn_left = 0.2f;
            } else if (key == 'd') {
                turn_dir = -1.0f;
                turn_left = 0.2f;
            }
        }
        if (!paused) {
            Controls c = {turn_left > 0.0f ? turn_dir : 0.0f, stroke_left > 0.0f};
            swimmer_step(&s, &f, &c, DT);
            fluid_step(&f, DT);
            stroke_left -= DT;
            turn_left -= DT;
            t += DT;
        }
        size_t used = render_frame(&f, &s, buf, cap);
        (void)fputs("\x1b[H", stdout);
        (void)fwrite(buf, 1, used, stdout);
        printf("t=%5.1fs speed=%.2f Re=%4.0f  [space/w] stroke  [a/d] turn  [p] pause  [q] "
               "quit\x1b[K\n",
               t, swimmer_speed(&s), reynolds_number(swimmer_speed(&s), 2.0f * s.radius, f.visc));
        (void)fflush(stdout);
        struct timespec nap = {0, 20L * 1000L * 1000L};
        nanosleep(&nap, NULL);
    }
    free(buf);
    fluid_free(&f);
    return 0;
}

#define PIPE_RINGS 16
#define PIPE_BAR 48

/* One frame of the pipe view: the axial speed across the pipe as bars (top wall to bottom wall),
 * scaled by the centre speed of the widest pipe, and the flow rate against the (R/R0)^4 law. */
static void print_pipe(double radius, const char *eol)
{
    PipeSpec full = {PIPE_RINGS, 1.0, 1.0, 1.0}, now = {PIPE_RINGS, radius, 1.0, 1.0};
    double u0[PIPE_RINGS], u[PIPE_RINGS];
    if (pipe_solve(full, u0) != 0 || pipe_solve(now, u) != 0) {
        return;
    }
    double scale = u0[0];
    int rows = (int)lround(radius * PIPE_RINGS);
    for (int k = 0; k < PIPE_RINGS - rows; k++) {
        (void)fputs(eol, stdout);
    }
    printf("%.*s", PIPE_BAR + 2, "==================================================");
    (void)fputs(eol, stdout);
    for (int k = -rows; k < rows; k++) {
        double r = fabs(((double)k + 0.5) / PIPE_RINGS);
        int ring = (int)(r / radius * PIPE_RINGS);
        int len = (int)lround(PIPE_BAR * u[ring < PIPE_RINGS ? ring : PIPE_RINGS - 1] / scale);
        printf(" %.*s%s", len, "------------------------------------------------",
               len > 0 ? ">" : "");
        (void)fputs(eol, stdout);
    }
    printf("%.*s", PIPE_BAR + 2, "==================================================");
    (void)fputs(eol, stdout);
    for (int k = 0; k < PIPE_RINGS - rows; k++) {
        (void)fputs(eol, stdout);
    }
    double q = pipe_flow_rate(now, u) / pipe_flow_rate(full, u0);
    printf("R = %.2f R0   Q = %.4f Q0   (R/R0)^4 = %.4f", radius, q, pow(radius, 4.0));
    (void)fputs(eol, stdout);
}

/* Hagen-Poiseuille (handbook S27): squeeze the pipe and watch the flow fall with R^4. Without a
 * terminal it prints the full and the half-width pipe once. */
static int run_pipe(void)
{
    if (!isatty(STDIN_FILENO)) {
        print_pipe(1.0, "\n");
        print_pipe(0.5, "\n");
        return 0;
    }
    tcgetattr(STDIN_FILENO, &saved_tty);
    tty_saved = 1;
    if (atexit(restore_tty) != 0) {
        restore_tty();
        return 1;
    }
    struct termios raw = saved_tty;
    raw.c_lflag &= ~((tcflag_t)ICANON | (tcflag_t)ECHO);
    raw.c_cc[VMIN] = 0;
    raw.c_cc[VTIME] = 0;
    tcsetattr(STDIN_FILENO, TCSANOW, &raw);
    if (signal(SIGINT, on_signal) == SIG_ERR || signal(SIGTERM, on_signal) == SIG_ERR) {
        return 1;
    }
    int steps = 20; /* radius in twentieths of R0 */
    (void)fputs("\x1b[2J\x1b[?25l", stdout);
    while (!stop_flag) {
        char key;
        while (read(STDIN_FILENO, &key, 1) == 1) {
            if (key == 'q') {
                stop_flag = 1;
            } else if ((key == 's' || key == '[') && steps > 4) {
                steps--;
            } else if ((key == 'w' || key == ']') && steps < 20) {
                steps++;
            }
        }
        (void)fputs("\x1b[H", stdout);
        print_pipe(steps / 20.0, "\x1b[K\n");
        printf("[s or [] squeeze  [w or ]] widen  [q] quit\x1b[K\n");
        (void)fflush(stdout);
        struct timespec nap = {0, 50L * 1000L * 1000L};
        nanosleep(&nap, NULL);
    }
    return 0;
}

#define VT_CELLS 400
#define VT_COLS 50
#define VT_ROWS 12

/* One frame of the Venturi view: manometer columns along the tube (height = pressure above the
 * throat's), the tube's walls below them, and the throat drop against Bernoulli. */
static void print_venturi(double throat, double q, const char *eol)
{
    VenturiSpec spec = {VT_CELLS, throat, 0.5};
    double p[VT_CELLS + 1];
    if (venturi_pressure(spec, q, 0.0, p) != 0) {
        return;
    }
    double drop = p[0] - p[VT_CELLS / 2], low = p[VT_CELLS / 2];
    for (int r = VT_ROWS; r >= 1; r--) {
        char line[VT_COLS + 1];
        for (int c = 0; c < VT_COLS; c++) {
            int i = c * VT_CELLS / (VT_COLS - 1);
            double h = drop > 0.0 ? (p[i] - low) / drop * VT_ROWS : 0.0;
            line[c] = c % 3 == 1 && h >= r - 0.5 ? '|' : ' ';
        }
        line[VT_COLS] = '\0';
        printf(" %s%s", line, eol);
    }
    for (int side = 0; side < 2; side++) {
        char line[VT_COLS + 1];
        for (int c = 0; c < VT_COLS; c++) {
            double a = venturi_area(spec, (double)c / (VT_COLS - 1));
            const char *wall = side ? "\\/=" : "/\\=";
            line[c] = a < 0.999 ? wall[0] : wall[2];
        }
        line[VT_COLS] = '\0';
        printf(" %s%s", line, eol);
    }
    double bernoulli = 0.5 * q * q * (1.0 / (throat * throat) - 1.0);
    printf("throat %.2f  flow %.2f  drop %.5f  (1/2) Q^2 (1/a^2 - 1) %.5f%s", throat, q, drop,
           bernoulli, eol);
}

/* Bernoulli (handbook S28): squeeze the Venturi throat and watch the throat pressure fall.
 * Without a terminal it prints the 0.5 throat at flow 1 once. */
static int run_venturi(void)
{
    if (!isatty(STDIN_FILENO)) {
        print_venturi(0.5, 1.0, "\n");
        return 0;
    }
    tcgetattr(STDIN_FILENO, &saved_tty);
    tty_saved = 1;
    if (atexit(restore_tty) != 0) {
        restore_tty();
        return 1;
    }
    struct termios raw = saved_tty;
    raw.c_lflag &= ~((tcflag_t)ICANON | (tcflag_t)ECHO);
    raw.c_cc[VMIN] = 0;
    raw.c_cc[VTIME] = 0;
    tcsetattr(STDIN_FILENO, TCSANOW, &raw);
    if (signal(SIGINT, on_signal) == SIG_ERR || signal(SIGTERM, on_signal) == SIG_ERR) {
        return 1;
    }
    int throat = 10, flow = 10; /* in tenths */
    (void)fputs("\x1b[2J\x1b[?25l", stdout);
    while (!stop_flag) {
        char key;
        while (read(STDIN_FILENO, &key, 1) == 1) {
            if (key == 'q') {
                stop_flag = 1;
            } else if (key == 's' && throat > 2) {
                throat--;
            } else if (key == 'w' && throat < 10) {
                throat++;
            } else if (key == 'f' && flow < 20) {
                flow++;
            } else if (key == 'g' && flow > 1) {
                flow--;
            }
        }
        (void)fputs("\x1b[H", stdout);
        print_venturi(throat / 10.0, flow / 10.0, "\x1b[K\n");
        printf("[s/w] squeeze / widen the throat  [f/g] more / less flow  [q] quit\x1b[K\n");
        (void)fflush(stdout);
        struct timespec nap = {0, 50L * 1000L * 1000L};
        nanosleep(&nap, NULL);
    }
    return 0;
}

/* Frees the wake and the five series of run_karman. */
static void karman_free(Wake *w, float *const series[5])
{
    for (int i = 0; i < 5; i++) {
        free(series[i]);
    }
    wake_free(w);
}

/* M2: the cylinder wake at Re 150 on 8 cells per diameter for 100 D/U. Writes karman.svg (vorticity
 * at the end) and karman-forces.svg (C_D and C_L against time) and prints the measured St and C_D.
 */
static int run_karman(const char *dir)
{
    Wake w;
    if (wake_init(&w, 8, 150.0f)) {
        return 1;
    }
    float dt = wake_dt(&w);
    int steps = (int)(100.0f / dt + 0.5f), every = 4, count = 0;
    float *cl = calloc((size_t)steps, sizeof(float)), *cd = calloc((size_t)steps, sizeof(float));
    float *t = calloc((size_t)steps / (size_t)every + 1, sizeof(float));
    float *pl = calloc((size_t)steps / (size_t)every + 1, sizeof(float)),
          *pd = calloc((size_t)steps / (size_t)every + 1, sizeof(float));
    if (!cl || !cd || !t || !pl || !pd) {
        karman_free(&w, (float *[]){cl, cd, t, pl, pd});
        return 1;
    }
    for (int k = 0; k < steps; k++) {
        wake_step(&w, dt);
        cl[k] = wake_lift_coefficient(&w);
        cd[k] = wake_drag_coefficient(&w);
        if (k % every == 0 && w.t >= 2.0) {
            t[count] = (float)w.t;
            pl[count] = cl[k];
            pd[count] = cd[k];
            count++;
        }
    }
    WakeStats s = wake_stats(cl, cd, (WakeWindow){steps, steps / 2, dt});
    char path[512];
    (void)snprintf(path, sizeof path, "%s/karman.svg", dir);
    char title[160];
    (void)snprintf(
        title, sizeof title,
        "Karman vortex street behind a cylinder, Re 150, t = %.0f D/U (St %.3f, C_D %.2f)", w.t,
        s.strouhal, s.cd_mean);
    if (render_wake_svg(&w, (SvgFigure){path, title})) {
        (void)fprintf(stderr, "cannot write %s\n", path);
        karman_free(&w, (float *[]){cl, cd, t, pl, pd});
        return 1;
    }
    (void)snprintf(path, sizeof path, "%s/karman-forces.svg", dir);
    Series series[] = {{"C_D drag", pd, "#c0392b"}, {"C_L lift", pl, "#2471a3"}};
    if (svg_plot(
            path,
            &(Chart){"Forces on the cylinder, Re 150 (8 cells per D)", "t [D/U]", "coefficient"}, t,
            count, series, 2)) {
        karman_free(&w, (float *[]){cl, cd, t, pl, pd});
        return 1;
    }
    printf("Re 150, 8 cells/D, %d steps of %.4f D/U: St = %.4f, mean C_D = %.4f, C_L amplitude = "
           "%.4f over %d periods\n",
           steps, dt, s.strouhal, s.cd_mean, s.cl_amp, s.periods);
    karman_free(&w, (float *[]){cl, cd, t, pl, pd});
    return 0;
}

#define SY_COLS 60
#define SY_SCALE 8.0 /* columns per radius of the big sphere */
#define SY_POINTS 48 /* point forces per sphere in the view */
#define SY_DEPTH 0.3
#define SY_CLOSED 25 /* rod lengths in tenths of a radius */
#define SY_OPEN 45

/* The swimmer of the syrup view: its rod length in tenths and where its big sphere is. */
typedef struct {
    int rod;
    double z;
} Syrup;

/* Changes the rod by `tenths` (clamped to the stroke) and moves the swimmer as the fluid makes
 * it: the midpoint rule for dz = g(L) dL. */
static void syrup_pull(Syrup *s, int tenths)
{
    const StokesSwimmer swimmer = {{1.0, 0.5}, 1.0, SY_POINTS, SY_DEPTH};
    int to = s->rod + tenths;
    to = to < SY_CLOSED ? SY_CLOSED : (to > SY_OPEN ? SY_OPEN : to);
    double rate;
    if (to != s->rod && stokes_swimmer_rate(&swimmer, 0.05 * (s->rod + to), &rate) == 0) {
        s->z += rate * 0.1 * (to - s->rod);
        s->rod = to;
    }
}

/* One frame of the syrup view: the two-sphere swimmer on its line with a mark where it started,
 * its travel, the drag on a lone sphere against Stokes' law and how far a kick would carry it. */
static void print_syrup(Syrup s, double mu, const char *eol)
{
    const double move[3] = {0.0, 0.0, 1.0}, mass = 4.0 * 3.14159265358979323846 / 3.0;
    StokesSpec lone = {1, SY_POINTS, SY_DEPTH, mu, {{{0}, 1.0, {0, 0, 1.0}}, {{0}, 0, {0}}}};
    StokesFlow *flow = malloc(sizeof *flow);
    double drag[3] = {0.0, 0.0, 0.0};
    if (flow && stokes_solve(&lone, flow) == 0) {
        stokes_drag(flow, 0, drag);
    }
    free(flow);
    double zeta = -drag[2] / move[2];
    double coast = stokes_coast((StokesCoast){zeta, mass, 1.0, mass / zeta / 50.0, 2000});
    char mark[SY_COLS + 1], line[SY_COLS + 1];
    memset(mark, ' ', SY_COLS);
    memset(line, ' ', SY_COLS);
    mark[SY_COLS] = line[SY_COLS] = '\0';
    int start = (int)(1.5 * SY_SCALE), big = start + (int)lround(s.z * SY_SCALE);
    int small = big + (int)lround(0.1 * s.rod * SY_SCALE);
    mark[start] = 'v';
    for (int c = big - 1; c <= small; c++) {
        if (c >= 0 && c < SY_COLS) {
            const char *body = "(O)";
            line[c] = c <= big + 1 ? body[c - big + 1] : '-';
        }
    }
    if (small >= 0 && small < SY_COLS) {
        line[small] = 'o';
    }
    printf(" %s%s %s%s", mark, eol, line, eol);
    printf("rod %.1f  travel %+.4f radii  drag on a lone sphere %.4f (6 pi mu a = %.4f)%s",
           0.1 * s.rod, s.z, zeta, 6.0 * 3.14159265358979323846 * mu, eol);
    printf("viscosity %.1f: a kick at speed 1 coasts %.4f radii and stops%s", mu, coast, eol);
}

/* Stokes drag and the scallop theorem (handbook S29, S30): open and close the rod of a two-sphere
 * swimmer in syrup, at any pace, and it comes back to its mark. Without a terminal it prints the
 * swimmer closed, open and closed again. */
static int run_syrup(void)
{
    Syrup s = {SY_CLOSED, 0.0};
    if (!isatty(STDIN_FILENO)) {
        print_syrup(s, 1.0, "\n");
        for (int i = 0; i < 5; i++) {
            syrup_pull(&s, 4);
        }
        print_syrup(s, 1.0, "\n");
        for (int i = 0; i < 20; i++) {
            syrup_pull(&s, -1);
        }
        print_syrup(s, 1.0, "\n");
        return 0;
    }
    tcgetattr(STDIN_FILENO, &saved_tty);
    tty_saved = 1;
    if (atexit(restore_tty) != 0) {
        restore_tty();
        return 1;
    }
    struct termios raw = saved_tty;
    raw.c_lflag &= ~((tcflag_t)ICANON | (tcflag_t)ECHO);
    raw.c_cc[VMIN] = 0;
    raw.c_cc[VTIME] = 0;
    tcsetattr(STDIN_FILENO, TCSANOW, &raw);
    if (signal(SIGINT, on_signal) == SIG_ERR || signal(SIGTERM, on_signal) == SIG_ERR) {
        return 1;
    }
    int thick = 10; /* viscosity in tenths */
    (void)fputs("\x1b[2J\x1b[?25l", stdout);
    while (!stop_flag) {
        char key;
        while (read(STDIN_FILENO, &key, 1) == 1) {
            if (key == 'q') {
                stop_flag = 1;
            } else if (key == 'o' || key == 'c') {
                syrup_pull(&s, key == 'o' ? 1 : -1);
            } else if (key == 'O' || key == 'C') {
                syrup_pull(&s, key == 'O' ? 4 : -4);
            } else if (key == 'w' && thick < 100) {
                thick += 5;
            } else if (key == 's' && thick > 5) {
                thick -= 5;
            }
        }
        (void)fputs("\x1b[H", stdout);
        print_syrup(s, thick / 10.0, "\x1b[K\n");
        printf("[o/c] open / close the rod slowly  [O/C] quickly  [w/s] thicker / thinner syrup  "
               "[q] quit\x1b[K\n");
        (void)fflush(stdout);
        struct timespec nap = {0, 50L * 1000L * 1000L};
        nanosleep(&nap, NULL);
    }
    return 0;
}

#define BN_NX 32
#define BN_NZ 16
enum { BN_COLS = 2 * BN_NX }; /* the view shows the period twice */
#define BN_RA 1707.762        /* critical Rayleigh number between rigid walls */
#define BN_K 3.117            /* and its wavenumber: the view is one pair of rolls long */
#define BN_SEED 1e-4          /* the faint disturbance kept in the layer for rolls to grow from */

/* Advances the layer by `span` time units, keeping the faint disturbance alive. */
static void benard_run(BenardCell *cell, double span)
{
    double until = cell->time + span;
    while (cell->time < until) {
        if (fabs(benard_mode(cell)) < BN_SEED) {
            benard_seed(cell, BN_SEED);
        }
        if (benard_step(cell, benard_dt(cell)) != 0) {
            return;
        }
    }
}

/* One frame of the convection view: the temperature of two periods of the layer in ten shades
 * (cold ceiling at the top, hot floor at the bottom), the Rayleigh number against the critical
 * one, and the Nusselt number. */
static void print_benard(const BenardCell *cell, const char *eol)
{
    const char *shade = " .:-=+*#%@";
    char line[BN_COLS + 1];
    line[BN_COLS] = '\0';
    memset(line, '_', BN_COLS);
    printf(" %s cold%s", line, eol);
    for (int j = BN_NZ - 1; j >= 1; j--) {
        for (int c = 0; c < BN_COLS; c++) {
            double temp = 1.0 - (double)j / BN_NZ + cell->theta[c % BN_NX][j];
            int level = (int)(temp * 10.0);
            line[c] = shade[level < 0 ? 0 : (level > 9 ? 9 : level)];
        }
        printf(" %s%s", line, eol);
    }
    memset(line, '^', BN_COLS);
    printf(" %s hot%s", line, eol);
    double ra = cell->spec.rayleigh;
    printf("Ra %6.0f = %.2f x 1708   Nu %.3f   roll amplitude %+.4f   t %.1f%s", ra, ra / BN_RA,
           benard_nusselt(cell), benard_mode(cell), cell->time, eol);
    printf("%s%s",
           ra < BN_RA ? "below the threshold: heat crosses by conduction alone"
                      : "above the threshold: warm fluid rises, cool fluid sinks",
           eol);
}

/* Rayleigh-Benard convection (handbook S31): heat the floor of a layer between rigid walls and
 * watch rolls appear once the Rayleigh number passes 1708. Without a terminal it prints the
 * layer after three time units at 0.8 and at 2 times the critical Rayleigh number. */
static int run_benard(void)
{
    BenardCell *cell = malloc(sizeof *cell);
    BenardSpec spec = {BENARD_RIGID, BN_NX, BN_NZ, 2.0 * 3.14159265358979323846 / BN_K,
                       0.8 * BN_RA,  1.0};
    if (!cell || benard_init(cell, &spec) != 0) {
        free(cell);
        return 1;
    }
    if (!isatty(STDIN_FILENO)) {
        benard_run(cell, 3.0);
        print_benard(cell, "\n");
        cell->spec.rayleigh = 2.0 * BN_RA;
        benard_run(cell, 3.0);
        print_benard(cell, "\n");
        free(cell);
        return 0;
    }
    tcgetattr(STDIN_FILENO, &saved_tty);
    tty_saved = 1;
    if (atexit(restore_tty) != 0) {
        restore_tty();
        free(cell);
        return 1;
    }
    struct termios raw = saved_tty;
    raw.c_lflag &= ~((tcflag_t)ICANON | (tcflag_t)ECHO);
    raw.c_cc[VMIN] = 0;
    raw.c_cc[VTIME] = 0;
    tcsetattr(STDIN_FILENO, TCSANOW, &raw);
    if (signal(SIGINT, on_signal) == SIG_ERR || signal(SIGTERM, on_signal) == SIG_ERR) {
        free(cell);
        return 1;
    }
    int heat = 8, paused = 0; /* Rayleigh number in tenths of the critical one */
    (void)fputs("\x1b[2J\x1b[?25l", stdout);
    while (!stop_flag) {
        char key;
        while (read(STDIN_FILENO, &key, 1) == 1) {
            if (key == 'q') {
                stop_flag = 1;
            } else if (key == 'p') {
                paused = !paused;
            } else if (key == 'w' && heat < 40) {
                heat++;
            } else if (key == 's' && heat > 0) {
                heat--;
            }
        }
        cell->spec.rayleigh = 0.1 * heat * BN_RA;
        if (!paused) {
            benard_run(cell, 0.01);
        }
        (void)fputs("\x1b[H", stdout);
        print_benard(cell, "\x1b[K\n");
        printf("[w/s] heat the floor more / less  [p] pause  [q] quit\x1b[K\n");
        (void)fflush(stdout);
        struct timespec nap = {0, 50L * 1000L * 1000L};
        nanosleep(&nap, NULL);
    }
    free(cell);
    return 0;
}

#define BL_NX 48
#define BL_NY 64
#define BL_HEIGHT 16.0 /* distance between the walls, in half-thicknesses of the layer */
#define BL_VISC 0.002  /* enough viscosity to keep the rolled-up layer smooth on this grid */
#define BL_KICK 0.05   /* sideways displacement that starts a run */
#define BL_STEPS 400   /* Runge-Kutta steps for Rayleigh's equation */
enum { BL_COLS = 72 }; /* the view shows one and a half waves */

/* The layer between two streams, displaced by one wave of wavenumber k. Returns 0 on success. */
static int billows_start(ShearFlow *flow, double k)
{
    const ShearSpec spec = {BL_NX, BL_NY, 2.0 * 3.14159265358979323846 / k, BL_HEIGHT, BL_VISC};
    if (shear_init(flow, &spec) != 0) {
        return -1;
    }
    shear_seed(flow, BL_KICK);
    return 0;
}

/* Advances the flow by `span` time units and returns the growth rate of the wave over them
 * (half the rate of its energy). */
static double billows_run(ShearFlow *flow, double span)
{
    double before = shear_wave_energy(flow), since = flow->time, until = flow->time + span;
    while (flow->time < until) {
        if (shear_step(flow, shear_dt(flow)) != 0) {
            return 0.0;
        }
    }
    double after = shear_wave_energy(flow);
    return before > 0.0 && after > 0.0 ? 0.5 * log(after / before) / (flow->time - since) : 0.0;
}

/* One frame of the shear-layer view: the vorticity of the middle of the channel in ten shades
 * (the upper stream runs to the right, the lower one to the left), the wave's energy, and its
 * growth rate beside the rate from Rayleigh's equation. */
static void print_billows(const ShearFlow *flow, double rate, const char *eol)
{
    const char *shade = " .:-=+*#%@";
    char line[BL_COLS + 1];
    line[BL_COLS] = '\0';
    printf(" stream  -->%s", eol);
    for (int j = 52; j >= 12; j -= 2) {
        for (int c = 0; c < BL_COLS; c++) {
            int level = (int)(flow->vort[c % BL_NX][j] * 10.0);
            line[c] = shade[level < 0 ? 0 : (level > 9 ? 9 : level)];
        }
        printf(" %s%s", line, eol);
    }
    printf(" <--  stream%s", eol);
    double k = 2.0 * 3.14159265358979323846 / flow->spec.length;
    printf("wave k = %.2f (length %.1f)   t %.1f   wave energy %.2e%s", k, flow->spec.length,
           flow->time, shear_wave_energy(flow), eol);
    printf("growth rate now %+.3f   Rayleigh's equation %.3f   vortex sheet %.3f%s", rate,
           shear_rayleigh(k, BL_STEPS), k, eol);
}

/* Kelvin-Helmholtz instability (handbook S32): two streams slide past each other and the layer
 * between them rolls up into billows. Without a terminal it prints the fastest wave at t = 0, 20
 * and 40. */
static int run_billows(void)
{
    const double waves[] = {0.25, 0.35, 0.4446, 0.6, 0.8, 1.2};
    ShearFlow *flow = malloc(sizeof *flow);
    int wave = 2;
    if (!flow || billows_start(flow, waves[wave]) != 0) {
        free(flow);
        return 1;
    }
    if (!isatty(STDIN_FILENO)) {
        print_billows(flow, 0.0, "\n");
        print_billows(flow, billows_run(flow, 20.0), "\n");
        print_billows(flow, billows_run(flow, 20.0), "\n");
        free(flow);
        return 0;
    }
    tcgetattr(STDIN_FILENO, &saved_tty);
    tty_saved = 1;
    if (atexit(restore_tty) != 0) {
        restore_tty();
        free(flow);
        return 1;
    }
    struct termios raw = saved_tty;
    raw.c_lflag &= ~((tcflag_t)ICANON | (tcflag_t)ECHO);
    raw.c_cc[VMIN] = 0;
    raw.c_cc[VTIME] = 0;
    tcsetattr(STDIN_FILENO, TCSANOW, &raw);
    if (signal(SIGINT, on_signal) == SIG_ERR || signal(SIGTERM, on_signal) == SIG_ERR) {
        free(flow);
        return 1;
    }
    int paused = 0;
    double rate = 0.0;
    (void)fputs("\x1b[2J\x1b[?25l", stdout);
    while (!stop_flag) {
        char key;
        int restart = 0;
        while (read(STDIN_FILENO, &key, 1) == 1) {
            if (key == 'q') {
                stop_flag = 1;
            } else if (key == 'p') {
                paused = !paused;
            } else if (key == 'r') {
                restart = 1;
            } else if (key == 'w' && wave > 0) {
                wave--;
                restart = 1;
            } else if (key == 's' && wave < 5) {
                wave++;
                restart = 1;
            }
        }
        if (restart && billows_start(flow, waves[wave]) != 0) {
            break;
        }
        if (!paused) {
            rate = billows_run(flow, 0.4);
        }
        (void)fputs("\x1b[H", stdout);
        print_billows(flow, rate, "\x1b[K\n");
        printf("[w/s] longer / shorter wave  [r] start again  [p] pause  [q] quit\x1b[K\n");
        (void)fflush(stdout);
        struct timespec nap = {0, 50L * 1000L * 1000L};
        nanosleep(&nap, NULL);
    }
    free(flow);
    return 0;
}

/* Keys one by one, an empty screen, and a clean end on a signal. Returns 0, or -1. */
static int raw_screen(void)
{
    tcgetattr(STDIN_FILENO, &saved_tty);
    tty_saved = 1;
    if (atexit(restore_tty) != 0) {
        restore_tty();
        return -1;
    }
    struct termios raw = saved_tty;
    raw.c_lflag &= ~((tcflag_t)ICANON | (tcflag_t)ECHO);
    raw.c_cc[VMIN] = 0;
    raw.c_cc[VTIME] = 0;
    tcsetattr(STDIN_FILENO, TCSANOW, &raw);
    if (signal(SIGINT, on_signal) == SIG_ERR || signal(SIGTERM, on_signal) == SIG_ERR) {
        return -1;
    }
    (void)fputs("\x1b[2J\x1b[?25l", stdout);
    return 0;
}

static void end_frame(void)
{
    (void)fflush(stdout);
    struct timespec nap = {0, 50L * 1000L * 1000L};
    nanosleep(&nap, NULL);
}

#define SEEP_COLS 80 /* the bed is 8 deep-units wide and 1 deep, 20 cells to the unit */
#define SEEP_ROWS 10
#define SEEP_DYE 24

typedef struct {
    Darcy bed;
    double water, half; /* water level behind the dam, half the width of its base */
    int clay;           /* 1: a wall of clay under the middle of the dam */
    double dye[SEEP_DYE][2];
} SeepView;

static int seep_start(SeepView *view)
{
    if (darcy_init(&view->bed, (DarcyBed){160, 20, 0.05, 1.0, 1.0}) != 0) {
        return -1;
    }
    int edge = (int)lround(view->half * 20.0);
    for (int i = 0; i < 160; i++) {
        if (i < 80 - edge) {
            view->bed.ground[i] = view->water;
        } else if (i >= 80 + edge) {
            view->bed.ground[i] = 0.0;
        }
    }
    for (int j = 0; j < 12 && view->clay; j++) {
        view->bed.k[79 + (160 * j)] = view->bed.k[80 + (160 * j)] = 1e-3;
    }
    for (int k = 0; k < SEEP_DYE; k++) {
        view->dye[k][0] = 4.0 - view->half - 0.05 - 0.06 * k;
        view->dye[k][1] = 0.03;
    }
    return darcy_solve(&view->bed) > 0 ? 0 : -1;
}

/* Carries the dye with the flux for a short time; what has come up starts again. */
static void seep_run(SeepView *view)
{
    const Darcy *bed = &view->bed;
    for (int k = 0; k < SEEP_DYE; k++) {
        double *at = view->dye[k];
        for (int step = 0; step < 20; step++) {
            int i = (int)(at[0] / 0.05), j = (int)(at[1] / 0.05);
            i = i < 1 ? 1 : (i > 158 ? 158 : i);
            j = j < 0 ? 0 : (j > 18 ? 18 : j);
            int c = i + 160 * j;
            double above = j > 0 ? bed->p[c - 160] : bed->ground[i];
            if (isnan(above)) {
                above = bed->p[c];
            }
            at[0] -= 0.02 * bed->k[c] * (bed->p[c + 1] - bed->p[c - 1]) / 0.1;
            at[1] -= 0.02 * bed->k[c] * (bed->p[c + 160] - above) / 0.1;
            at[1] = at[1] > 0.99 ? 0.99 : at[1];
            if (at[1] < 0.0) {
                at[0] = 4.0 - view->half - 0.05 - 0.06 * k;
                at[1] = 0.03;
            }
        }
    }
}

static void print_seep(const SeepView *view, const char *eol)
{
    char line[SEEP_COLS + 1];
    line[SEEP_COLS] = '\0';
    int edge = (int)lround(view->half * 10.0);
    for (int r = 4; r >= 1; r--) {
        for (int c = 0; c < SEEP_COLS; c++) {
            int dam = c >= 40 - edge && c < 40 + edge;
            line[c] = c < 40 - edge && view->water * 2.0 >= r - 0.5 ? '~' : ' ';
            line[c] = dam ? '#' : line[c];
        }
        printf(" %s%s", line, eol);
    }
    /* Pressure in tenths of the water behind the dam. */
    for (int j = 0; j < SEEP_ROWS; j++) {
        for (int c = 0; c < SEEP_COLS; c++) {
            double p = view->bed.p[(2 * c) + (320 * j)];
            int tenth = view->water > 0.0 ? (int)(10.0 * p / view->water) : 0;
            line[c] = (char)('0' + (tenth > 9 ? 9 : tenth));
            line[c] = view->bed.k[(2 * c) + (320 * j)] < 0.1 ? 'H' : line[c];
        }
        for (int k = 0; k < SEEP_DYE; k++) {
            int c = (int)(view->dye[k][0] * 10.0);
            if ((int)(view->dye[k][1] * 10.0) == j && c >= 0 && c < SEEP_COLS) {
                line[c] = '*';
            }
        }
        printf(" %s%s", line, eol);
    }
    double flow = darcy_flow(&view->bed, (DarcyRange){0, 80});
    printf("water %.2f   base %.1f   seepage %.4f%s", view->water, 2.0 * view->half, flow, eol);
    printf("formula without a clay wall, k/mu = 1: %.4f%s",
           view->water * darcy_dam_formula((DarcyDam){view->half, 1.0}), eol);
}

/* Darcy's law (handbook S33): the ground under a dam, its pressure in tenths and dye that seeps
 * from the lake to the valley. Without a terminal it prints a dam with and without a clay wall. */
static int run_seep(void)
{
    static SeepView view = {.water = 1.0, .half = 0.6};
    if (seep_start(&view) != 0) {
        return 1;
    }
    if (!isatty(STDIN_FILENO)) {
        for (view.clay = 0; view.clay < 2; view.clay++) {
            if (seep_start(&view) != 0) {
                return 1;
            }
            for (int frame = 0; frame < 10; frame++) {
                seep_run(&view);
            }
            print_seep(&view, "\n");
        }
        return 0;
    }
    if (raw_screen() != 0) {
        return 1;
    }
    while (!stop_flag) {
        char key;
        int again = 0;
        while (read(STDIN_FILENO, &key, 1) == 1) {
            if (key == 'q') {
                stop_flag = 1;
            }
            if ((key == 'w' && view.water < 1.95) || (key == 's' && view.water > 0.05)) {
                view.water += key == 'w' ? 0.1 : -0.1;
                again = 1;
            }
            if ((key == 'd' && view.half < 1.95) || (key == 'a' && view.half > 0.25)) {
                view.half += key == 'd' ? 0.1 : -0.1;
                again = 1;
            }
            if (key == 'c') {
                view.clay = !view.clay;
                again = 1;
            }
        }
        if (again && seep_start(&view) != 0) {
            return 1;
        }
        seep_run(&view);
        (void)fputs("\x1b[H", stdout);
        print_seep(&view, "\x1b[K\n");
        puts("[w/s] water level  [a/d] narrower / wider dam  [c] clay wall  [q] quit\x1b[K");
        end_frame();
    }
    return 0;
}

#define SPLASH_COLS 80
#define SPLASH_ROWS 15

static int splash_start(Waves *w, double depth)
{
    if (waves_init(w, (WavesWater){40.0, depth, 9.81, 400}) != 0) {
        return -1;
    }
    for (int j = 0; j < w->water.nodes; j++) {
        double x = j * w->dx - 20.0;
        w->height[j] = -0.05 * exp(-0.5 * x * x / 0.09);
    }
    return 0;
}

/* The surface, 0.5 to a column, each row 0.003, with ^ where sqrt(g d) t has come to. */
static void print_splash(const Waves *w, const char *eol)
{
    char rows[SPLASH_ROWS + 1][SPLASH_COLS + 1];
    memset(rows, ' ', sizeof rows);
    for (int c = 0; c < SPLASH_COLS; c++) {
        double h = 0.0;
        for (int j = 5 * c; j < 5 * c + 5; j++) {
            h = fabs(w->height[j]) > fabs(h) ? w->height[j] : h;
        }
        int r = SPLASH_ROWS / 2 - (int)lround(h / 0.003);
        r = r < 0 ? 0 : (r >= SPLASH_ROWS ? SPLASH_ROWS - 1 : r);
        rows[r][c] = '~';
    }
    double front = sqrt(w->water.gravity * w->water.depth);
    for (int side = -1; side <= 1; side += 2) {
        int c = (int)floor(2.0 * (20.0 + side * front * w->time));
        if (c >= 0 && c < SPLASH_COLS) {
            rows[SPLASH_ROWS][c] = '^';
        }
    }
    for (int r = 0; r <= SPLASH_ROWS; r++) {
        rows[r][SPLASH_COLS] = '\0';
        printf(" %s%s", rows[r], eol);
    }
    WavesWater water = w->water;
    printf("depth %.2f   t %.2f s   ^ sqrt(g d) = %.2f m/s   10 m waves %.2f m/s   1 m waves %.2f "
           "m/s%s",
           water.depth, w->time, front, waves_speed(&water, 4), waves_speed(&water, 40), eol);
}

/* Water waves (handbook S34): a stone drops into a channel 40 m long and the long waves run ahead.
 * Without a terminal it prints t = 0, 2 and 5. */
static int run_splash(void)
{
    static Waves w;
    double depth = 1.0;
    if (splash_start(&w, depth) != 0) {
        return 1;
    }
    if (!isatty(STDIN_FILENO)) {
        const double times[] = {0.0, 2.0, 5.0};
        for (int k = 0; k < 3; k++) {
            while (w.time < times[k]) {
                waves_step(&w);
            }
            print_splash(&w, "\n");
        }
        return 0;
    }
    if (raw_screen() != 0) {
        return 1;
    }
    int paused = 0;
    while (!stop_flag) {
        char key;
        int again = 0;
        while (read(STDIN_FILENO, &key, 1) == 1) {
            if (key == 'q') {
                stop_flag = 1;
            }
            if (key == 'p') {
                paused = !paused;
            }
            if ((key == 'w' && depth < 7.0) || (key == 's' && depth > 0.1)) {
                depth *= key == 'w' ? 1.5 : 1.0 / 1.5;
                again = 1;
            }
            again = again || key == ' ';
        }
        if (again && splash_start(&w, depth) != 0) {
            return 1;
        }
        for (double until = w.time + 0.05; w.time < until && !paused;) {
            waves_step(&w);
        }
        (void)fputs("\x1b[H", stdout);
        print_splash(&w, "\x1b[K\n");
        puts("[w/s] deeper / shallower  [space] another stone  [p] pause  [q] quit\x1b[K");
        end_frame();
    }
    return 0;
}

#define PARADOX_COLS 38
#define PARADOX_ROWS 15
#define PARADOX_DYE 1400
#define PARADOX_LINES 15

/* Dye let into both flows from the same places. Positions in diameters from the middle of the
 * cylinder. */
typedef struct {
    PotentialFlow perfect;
    Wake wake;
    double dye[2][PARADOX_DYE][2];
    int used, next;
    double released; /* time of the last release */
} ParadoxView;

static int paradox_start(ParadoxView *view, float reynolds)
{
    view->used = view->next = 0;
    view->released = 0.0;
    if (potential_solve(&view->perfect, (PotentialBody){64, 1.0, 0.0}) != 0) {
        return -1;
    }
    return wake_init(&view->wake, 6, reynolds);
}

static void paradox_speed(ParadoxView *view, int side, const double at[2], double v[2])
{
    if (side == 0) {
        const double place[2] = {2.0 * at[0], 2.0 * at[1]}; /* the panels have the radius 1 */
        potential_velocity(&view->perfect, place, v);
        return;
    }
    Vec2f u = wake_sample(&view->wake,
                          (Vec2f){view->wake.cx + (float)at[0], view->wake.cy + (float)at[1]});
    v[0] = u.x;
    v[1] = u.y;
}

/* Steps both flows by the step of the wake and moves the dye with them. */
static void paradox_run(ParadoxView *view, int steps)
{
    float dt = wake_dt(&view->wake);
    for (int step = 0; step < steps; step++) {
        wake_step(&view->wake, dt);
        if (view->wake.t - view->released > 0.12) {
            view->released = view->wake.t;
            for (int k = 0; k < PARADOX_LINES; k++) {
                int line = k - PARADOX_LINES / 2;
                for (int side = 0; side < 2; side++) {
                    view->dye[side][view->next][0] = -2.0;
                    view->dye[side][view->next][1] = 0.3 * line + 0.02;
                }
                view->next = (view->next + 1) % PARADOX_DYE;
                view->used = view->used < PARADOX_DYE ? view->used + 1 : PARADOX_DYE;
            }
        }
        for (int side = 0; side < 2; side++) {
            for (int k = 0; k < view->used; k++) {
                double *at = view->dye[side][k], v[2];
                if (at[0] < 6.0 && hypot(at[0], at[1]) > 0.5) {
                    paradox_speed(view, side, at, v);
                    at[0] += dt * v[0];
                    at[1] += dt * v[1];
                }
            }
        }
    }
}

/* Left the perfect fluid, right the viscous one: 0.2 diameters to a column, 0.4 to a row. */
static void print_paradox(ParadoxView *view, double viscous_drag, const char *eol)
{
    char rows[2][PARADOX_ROWS][PARADOX_COLS + 1];
    memset(rows, ' ', sizeof rows);
    for (int side = 0; side < 2; side++) {
        for (int k = 0; k < view->used; k++) {
            int c = (int)floor((view->dye[side][k][0] + 2.0) * 5.0);
            int r = (int)floor(0.5 * PARADOX_ROWS - view->dye[side][k][1] * 2.5);
            if (c >= 0 && c < PARADOX_COLS && r >= 0 && r < PARADOX_ROWS) {
                rows[side][r][c] = '.';
            }
        }
        for (int r = 0; r < PARADOX_ROWS; r++) {
            for (int c = 0; c < PARADOX_COLS; c++) {
                double x = 0.2 * (c + 0.5) - 2.0, y = 0.4 * (r + 0.5 - 0.5 * PARADOX_ROWS);
                rows[side][r][c] = hypot(x, y) < 0.5 ? 'O' : rows[side][r][c];
            }
            rows[side][r][PARADOX_COLS] = '\0';
        }
    }
    printf(" %-*s | %s%s", PARADOX_COLS, "no viscosity", "viscosity", eol);
    for (int r = 0; r < PARADOX_ROWS; r++) {
        printf(" %s | %s%s", rows[0][r], rows[1][r], eol);
    }
    char left[64];
    (void)snprintf(left, sizeof left, "drag coefficient %.3f",
                   fabs(potential_drag(&view->perfect)));
    printf(" %-*s | drag coefficient %.2f   t %.0f%s", PARADOX_COLS, left, viscous_drag,
           view->wake.t, eol);
}

/* d'Alembert's paradox (handbook S35): the same stream round the same cylinder without and with
 * viscosity. Without a terminal it prints both after 40 diameters of flow at Re = 100. */
static int run_paradox(void)
{
    static ParadoxView view;
    const float numbers[] = {30.0f, 60.0f, 100.0f, 150.0f, 200.0f};
    int chosen = 2;
    if (paradox_start(&view, numbers[chosen]) != 0) {
        return 1;
    }
    if (!isatty(STDIN_FILENO)) {
        paradox_run(&view, (int)(40.0f / wake_dt(&view.wake)));
        print_paradox(&view, wake_drag_coefficient(&view.wake), "\n");
        wake_free(&view.wake);
        return 0;
    }
    if (raw_screen() != 0) {
        wake_free(&view.wake);
        return 1;
    }
    double drag = 0.0;
    while (!stop_flag) {
        char key;
        int before = chosen;
        while (read(STDIN_FILENO, &key, 1) == 1) {
            if (key == 'q') {
                stop_flag = 1;
            }
            if ((key == 'w' && chosen < 4) || (key == 's' && chosen > 0)) {
                chosen += key == 'w' ? 1 : -1;
            }
        }
        if (chosen != before) {
            wake_free(&view.wake);
            if (paradox_start(&view, numbers[chosen]) != 0) {
                return 1;
            }
        }
        paradox_run(&view, 2);
        drag += 0.05 * (wake_drag_coefficient(&view.wake) - drag);
        (void)fputs("\x1b[H", stdout);
        print_paradox(&view, drag, "\x1b[K\n");
        printf("Re %.0f on the right   [w/s] less / more viscous  [q] quit\x1b[K\n",
               numbers[chosen]);
        end_frame();
    }
    wake_free(&view.wake);
    return 0;
}

int main(int argc, char **argv)
{
    if (argc >= 2 && !strcmp(argv[1], "--headless")) {
        return run_headless(argc >= 3 ? argv[2] : "docs");
    }
    if (argc >= 2 && !strcmp(argv[1], "--snapshot")) {
        return run_snapshot();
    }
    if (argc >= 2 && !strcmp(argv[1], "--gif")) {
        return run_gif(argc >= 3 ? argv[2] : "demo.gif");
    }
    if (argc >= 2 && !strcmp(argv[1], "--karman")) {
        return run_karman(argc >= 3 ? argv[2] : "docs");
    }
    if (argc >= 2 && !strcmp(argv[1], "--venturi")) {
        return run_venturi();
    }
    if (argc >= 2 && !strcmp(argv[1], "--pipe")) {
        return run_pipe();
    }
    if (argc >= 2 && !strcmp(argv[1], "--syrup")) {
        return run_syrup();
    }
    if (argc >= 2 && !strcmp(argv[1], "--benard")) {
        return run_benard();
    }
    if (argc >= 2 && !strcmp(argv[1], "--seep")) {
        return run_seep();
    }
    if (argc >= 2 && !strcmp(argv[1], "--splash")) {
        return run_splash();
    }
    if (argc >= 2 && !strcmp(argv[1], "--paradox")) {
        return run_paradox();
    }
    if (argc >= 2 && !strcmp(argv[1], "--billows")) {
        return run_billows();
    }
    if (argc == 1) {
        return run_interactive();
    }
    (void)fprintf(
        stderr,
        "usage: %s [--headless [outdir] | --snapshot | --gif [file] | --karman [outdir] "
        "| --pipe | --venturi | --syrup | --benard | --billows | --seep | --splash | --paradox]\n",
        argv[0]);
    return 2;
}
