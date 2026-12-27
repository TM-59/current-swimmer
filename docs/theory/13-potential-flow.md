# 13. Potential flow and d'Alembert's paradox: a cylinder without drag

[Back to the index](README.md). A separate model, `src/potential.c`; the wake of page 5 is only compared with it.
Reference: G. K. Batchelor, _An Introduction to Fluid Dynamics_ (Cambridge University Press, 1967), sections 6.6 and
5.11; the panels after J. L. Hess and A. M. O. Smith, "Calculation of potential flow about arbitrary bodies", _Prog. Aeronaut. Sci._ 8 (1967) 1.

## S35 — Cp = 1 − 4 sin²θ, and no body in a perfect fluid feels any drag

**Statement.** A steady stream $U$ of a fluid without viscosity and without rotation flows round a circular cylinder with the
surface speed $2U\sin\theta$, $\theta$ measured from the front, and by Bernoulli's law (S28) with the pressure

$$C_p=\frac{p-p_\infty}{\tfrac12\rho U^2}=1-4\sin^2\theta .$$

It is the same in front and behind, so the pressures cancel and the drag is 0. That holds for every closed
body in such a stream, whatever its shape: d'Alembert's paradox.

**Assumptions and limits.** No viscosity, no rotation anywhere, no circulation round the body. Water breaks the second
assumption however small its viscosity is, because it must stand still on the surface: a thin layer
forms, comes off behind the widest point and leaves the wake of S24. There the pressure does not recover and
the drag is that of S25, $C_D\approx1.5$ at $Re=150$. In front of the cylinder the perfect fluid remains a fair picture.

**Derivation.** $\mathbf u=\nabla\varphi$ with $\nabla^2\varphi=0$ and no flow through the surface gives
$\varphi=U(r+a^2/r)\cos\theta$ for the circle. Far from any closed body the disturbance falls off like $1/r^2$, too
fast to carry momentum through a wide circle around it, so the force is 0. The code knows neither formula: it lays flat panels on the
surface, each a source of constant strength, demands that no fluid passes through the middle of any panel, and solves for the
strengths. The drag is the sum of pressure times area over the panels.

![Pressure round the circle: the panels lie on 1 − 4 sin²θ, the same in front and behind; the egg has its own curve](figures/potential-pressure.svg)

![Drag of the egg against one over the number of panels: a line to 0](figures/potential-drag.svg)

**Code.** `potential_solve` (panels, strengths and pressures), `potential_velocity` (the flow at any place),
`potential_angle` and `potential_drag` in `src/potential.c`. `./current-swimmer --paradox` puts the perfect fluid beside the viscous one of page 5.

**Tests.** `tests/test_potential.c`. `test_pressure`: on 128 panels round a circle every pressure is within 0.01 of
${}1-4\sin^2\theta$. `test_no_drag`: the drag of the circle and of an ellipse is below ${}10^{-10}$, that of an egg, blunt in front, halves with
the size of the panels (within 10 %, 128 against 256) and extrapolates to less than $2\times10^{-3}$ for panels of size 0. Flat panels of constant strength are of first order here; on a body that is the same in front and behind their errors cancel. `test_field`: the velocity at places off the surface is within 0.01 of the formula. `test_tight_surface`: the sources add up to 0 within ${}10^{-10}$ for the circle, so
nothing leaves the body. `test_invalid_bodies` checks the refusals. Measured: `potential-pressure`, `potential-drag-circle` and `potential-drag-egg`.
