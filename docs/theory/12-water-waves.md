# 12. Water waves: long ones outrun short ones

[Back to the index](README.md). A separate model, `src/waves.c`; the pool and the other pages do not use it.
Reference: H. Lamb, _Hydrodynamics_ (6th ed., Cambridge University Press, 1932), chapter IX, articles 227 to 229.

## S34 — ω² = gk tanh(kd)

**Statement.** A small wave of wavenumber $k$ on water of depth $d$ has the frequency and the speed

$$\omega^2=gk\tanh(kd),\qquad c=\frac\omega k=\sqrt{\frac gk\tanh(kd)}.$$

On deep water ($kd\gg1$) $c=\sqrt{g/k}$: the longer the wave, the faster. On shallow water ($kd\ll1$) every wave has
the same speed $\sqrt{gd}$, which no wave exceeds. A splash holds all lengths, so it draws itself out into a train
with the long waves in front.

**Assumptions and limits.** The height is small against the length and the depth, the water has no viscosity and no
rotation, and there is no surface tension: waves shorter than about 1.7 cm on real water are ripples, for which
shorter is faster. The bottom is flat. Steep waves are a little faster (Stokes) and break in the end.

**Derivation.** Without rotation the velocity is $\nabla\varphi$ with $\nabla^2\varphi=0$ in the water. The surface moves with the
water, $\eta_t=\varphi_z$, and carries no pressure, $\varphi_t=-g\eta$; at the bottom $\varphi_z=0$. For $\cos kx$ Laplace's equation leaves
$\varphi\sim\cosh k(z+d)$, so $\varphi_z=k\tanh(kd)\,\varphi$ at the surface, and $\eta_{tt}=-gk\tanh(kd)\,\eta$.

The code does not contain the tanh. It balances the flow of a grid of cells from the bottom up, wave by wave,
which gives the vertical speed of the surface that belongs to a given $\varphi$ on it; the answer to a single
raised node is stored once as a row of weights. The surface is then advanced in time by turns, first $\varphi$, then $\eta$.

![Speed against kd: the timed waves lie on the square root of tanh, between the shallow and the deep limit](figures/waves-speed.svg)

![A splash after 2 and 4 seconds: a long low wave in front, shorter and higher ones behind](figures/waves-splash.svg)

**Code.** `waves_init` (the weights), `waves_step`, `waves_energy` and `waves_mode` (the share of one wave) in `src/waves.c`, with
`waves_speed` for the formula. `./current-swimmer --splash` drops a stone.

**Tests.** `tests/test_waves.c`. `test_phase_speed`: for $kd$ = 0.1, 0.3, 1, 3 and 6 a standing wave swings with $\omega$ within 1 % of
the relation, timed over ten zero crossings. `test_limits`: the same measured speeds are within 1 % of $\sqrt{gd}$ at $kd=0.1$ and of $\sqrt{g/k}$ at
$kd=6$. `test_long_waves_lead`: after a splash the wave of a quarter of the wavenumber has the larger phase speed at all of
four depths. `test_nothing_overtakes`: the disturbance ahead of $\sqrt{gd}\,t$ stays below 1 % of the splash
outside a margin of 1.5 for the splash itself and three widths of the front. The front is not sharp: near $k=0$ the relation is
$\omega\approx\sqrt{gd}\,(k-d^2k^3/6)$, so it is an Airy function of the width $(\sqrt{gd}\,d^2t/2)^{1/3}$, which grows with the time. `test_conservation`: the volume holds within ${}10^{-12}$ and the energy within 1 % over 2000 steps.
`test_invalid_waters` checks the refusals. Measured: `waves-speed-0.1`, `waves-speed-1.0` and `waves-speed-6.0`.
