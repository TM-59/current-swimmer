# 7. Through a narrowing: Bernoulli and the Venturi tube

Water that speeds up through a narrowing must be pushed by a pressure that falls: the Venturi effect. This page is a separate quasi-one-dimensional model, `src/venturi.c`; the pool, the swimmer, Upstream, the wake and the pipe of page 6 are unchanged. Units: density $\rho = 1$, the inlet area $A_1 = 1$, the tube length $L = 1$, pressures relative to the inlet. The statement follows G. K. Batchelor, *An Introduction to Fluid Dynamics* (Cambridge University Press, 1967), section 3.5 (Bernoulli's theorem), and Bird, Stewart & Lightfoot, *Transport Phenomena*, 2nd ed. (Wiley, 2002), chapter 7 (the mechanical energy balance of macroscopic flow systems).

[Back to the index](README.md)

## S28 — Bernoulli in a Venturi tube: p₁ − p₂ = ½ρ(u₂² − u₁²)

**Statement.** In steady, inviscid, incompressible flow along a tube of slowly varying cross-section $A(x)$, the volume flow $Q$ is the same everywhere, so the mean speed is $u = Q/A$, and along the tube

$$p + \tfrac12\rho u^2 = \text{const},\qquad p_1 - p_2 = \tfrac12\rho\left(u_2^2 - u_1^2\right) = \tfrac12\rho Q^2\left(\frac{1}{A_2^2} - \frac{1}{A_1^2}\right)$$

between the inlet (1) and the throat (2). Downstream of the throat, where the tube widens back to $A_1$, the pressure returns to the inlet value. While the flow is being speeded up, an extra pressure difference $\rho\,\dot Q\int dx/A$ is needed to accelerate the water in between.

**Assumptions and where they break.** One-dimensional: the speed is uniform over each cross-section, which needs a tube that narrows slowly compared with its width. No viscosity, so no loss: a real Venturi meter recovers 85–95 % of the drop, and a sudden widening loses much more (flow separation). Incompressible, so the speed is far below the speed of sound. If the throat pressure falls below the vapour pressure the water cavitates; the model has no such limit.

**Derivation.** The quasi-one-dimensional momentum equation is $\rho(\partial_t u + u\,\partial_x u) = -\partial_x p$ with $u = Q(t)/A(x)$. In steady flow $u\,\partial_x u = \partial_x(u^2/2)$, which integrates to Bernoulli's theorem; continuity $uA = Q$ turns the speeds into areas. With $\partial_t u = \dot Q/A$ the unsteady term adds $-\rho\dot Q\int dx/A$ to the pressure.

The code samples the tube on $n$ equal cells, the throat a smooth cosine narrowing $A(x) = 1 - (1 - a)\,\tfrac12[1 + \cos(2\pi(x - \tfrac12)/w)]$ over a width $w$ around the middle. It integrates $\partial_x p = -\rho(\dot Q/A + Q^2 A^{-1}\,\partial_x A^{-1})$ node by node with the trapezoidal rule, from the inlet pressure 0, so the pressure is computed from the momentum equation, not from Bernoulli's formula.

![Pressure along the tube with a 0.5 throat at Q = 1: the momentum integration (blue) on Bernoulli's curve (red), falling where the area (grey) narrows and recovering after it](figures/venturi-pressure.svg)

![Throat pressure drop against throat area at Q = 1: the model (blue) on (1/a² − 1)/2 (red), growing steeply as the throat closes](figures/venturi-drop.svg)

**Code.** `venturi_area` (the throat shape) and `venturi_pressure` (the momentum integration along the tube) in `src/venturi.c`.

**Tests.** `test_throat_drop_follows_bernoulli` in `tests/test_venturi.c`: on 400 cells, for throat ratios $a$ = 0.3, 0.5 and 0.8 and flows $Q$ = 0.5 and 1, the pressure drop at the throat is within 1 % of $\tfrac12\rho Q^2(1/a^2 - 1)$ (at least 6 cases). `test_pressure_recovers_downstream`: the outlet pressure is within ${}10^{-3}$ of the drop's size from the inlet value. `test_acceleration_needs_extra_push`: with $\dot Q = 1$ and $Q = 0$ the outlet pressure is $-\rho\int dx/A$ within 1 %, the integral taken by Simpson's rule on 4000 cells. `test_rejects_bad_tube`: fewer than 2 cells or a non-positive throat ratio is refused. All comparisons fail on NaN. Measured on 400 cells: `venturi-drop-0.5` = 1.49981 against 1.5 and `venturi-drop-0.3` = 5.05446 against 5.05556 (the trapezoidal rule on the steep sides of the narrowing, about 2e-4); the narrowing is symmetric, so the outlet returns to the inlet pressure to rounding, `venturi-recovery` = $-1.4\times10^{-16}$ of the drop; `venturi-push` = −1.20711 = $-(\tfrac12 + 1/\sqrt2)$, the integral of $dx/A$ for this throat.
