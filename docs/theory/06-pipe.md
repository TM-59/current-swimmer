# 6. Through a pipe: Hagen–Poiseuille flow

Steady laminar flow through a long straight pipe of circular cross-section, the textbook case where the Navier–Stokes equations of S01 have an exact solution. This page is a separate solver, `src/pipe.c`; the pool, the swimmer, Upstream and the wake of page 5 are unchanged. Units: the reference radius $R_0 = 1$, the dynamic viscosity $\mu = 1$ and the pressure drop per length $G = \Delta P / L = 1$, so speeds are in $GR_0^2/\mu$ and flow rates in $GR_0^4/\mu$. The derivation follows Bird, Stewart & Lightfoot, *Transport Phenomena*, 2nd ed. (Wiley, 2002), section 2.3, "Flow through a circular tube".

[Back to the index](README.md)

## S27 — Hagen–Poiseuille: a parabolic profile and Q ∝ R⁴

**Statement.** Fully developed laminar flow of a Newtonian fluid of dynamic viscosity $\mu$ through a pipe of radius $R$, driven by a pressure drop $\Delta P$ over a length $L$, has the axial speed

$$u(r) = \frac{\Delta P}{4\mu L}\,\left(R^2 - r^2\right),$$

a paraboloid with its maximum $u_{max} = \Delta P R^2/(4\mu L)$ on the axis and $u = 0$ at the wall. The volume flow rate is

$$Q = \int_0^R 2\pi r\,u(r)\,dr = \frac{\pi\,\Delta P\,R^4}{8\mu L},$$

so halving the radius cuts the flow to one sixteenth at the same pressure drop.

**Assumptions and where they break.** The flow is steady, axisymmetric and fully developed (the profile does not change along the pipe: far from the entrance, beyond an entrance length of roughly $0.06\,\mathrm{Re}\,D$). The fluid is incompressible and Newtonian with constant viscosity. The wall is rigid with no slip. The flow is laminar: in real pipes it turns turbulent above a Reynolds number $\mathrm{Re} = \rho \bar u D/\mu$ of about 2300, and the law no longer holds. The code solves only the radial balance below; it does not test the laminar limit.

**Derivation.** With $u = u(r)$ only, continuity holds and the convective term $(\mathbf u\cdot\nabla)\mathbf u$ vanishes, so the axial momentum equation reduces to a balance of pressure and viscous stress, $\frac{1}{r}\frac{d}{dr}\!\left(r\,\mu\frac{du}{dr}\right) = -G$ with $G = \Delta P/L$. Integrating once, $r\,\mu\,u' = -Gr^2/2 + C_1$; a finite shear on the axis needs $C_1 = 0$. Integrating again with $u(R) = 0$ gives the paraboloid. The flow rate follows from $\int_0^R 2\pi r (R^2 - r^2)\,dr = \pi R^4/2$.

The code integrates the same balance with finite volumes: $n$ rings of width $\Delta r = R/n$, the speed stored at the ring centres $r_i = (i + \tfrac12)\Delta r$, the shear flux $r\mu\,du/dr$ by central differences on the ring faces, no flux through the axis, and $u = 0$ on the wall half a ring beyond the last centre. The resulting tridiagonal system is solved directly (Thomas algorithm). For the interior faces central differences of a quadratic are exact; the only discretisation error is the one-sided difference at the wall, of relative size about $\Delta r/(4R)$, so the profile must match to within 2 % on a grid of 32 rings. The flow rate is the midpoint sum $Q_h = \sum_i 2\pi r_i\,u_i\,\Delta r$.

**Code.** `pipe_solve` (the finite-volume balance and its direct solve) and `pipe_flow_rate` (the midpoint sum for Q) in `src/pipe.c`.

**Tests.** `test_parabolic_profile` in `tests/test_pipe.c`: on 32 rings every ring-centre speed lies within 2 % of $u_{max}$ of the paraboloid (at least 32 rings compared). `test_flow_rate_fourth_power`: for $R/R_0$ = 0.25, 0.5, 0.75, 1, 1.5 and 2 the computed $Q$ matches $\pi G R^4/(8\mu)$ within 2 %, and $Q(R)/Q(R_0)$ matches $(R/R_0)^4$ within 2 % (at least 6 radii). `test_flow_rate_linear_in_drive`: $Q$ doubles with $G$ and halves with $\mu$ within 2 %. `test_rejects_bad_spec`: fewer than 2 rings or a non-positive radius or viscosity is refused. All comparisons fail on NaN.
