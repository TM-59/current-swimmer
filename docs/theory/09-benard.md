# 9. Heated from below: Rayleigh–Bénard convection

A layer of fluid heated gently from below stays at rest and carries the heat by conduction alone. Past a sharp threshold the warm fluid at the bottom rises, the cool fluid at the top sinks, and the layer breaks into rolls. This page is a separate model, `src/benard.c`; the pool, the swimmer, Upstream, the wake, the pipe, the Venturi tube and the syrup are unchanged. Units: lengths in layer depths $d$, times in $d^2/\kappa$ ($\kappa$ the thermal diffusivity), temperatures in units of the difference $\Delta T$ between floor and ceiling. The statement follows Lord Rayleigh, "On convection currents in a horizontal layer of fluid, when the higher temperature is on the under side", *Phil. Mag.* 32, 529–546 (1916); A. Pellew & R. V. Southwell, "On maintained convective motion in a fluid heated from below", *Proc. R. Soc. Lond. A* 176, 312–343 (1940); W. H. Reid & D. L. Harris, "Some further results on the Bénard problem", *Phys. Fluids* 1, 102–110 (1958); and S. Chandrasekhar, *Hydrodynamic and Hydromagnetic Stability* (Oxford University Press, 1961), chapter II.

[Back to the index](README.md)

## S31 — Rayleigh–Bénard: rolls appear at a critical Rayleigh number

**Statement.** A horizontal layer of depth $d$ whose floor is hotter than its ceiling by $\Delta T$ is described by two numbers, the Rayleigh number and the Prandtl number,

$$Ra = \frac{g\,\alpha\,\Delta T\,d^3}{\nu\,\kappa} ,\qquad Pr = \frac{\nu}{\kappa} ,$$

with $g$ gravity, $\alpha$ the thermal expansion coefficient, $\nu$ the kinematic viscosity and $\kappa$ the thermal diffusivity. The layer at rest is stable while $Ra < Ra_c$ and unstable to rolls of horizontal wavenumber $k_c$ above it. $Ra_c$ depends on the walls and on nothing else:

| floor and ceiling | $Ra_c$ | $k_c d$ |
|---|---|---|
| rigid (no slip) | 1707.762 | 3.117 |
| free (no shear) | $\tfrac{27}{4}\pi^4 = 657.511$ | $\pi/\sqrt2 = 2.221$ |

Between free walls everything is known in closed form. A disturbance of wavenumber $k$ neither grows nor decays at

$$Ra(k) = \frac{(\pi^2 + k^2)^3}{k^2} ,$$

and at any Rayleigh number it grows as $e^{\sigma t}$ with $\sigma$ the larger root of

$$(\sigma + Pr\,K^2)(\sigma + K^2)\,K^2 = Ra\,Pr\,k^2 ,\qquad K^2 = \pi^2 + k^2 .$$

Below the threshold the heat crossing the layer is the conducted $\kappa\,\Delta T/d$ per unit area (Nusselt number $Nu = 1$); once the rolls turn they carry heat too and $Nu > 1$.

**Assumptions and where they break.** The Boussinesq approximation: density changes matter only in the weight of the fluid, and $\nu$, $\kappa$, $\alpha$ are constants; it fails for a deep gas layer or a large $\Delta T$. The layer is unbounded sideways (the model is periodic); side walls raise the threshold. Floor and ceiling are held at fixed temperatures. The critical values are for the onset only: they say nothing about how strong the rolls become. The time-stepping model is two-dimensional, so it shows rolls and cannot show the hexagons of Bénard's own experiment (which were driven by surface tension, not buoyancy), nor the three-dimensional and time-dependent motions that replace steady rolls at Rayleigh numbers many times critical. The closed-form growth rate holds between free walls; between rigid walls there is no closed form, and the value 1707.762 is itself the root of a transcendental equation.

**Derivation.** Write the temperature as the conduction profile plus a disturbance, $T = 1 - z + \theta$, and the velocity through a stream function, $(u, w) = (\partial_z\psi, -\partial_x\psi)$, with vorticity $\omega = \nabla^2\psi$. The Boussinesq equations (S01 with a buoyancy force and a heat equation) become, in the units above,

$$\partial_t\theta + \mathbf u\cdot\nabla\theta = w + \nabla^2\theta ,\qquad \partial_t\omega + \mathbf u\cdot\nabla\omega = Pr\,\nabla^2\omega - Ra\,Pr\,\partial_x\theta .$$

For a small disturbance $w = W(z)\cos kx\,e^{\sigma t}$, $\theta = \Theta(z)\cos kx\,e^{\sigma t}$ the products drop out. Pellew and Southwell proved that $\sigma$ is real, so the layer changes from stable to unstable through $\sigma = 0$, where ($D = d/dz$)

$$(D^2 - k^2)^2\,W = Ra\,k^2\,\Theta ,\qquad -(D^2 - k^2)\,\Theta = W ,$$

