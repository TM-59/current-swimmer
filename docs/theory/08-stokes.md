# 8. In syrup: Stokes drag and the scallop theorem

When the Reynolds number is far below one, inertia drops out of the motion of a fluid: the drag on a body is proportional to its speed, a body stops the moment it stops pushing, and a swimmer that only opens and closes gets nowhere. This page is a separate three-dimensional model, `src/stokes.c`; the pool, the swimmer, Upstream, the wake, the pipe and the Venturi tube are unchanged. Units: lengths in sphere radii, viscosity $\mu = 1$ and speed $U = 1$ unless stated. The statements follow G. K. Batchelor, *An Introduction to Fluid Dynamics* (Cambridge University Press, 1967), section 4.9 (flow due to a moving body at small Reynolds number); J. Happel & H. Brenner, *Low Reynolds Number Hydrodynamics* (Prentice-Hall, 1965), chapters 4 and 6; M. Stimson & G. B. Jeffery, "The motion of two spheres in a viscous fluid", *Proc. R. Soc. Lond. A* 111, 110–116 (1926); and E. M. Purcell, "Life at low Reynolds number", *Am. J. Phys.* 45, 3–11 (1977).

[Back to the index](README.md)

## S29 — Stokes' law: the drag on a slow sphere is 6πμaU

**Statement.** A rigid sphere of radius $a$ moving steadily with velocity $\mathbf U$ through unbounded fluid of viscosity $\mu$, at a Reynolds number $Re = 2a\rho U/\mu$ far below one, feels the drag

$$\mathbf F = -6\pi\mu a\,\mathbf U ,$$

and the fluid, at rest far away, moves at the point $\mathbf x$ (from the centre, $r = |\mathbf x|$) with

$$\mathbf u = \frac{3a}{4}\left(\frac{\mathbf U}{r} + \frac{(\mathbf U\cdot\mathbf x)\,\mathbf x}{r^3}\right) + \frac{a^3}{4}\left(\frac{\mathbf U}{r^3} - \frac{3(\mathbf U\cdot\mathbf x)\,\mathbf x}{r^5}\right).$$

A second sphere nearby lowers the drag on both: two equal spheres moving together along their line of centres, $2a\cosh\alpha$ apart, each feel $\lambda(\alpha)\,6\pi\mu aU$ with Stimson and Jeffery's series

$$\lambda = \frac43\sinh\alpha\sum_{n=1}^{\infty}\frac{n(n+1)}{(2n-1)(2n+3)}\left[1 - \frac{4\sinh^2\!\big((n+\tfrac12)\alpha\big) - (2n+1)^2\sinh^2\alpha}{2\sinh\big((2n+1)\alpha\big) + (2n+1)\sinh 2\alpha}\right] < 1 .$$

Because the drag is linear in the speed, a body of mass $m$ that stops pushing at speed $v_0$ slows as $v_0e^{-t/\tau}$ with $\tau = m/(6\pi\mu a)$ and coasts only the distance $v_0\tau$.

