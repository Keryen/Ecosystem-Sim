# M2.16 At the target, without a tag

Settled on 2026-12-25: Enrique wants the arrival fact without its tag, to keep the setup simple, and took Option 1 on both questions. Replaces the `Arrival Fact` setting of M2.5.2.6 (m2-costs.md). Source checked by Claude on 2026-12-25: Orkin, Three States and a Plan (F.E.A.R.'s planner has one built-in `AtNode` variable that its Goto action satisfies; no designer names it).

## Design note (what and why)

- Today a designer links a walk to what is done there with a tag: the walk's Arrival Fact, repeated in the other action's Preconditions True, and grouped with the other places in Exclusive Fact Groups. Forget the precondition and the agent drinks from afar, with no message.
- The planner needs to know whether the agent is at its target. It does not need the designer to name that: the Target Kinds of both actions already say which target.
- After this change, `FEcoAgentPlanning::Build` makes one fact per set of Target Kinds that an action is done at. A walk to that set makes it true, and the actions done there need it.
- The behaviour stays the same: when the fact is set, where `IsAt` is asked, how plans change on the way.

## What happens in each situation

| Situation | What happens |
|---|---|
| A walk and a drink name the same Target Kinds | The planner puts the walk first, or skips it when the agent is already at the chosen target |
| An action has Target Kinds that no walk of the agent goes to | It can only be done where the agent already stands; the log warns when the agent is added |
| A walk goes to a target where no action is done, and has no effect of its own | No plan can use it; the log warns when the agent is added |
| A plan goes to two places | Walking to one counts as leaving the other. If they are side by side, the second walk ends at once |
| The agent stands at two chosen targets at once | It is at both, as today |
| The set was not looked for, or no target was chosen | It is not at the target, as today |
| An action has no Target Kinds | It is done anywhere, as today |

## Rules

1. The walk says in C++ that it goes to its target (`GoesToTarget`). Any other action with Target Kinds is done at the target, unless it says that it works from afar (`WorksFromAfar`, Question 1).
2. Two actions share a target only with exactly the same Target Kinds, as today.
3. These facts count towards the limit of 64, as the tags do now. They have no tag and no name; the debug view shows "(at its target)" beside the kinds.
4. Leaving the other places is automatic, so places need no Exclusive Fact Group. Only a walk to a target counts as leaving them, not an action that moves the agent without one (open-questions.md). The groups stay for other facts.

## Settings and debug view

One setting fewer on Move To Target, one precondition fewer on each action done at a target, and usually no Exclusive Fact Groups. In the debug view, "(at its target)" next to the kinds replaces both "at it" after the target and the line with the fact's tag. It is what the planner counts: whether the agent is at the target last chosen or, from the end of a walk until the next re-score, at the one the plan holds. It can stay until the next re-score after the agent leaves, and it is never shown for kinds that no action is done at. So it stands beside the kinds, not beside either target, in a colour nothing else on the line uses.

## Questions

**Question 1. An action that works on a target from afar** (throw at it, call to it). None exists today.
- Option 1 (Claude's lean): a C++ action says so by overriding a function; no setting until a built-in action needs one.
- Option 2: a checkbox on every action with Target Kinds. Ready for any case, but one more thing to understand, and to get wrong.

**Question 2. Goals and preconditions that name a place** ("be at the nest", "not at the water"). They work today through the tag, and the guide advises against such goals.
- Option 1 (Claude's lean): they go. An agent goes to a nest because an action is done there, such as resting. The one case where targets are looked for before scoring goes too (m2-target-selection.md, Question 1).
- Option 2: the tag stays as an optional setting for them. Nothing is lost, but there are two ways to say the same thing.

## Pieces

- M2.16.1 The fact per set, made in `Build`, beside the tag. Until M2.16.4 the guide still describes the tag.
- M2.16.2 The tag goes: Move To Target, the scenarios' rabbit, the lookup before scoring (Question 2).
- M2.16.3 The debug view.
- M2.16.4 Guides: Actions, Targets, A first creature and the C++ page.

An agent set up before this change must drop the old tag from its Preconditions True: nothing would make it true, so the action could never be used. That meant the local check maps and the tests; both are done.

## Left out

- Choosing between targets, and when they are looked for: unchanged.
- The rest of M4's validation (open-questions.md).