with $\Theta = W = 0$ on both walls and $DW = 0$ (rigid) or $D^2W = 0$ (free). Between free walls $W = \sin\pi z$ satisfies everything and gives the curve $Ra(k)$ above; its minimum is at $k^2 = \pi^2/2$. Keeping $\sigma$ in the same substitution gives the quadratic for the growth rate. Between rigid walls the solution is a sum of three hyperbolic and trigonometric functions and the lowest point of $Ra(k)$ has to be found numerically (Reid and Harris; Chandrasekhar's table III).

The code solves both problems without using these results. *Linear stability*: $W$ and $\Theta$ live on $n$ equal intervals across the layer. $k^2 - D^2$ becomes a three-diagonal matrix and $(D^2 - k^2)^2$ a five-diagonal one, with the point beyond a wall mirroring the first point inside it (same sign for a rigid wall, opposite sign for a free one); both are symmetric and positive definite. The two equations combine to $W = Ra\,k^2\,(D^2 - k^2)^{-2}(k^2 - D^2)^{-1}W$, so $1/Ra$ is the largest eigenvalue of that product, found by the power method with one solve of each band matrix per iteration. A golden-section search over $k$ finds the lowest point, and since the differences are second-order, the results on $n$ and $n/2$ intervals are extrapolated to zero spacing. *Time stepping*: the two equations above on a grid periodic in $x$, second-order differences, Arakawa's Jacobian for $\mathbf u\cdot\nabla$ (A. Arakawa, *J. Comput. Phys.* 1, 119–143, 1966), Heun's method in time, and a direct solve of $\nabla^2\psi = \omega$ (a sine transform across the layer, then one periodic three-point system per sine mode). On a free wall $\omega = 0$; on a rigid wall $\omega = 2\psi_1/\Delta z^2$ from the first point inside (A. Thom, *Proc. R. Soc. Lond. A* 141, 651–669, 1933). The growth rate is read from the share of $\cos(2\pi x/L)\sin\pi z$ in the temperature after the decaying part of the seed has died away.

![Marginal Rayleigh number against wavenumber: between rigid walls (blue) the curve has its lowest point 1708 at k = 3.12; between free walls the computed curve (orange) lies on the exact one (red) with its lowest point 657.5 at k = 2.22](figures/benard-marginal.svg)

![Growth rate of the rolls against Rayleigh number: between free walls the time-stepping model (blue) follows the dispersion relation (red) through zero at 657.5; between rigid walls (green) it crosses zero near 1708](figures/benard-growth.svg)

![Nusselt number against Rayleigh number over its critical value: exactly 1 below the onset for both kinds of wall, rising steeply above it](figures/benard-nusselt.svg)

**Code.** `benard_marginal` (the marginal Rayleigh number at one wavenumber) and `benard_onset` (its lowest point) for the linear problem; `benard_init`, `benard_seed`, `benard_dt` and `benard_step` (the time-stepping model), `benard_mode` (the amplitude of one pair of rolls) and `benard_nusselt` (the heat crossing the floor) in `src/benard.c`.

**Tests.** `test_rigid_walls_onset_at_1708` in `tests/test_benard.c`: on 128 intervals the critical Rayleigh number between rigid walls is within ${}10^{-3}$ of 1707.762 (and so well within the 10 % of 1708 that the issue asks for) and the critical wavenumber within ${}10^{-3}$ of 3.117; the marginal curve is more than 10 % higher at $k = 2$ and at $k = 4.5$. `test_free_walls_follow_the_exact_curve`: between free walls the critical Rayleigh number is within ${}10^{-4}$ of $27\pi^4/4$, the wavenumber within ${}10^{-3}$ of $\pi/\sqrt2$, and at $k$ = 1, 2, 3, 4, 5 the marginal value is within ${}10^{-3}$ of $(\pi^2+k^2)^3/k^2$ and the rigid-wall value at least 1.2 times higher. `test_rolls_grow_at_the_linear_rate`: on a 32 × 16 grid one period long ($L = 2\sqrt2$, free walls), for $Ra$ = 400, 900, 1500 and $Pr$ = 0.7, 3, the growth rate measured between $t = 0.3$ and $0.5$ is within 2 % of the root of the quadratic (it is negative at 400); 5 % below $27\pi^4/4$ the rolls decay and 5 % above they grow. `test_rolls_appear_past_1708_between_rigid_walls`: on a 32 × 16 grid of length $2\pi/3.117$ with rigid walls the rolls decay at 0.9 × 1707.762 and grow at 1.1 × 1707.762, and the Rayleigh number at which the straight line through the two rates crosses zero is within 5 % of 1707.762. `test_convection_carries_extra_heat`: at half the critical Rayleigh number a seed of amplitude 0.05 dies and $Nu$ returns to 1 within ${}10^{-3}$; at three times critical $Nu$ settles between 1.5 and 6 and changes by less than 1 % between $t = 1.5$ and $2$. `test_rejects_bad_input`: a wavenumber of zero, too few or too many levels, an odd level count for the search, a layer of zero length, a negative Rayleigh number, a Prandtl number of zero and a time step that is not positive are refused. All comparisons fail on NaN. Measured: `benard-rigid-ra` = 1707.7598 on 128 intervals (1.3e-6 from 1707.762) and `benard-rigid-ra-32` = 1707.29 on 32; `benard-rigid-k` = 3.11637, which agrees with the tabulated 3.117 to its four figures; `benard-free-ra` = 657.51135 against 657.51136 and `benard-free-k` = 2.22142 against 2.22144; `benard-marginal-free` = 1.4e-4 at worst; `benard-growth` = 1.5 % at worst on 32 × 16 and `benard-growth-48` = 0.9 % on 48 × 24; `benard-march-onset` = 1677 on 32 × 16 (1.8 % low) and `benard-march-onset-48` = 1696 on 48 × 24 (0.7 % low); `benard-nu-below` = 1 to twelve digits and `benard-nu-3` = 2.261 with rigid walls, unchanged between $t = 1.5$ and $2$. Because the time-stepping model's own threshold on the 32 × 16 grid is 1677, the rigid-wall curve of the third figure is already a little above 1 at $Ra = Ra_c$.