**Assumptions and where they break.** Inertia of the fluid is neglected altogether ($Re \to 0$). Oseen's correction for a little inertia is $F = 6\pi\mu aU(1 + \tfrac{3}{16}Re)$, so Stokes' law is already 9 % low at $Re = 0.5$ and is not used above that. The fluid is unbounded: the disturbance decays only as $a/r$, so a wall at distance $h$ changes the drag by a share of order $a/h$. The sphere is rigid with no slip at its surface, and the motion is steady. In two dimensions the same equations have no solution for a cylinder in unbounded fluid (Stokes' paradox); the drag per unit length then depends on the Reynolds number however small it is (Lamb: $4\pi\mu U/(\tfrac12 - \gamma - \ln(Re/8))$), which is why this page leaves the two-dimensional pool for a sphere. Purcell's example of the coasting distance: a bacterium of radius 1 µm swimming at 30 µm/s in water has $\tau = 2\rho a^2/(9\mu) \approx 0.2$ µs and coasts less than 0.1 Å.

**Derivation.** Without inertia the Navier–Stokes equations (S01) reduce to the Stokes equations $\mu\nabla^2\mathbf u = \nabla p$, $\nabla\cdot\mathbf u = 0$, which are linear and contain no time derivative. A point force $\mathbf f$ at $\mathbf y$ drives the flow $\mathbf u(\mathbf x) = \mathsf G(\mathbf x - \mathbf y)\,\mathbf f$ with the Stokeslet $G_{ij}(\mathbf d) = (\delta_{ij}/d + d_id_j/d^3)/(8\pi\mu)$. The flow around the sphere is a Stokeslet of strength $6\pi\mu a\mathbf U$ at its centre plus a potential doublet that cancels the remaining slip on $r = a$; that is the field above. The force on any closed surface around the sphere equals the strength of the singularities inside, which gives the drag; two thirds of it is viscous shear and one third pressure.

The code does not use these formulas. It puts $N$ point forces on a shell of radius $0.3a$ inside the sphere, in the directions of a Fibonacci lattice, and chooses their strengths so that the fluid velocity equals $\mathbf U$ at the $N$ points of the surface in the same directions (the method of fundamental solutions for the Stokes equations: C. J. S. Alves & A. L. Silvestre, *Eng. Anal. Bound. Elem.* 28, 1245–1252, 2004). That is a dense linear system of $3N$ equations, solved by Gaussian elimination with partial pivoting. Outside the sphere the result is an exact Stokes flow; only the no-slip condition between the surface points is approximate, and since the true flow continues smoothly inside the sphere down to its centre, the error falls geometrically as $N$ grows. The drag is minus the sum of the point forces. Nothing is smoothed and no parameter is tuned against the answer. Two spheres are handled the same way with $2N$ point forces. The coasting distance comes from marching $m\dot v = -\zeta v$ with the trapezoidal rule, $\zeta$ being the drag per unit speed.

![Error of the drag on a sphere against the number of point forces, on a logarithmic scale: with the shell at 0.3 a (blue) it falls from 0.3 at 8 forces to one part in a million at 96; with the shell at 0.5 a (orange) it falls more slowly](figures/stokes-convergence.svg)

![Fluid speed along the direction of motion against distance from the centre: ahead of the sphere the computed speed (blue) lies on Stokes' 3a/2r − a³/2r³ (red); beside the sphere (green) it is lower and also falls off slowly](figures/stokes-field.svg)

![Drag on each of two equal spheres moving together, as a share of Stokes' law, against their distance: the solver (blue) on the Stimson–Jeffery series (red), from 0.65 when nearly touching towards 1 far apart](figures/stokes-pair.svg)

**Code.** `stokes_solve` (the point forces), `stokes_drag` (their sum), `stokes_velocity` (the flow they drive) and `stokes_coast` (the body slowing under linear drag) in `src/stokes.c`.

**Tests.** `test_drag_follows_stokes_law` in `tests/test_stokes.c`: with 96 point forces, for radii 0.5, 1 and 2, viscosities 1 and 3 and two directions of motion (one oblique), the drag vector is within ${}10^{-3}$ of $-6\pi\mu a\mathbf U$ (at least 12 cases). `test_velocity_field_matches_stokes_solution`: at 100 points on the shells $r/a$ = 1, 1.05, 1.5 and 3, chosen between the solver's surface points, the velocity is within $0.002\,U$ of the field above, and not identical to it. `test_two_spheres_shield_each_other`: for $\alpha$ = 0.5, 1 and 2 (64 point forces per sphere) the drag on each sphere is within 0.5 % of $\lambda(\alpha)\,6\pi\mu aU$ and below Stokes' law. `test_coasting_stops_within_a_hair`: with the drag coefficient taken from the solver, the distance coasted in 40 $\tau$ is within ${}10^{-3}$ of $mv_0/(6\pi\mu a)$, and doubling the drag halves it. `test_rejects_bad_input`: fewer than 8 point forces, forces on the surface itself, zero viscosity and touching spheres are refused. All comparisons fail on NaN. Measured: `stokes-drag` = 1 − 9.7e-7 of Stokes' law with 96 point forces and `stokes-drag-48` = 1.00008 with 48; `stokes-field` = 2.6e-5 $U$ at worst over the 100 points; `stokes-beside` = 0.406251 against 13/32; `stokes-pair` = 0.702436 against the series' 0.702452 at $\alpha = 1$ and `stokes-pair-near` = 0.650615 against 0.650368 at $\alpha = 0.3$, where the gap between the spheres is 0.09 radius; `stokes-coast` = 0.999998 of $mv_0/(6\pi\mu a)$.

## S30 — The scallop theorem: a reciprocal stroke goes nowhere

**Statement.** At $Re \to 0$ a swimmer that changes its shape through a sequence and then back through the same sequence in reverse (a reciprocal stroke) returns exactly to where it started, however fast it makes one half and however slowly the other (Purcell, 1977). A scallop, which can only open and close one hinge, cannot swim in syrup.

The model swimmer has one degree of freedom too: two spheres of radii $a_0$ and $a_1$ on a rod along $z$ whose length $L(t)$ (centre to centre) it can change. No outside force acts on it, so the fluid's forces on the two spheres cancel, and with the forces linear in the speeds,

$$\dot z_0 = -\frac{R_{01} + R_{11}}{R_{00} + R_{01} + R_{10} + R_{11}}\;\dot L \equiv g(L)\,\dot L ,\qquad \Delta z_0 = \int g(L)\,dL ,$$

where $R_{kj}(L)$ is the force on sphere $k$ per unit speed of sphere $j$. The travel depends only on the lengths the rod passes through, not on when: opening from $L_a$ to $L_b$ moves the swimmer by $\int_{L_a}^{L_b} g\,dL$ and closing moves it back by the same amount.

**Assumptions and where they break.** No inertia of the fluid or of the swimmer: with any coasting, a fast opening and a slow closing no longer cancel, which is how a real scallop swims at high Reynolds number. A Newtonian fluid: in a fluid with memory (mucus, polymer solutions) the theorem fails. The stroke must be reciprocal: with two hinges, or three spheres on two rods, a swimmer can run through a loop of shapes that is not its own reverse and does move. The rod's own drag is neglected, and the spheres do not turn (the arrangement is symmetric about the rod).

**Derivation.** The Stokes equations of S29 contain no time derivative, and their solution for moving boundaries is linear in the boundary speeds. Slowing a motion down by any factor, or running it backwards, changes every velocity by that factor and nothing else, so the displacement in a small change of shape depends only on that change of shape. A reciprocal stroke undoes each change of shape, and with it each displacement.

The code computes $R_{kj}(L)$ from two solves of the two-sphere system of S29 (sphere 0 moving alone, sphere 1 moving alone) and marches the stroke in time with a fixed step and the midpoint rule: the rod opens in one number of steps and closes in another, so the two halves run at different speeds and are sampled at different rod lengths. The net travel is then not zero by construction; it is zero to the accuracy of the time stepping.

![Position of the swimmer's big sphere through one stroke: opening fast and closing slowly (blue) and the reverse (orange) both move it back by 0.54 radius and both return it to zero at the end](figures/scallop-stroke.svg)

**Code.** `stokes_swimmer_rate` (the speed of the swimmer per unit rate of lengthening, $g(L)$) and `stokes_stroke` (one opening and closing marched in time) in `src/stokes.c`.

**Tests.** `test_reciprocal_stroke_goes_nowhere` in `tests/test_stokes.c`: a swimmer with radii 1 and 0.5 (48 point forces per sphere) opens its rod from 2.5 to 4.5 and closes it, once opening four times faster than it closes (6 and 24 steps) and once the other way round. Its big sphere moves back by more than a fifth of the stroke while the rod opens, and the net travel after closing is within $0.002$ of that distance. `test_rejects_bad_input`: a stroke with zero steps or with the closed length above the open one is refused. All comparisons fail on NaN. Measured: `scallop-open` = −0.538339 radius in 6 steps against −0.538172 in 200; `scallop-net` = 2.9e-4 of that after closing in 24 steps, and `scallop-net-reverse` = −2.9e-4 at the opposite pace. The remainder is the midpoint rule's error at 6 steps; it has opposite signs at the two paces and shrinks as the square of the step.
