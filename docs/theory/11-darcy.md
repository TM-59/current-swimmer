# 11. Darcy's law: water seeping through a porous bed

[Back to the index](README.md). A separate model, `src/darcy.c`; the pool and the other pages do not use it.
Reference: J. Bear, _Dynamics of Fluids in Porous Media_ (Dover, 1988), chapters 5 to 7; the seepage
under a dam after P. Ya. Polubarinova-Kochina, _Theory of Ground Water Movement_ (Princeton, 1962).

## S33 — The flux is k/μ times the pressure gradient, and a dam's seepage follows from it

**Statement.** Through a bed of permeability $k$ a fluid of viscosity $\mu$ seeps with the flux (volume per area and time)

$$\mathbf q=-\frac k\mu\nabla p,\qquad\nabla\cdot\mathbf q=0,$$

$p$ being the pressure without its weight part. A column of length $L$ under the pressure difference $\Delta p$ passes
$q=(k/\mu)\Delta p/L$; layers in a row act like resistances, $L/k=\sum L_i/k_i$. Under a dam with a flat
base of width $2b$ on a bed of depth $T$ over rock the seepage per unit length of the dam is

$$Q=\frac{k\,\Delta p}\mu\;\frac{K(m')}{2K(m)},\qquad m=\tanh\frac{\pi b}{2T},\quad m'=\sqrt{1-m^2},$$

with the complete elliptic integral $K$ of modulus $m$.

**Assumptions and limits.** Slow flow, Reynolds number of the pores below about 1; faster flow loses pressure to
eddies too and the line bends. The bed is saturated, rigid and, for the formula, uniform. The flux is an average
over many pores, not the speed of a water particle, which is larger by one over the porosity.
The pressure gradient is infinite at the two edges of the base, where real dams carry a cut-off wall.

**Derivation.** In each pore the flow is S27's: speed in proportion to the pressure gradient over the viscosity.
Averaging leaves one constant of the bed, $k$, with the dimension of an area. With incompressibility the pressure obeys
$\nabla\cdot(k\nabla p)=0$. For the dam, the map $\tanh(\pi x/2T)$ takes the bed to a half plane in which the open
ground lies outside $\pm m$; a second map to a rectangle turns the flow into a uniform one, and the ratio of its
sides gives $K(m')/2K(m)$. The code does not use the map: it balances the fluxes of square cells, with the
harmonic mean of the permeabilities on a face, and solves the balance by conjugate gradients.

![Flux against the pressure gradient for three permeabilities: straight lines of the slope k/μ](figures/darcy-flux.svg)

![Seepage under a dam against the half width of its base: 20 and 40 cells per depth approach the elliptic integrals from below](figures/darcy-dam.svg)

**Code.** `darcy_init`, `darcy_solve` and `darcy_flow` (the cells) and `darcy_dam_formula` (the elliptic integrals by the
arithmetic–geometric mean) in `src/darcy.c`. `./current-swimmer --seep` shows the ground under a dam.

**Tests.** `tests/test_darcy.c`. `test_flux_is_linear`: a column under five pressure differences, for three pairs of $k$ and $\mu$:
the fitted slope of flux against gradient is $k/\mu$ within ${}10^{-8}$ and every point lies on the line within ${}10^{-8}$.
`test_layers`: three layers of permeability 1, 0.1 and 5 pass the flux of the summed resistances within ${}10^{-8}$.
`test_dam`: for $b/T$ = 0.25, 0.5 and 1, 40 cells per depth, the seepage is within 2 % of the formula, and
half the cell size reduces the error by at least a factor 1.6. `test_balance`: what enters leaves within ${}10^{-8}$, also with patches of clay in the bed.
`test_invalid_beds` checks the refusals. Measured: `darcy-slope` and `darcy-dam`.
