# M2: agent component and needs

Drafted by Claude; decisions chosen by Enrique on 2026-12-03. Sources: Graham, An Introduction to Utility Theory, and Lewis, Choosing Effective Utility-Based Considerations (read by Enrique); Graham, Efficient, Event-Based Simulations (re-read by Claude on 2026-12-03). Graham's Practical Utility AI talk, watched by Enrique on 2026-12-03: its 0.5 anchor is tuning advice for when considerations are combined, so nothing in the needs code depends on it.

## Design note (what and why)

- **Needs live outside the actor.** Each creature's needs are a plain struct owned by the EcoSim world subsystem; the one agent component holds a handle to it. Why: ecological state must outlive the actor (off-screen creatures, M8 tiers, later save/load), and the subsystem, not a per-actor Tick, updates agents.
- **A need is a deficit from 0 to 1.** 0 is satisfied, 1 is desperate, so a higher value always means more priority and every curve reads "more value, more urgent".
- **Needs change without a tick.** A need stores its value at its last change and its rate, and is evaluated when read: value now = clamp(value + rate × (now − time of last change), 0, 1). A write (an action satisfying the need, a rate change) first folds in the value now. Time is simulation time in seconds, as a `double`, read through one subsystem function; for now it is the world's game time (settled 2026-12-03, see below). Why: no per-creature update cost, correct for off-screen creatures, and the time until a need crosses a threshold is simple arithmetic, which is what Graham's event queue needs to schedule a callback instead of polling (p3–6). The queue itself is not built now; the replanning-triggers task decides whether a need crossing a threshold should wake the creature.
- **One curve, on urgency.** The value changes linearly; designers set the rate as seconds from satisfied to desperate. Urgency is the need's curve evaluated at its value, 0 to 1. A curve over time feeding an urgency curve would be two curves composed; one covers the same shapes, stays readable, and keeps the time to a threshold closed-form.
- **Unreal curves.** `FRuntimeFloatCurve` (Engine, `Curves/CurveFloat.h`): drawn inline in the species asset or shared as a `UCurveFloat`, evaluated with `GetRichCurveConst()->Eval`. Mapping custom input and output ranges onto a curve, or our own curve types, wait until a need asks for them.
- **Defined in the species asset.** `FEcoNeedDefinition`: a tag under `Need.*`, the urgency curve, seconds to desperate, the starting value. The rate is copied into each creature's state, so M4 traits and genes can change one creature's rate without touching the asset (Evans). Needs never become planner facts; they only decide which goal wins (next task).
- **Satisfying a need takes an amount.** Per Evans 2011, the amount should come from the same data that scored the resource, so the debugger can compare predicted with actual; settled in the context-costs task.
- **Done when:** plain automation tests in EcoSim, without a world, cover the need maths (value at a time, writes, urgency, time to a threshold); every need property has a designer tooltip; docs/guide/ has the Needs page; the minimal debug view task shows needs by tag name.

## Settled (2026-12-03, Enrique)

1. Need values in subsystem-owned plain structs; the component holds a handle.
2. A need is a deficit: 0 satisfied, 1 desperate.
3. Evaluated on read from (value, time, rate); add a tick only if a need turns out to require one.
4. Unreal curves now; custom input and output mapping or custom curve data later if worth it.
5. EcoSim's module dependencies are reviewed later, as its needs show.

## Settled (2026-12-03, Enrique, after the planning-chat audit)

6. `Reduce` clamps the stored value to 0-1, so a negative amount raises a need (a scare) without leaving the range.
7. The clock is the world's game time behind `UEcoSimSubsystem::GetTimeSeconds()`; a separate simulation clock only if a later milestone needs a speed or step that world time cannot give. Tooltips say "simulation time".
8. No default constructor on `FEcoNeedState` until a container or save path needs one.
9. Time to desperate is set in seconds (`SecondsToDesperate`, default 180, minimum 1, `Units = "Seconds"` metadata), not hours: with the clock following world time, hours would make needs far too slow for play, and seconds match the clock and the rate with no conversion.
