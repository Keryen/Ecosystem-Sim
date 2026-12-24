# Playground: a switch for remembering water

Asked by Enrique on 2026-12-22, after comparing the playground with the December target decisions. Playground only (`docs/playground/`), not the plugin.

## Design note (what and why)

- **What:** a rule, "Animals remember water" (`rules.waterMemory`), on by default. Off, a thirsty animal only knows the water in its sight; on, it walks back to the last water it went to, as it always has.
- **Why:** the playground's animals had a memory the plugin's creatures don't: M2's target selector only considers targets within `Sense Range`, plus the plan's current target (m2-context-costs.md, 9b and 9c). The switch shows what that memory is worth to the food web.
- **What it showed:** with the default settings, seeds 1 to 80 and 30 simulated minutes, every species survived in 74 worlds with the memory and in 61 without it; only boars, foxes and wolves died out. A lead for M5, not a result for Unreal: whether creatures should remember water, or sense it from farther away.
- **Only the choice is switched.** Animals keep noting the water they go to while the rule is off, so switching it on again in a running world works at once.
- **Done when:** a run with the default settings gives the same results as before the change (same summaries for the same seeds), and the switch works in the page, saved settings and links.
