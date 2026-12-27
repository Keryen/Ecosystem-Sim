# Coding standards

Base: Epic's C++ coding standard for the engine version in use (5.9). The rules below are written in my own words; studio-specific process (Perforce shelves, Swarm reviews) does not apply here.

## C++
- A function does only what its name says. Keep public interfaces small.
- Prefer clear names over comments.
- Prefer a longer function body to many small functions: extract a function only when several places call it or it needs a test of its own, not to give a few lines a name; a short comment over the block does that.
- Keep comments short: one line where possible, only what the code can't say. Long comments go unread. Related plain fields (not UPROPERTY) may share one comment above the group.
- Write comments for someone who reads the code for the first time (Enrique): plain sentences that say what the thing is or does, with the same words for the same thing in every file. No reference to chats, reviews, decisions or how the code came to be.
- Say "agent" in comments, tooltips, log texts, the debug view and code names; the user guide says "creature" and explains the word agent once, at its start (Enrique, 2026-12-27). Test names and helpers written before keep "creature".
- Comment lines are at most 120 columns, a tab counting as 4. A longer comment breaks at a sentence or clause boundary into lines of similar length, never leaving one or two words alone on the last line; a one-line `/** */` that doesn't fit becomes a block. Code lines have no limit.
- A module's comments describe only that module. No mentions of other modules, the sample content (rabbits, species, the debugger) or milestones, even as examples; the coupling should not exist even conceptually. Tests may use sample-like fixtures.
- Comments, tooltips, warnings and errors state the rule, never a specific example of it (Enrique): no sample tags, reasons, values or situations, no "such as" or "for example". In comments they are filler that does not help understand the code; in warnings and errors they can mislead. Examples belong in the guides. Test descriptions may describe their own scenario.
- `const` for every value that doesn't change: locals, parameters, pointers whose target doesn't change. Make methods const when possible; prefer static when a function uses no members and never will. Exception: no const member variables (they block move construction).
- Use immediately invoked lambdas to keep complex initialisation const.
- Name complex conditions with const bools instead of nesting them in one expression. Avoid long call chains; store intermediate results.
- No bare `true`/`false` or magic numbers in calls when the meaning isn't obvious; prefer enum classes.
- Initialise members in the header, not in constructors.
- Member order: public types and constants, then public functions, then private functions, then private data.
- `auto` only when the type is obvious from context (and for structured bindings).
- Explicit lambda captures, never default capture.
- Pass ownership by value plus `MoveTemp`; use view types (`FStringView`) when only reading.
- `static_cast`, not C casts. Use `TNumericLimits` instead of `FLT_MIN`.
- Avoid mutable globals and singletons.
- No `using namespace` at file scope.
- Anything only one class uses lives in that class (a static member, private when its tests allow it), not in a namespace or file of its own. A namespace holds free functions or constants that several types share, or a stateless system working on plain structs, named after that system; a module's log category is declared in the module's own header.
- Debug, validation and logging code behind macros so it can compile out.
- No `FORCEINLINE`/`LIKELY` unless profiling proves it matters.
- A blank line after the closing brace of a `for`, `while` or `if` block when more code follows, so a function does not read as one paragraph. No blank line is needed before a loop or `if` when the line above sets up what it uses (a variable it fills or reads).

## Unreal
- Use reflection only when needed: prefer native structs; a UCLASS deriving directly from UObject is a red flag (consider instanced structs).
- No "just in case" Blueprint exposure. Comment every UPROPERTY/UFUNCTION (the comment is the editor tooltip).
- Clamp every edited number to what it means (Enrique): a score, fraction or percentage `ClampMin = "0", ClampMax = "1"`; a distance or duration `ClampMin = "0"` with its `Units`; a divisor or cost above 0. The tooltip states the range. The clamp only guards the details panel, so code that cannot accept a value outside it still refuses it (see Errors and misuse).
- The `Category` of every property and function starts with `EcoSim|` (Enrique), so the plugin's settings stand apart from the engine's in the editor. The `Categories` metadata is something else: it filters gameplay tags.
- Component classes are named `U...Component`, and only created when justified.
- Don't abuse Tick; use callbacks/events.
- Use `TObjectPtr` in headers instead of raw UObject pointers.
- Asset validation reports problems without crashing the editor (no `check` on user-editable data in editor code).
- No hardcoded paths, no `ConstructorHelpers` outside editor-only code.
- No "Engine" in our function or type names: name what it builds or does after the type involved (`MakeAIMoveRequest`, not `MakeEngineRequest`).
- Variable names keep the word that says what the value is: don't cut `Id`, `Handle` or `Component` when the short name could mean the thing itself (`MoveId`, `MoveEffectHandle`, `TargetHandle`). Well-known acronyms are fine (`ASC` for the Ability System Component).
- Never construct `FName` from strings at runtime; use `static const FName` (and native gameplay tags).
- Floats are treated as valid numbers: no NaN checks. A NaN comes only from a bug upstream (0/0, normalising a zero vector), and is fixed there.
- `CastChecked` when the type is known; avoid repeated casts; `TWeakObjectPtr` only when needed; don't call `IsValid()` and `Get()` back to back.
- Use `EndPlay` as the counterpart of `BeginPlay`; destroy only actors you own.
- A .cpp whose header includes a `.generated.h` includes the matching `.gen.cpp` with `UE_INLINE_GENERATED_CPP_BY_NAME`, after the other includes.
- Report garbage-collection references in code (`AddReferencedObjects`). UPROPERTY is for settings shown in the editor, exposed to Blueprint or needed for debugging, never only to keep an object alive. Exception: inside instanced structs (actions and their instance data), mark object pointers `UPROPERTY()`, since `FInstancedStruct::AddStructReferencedObjects` reports only reflected properties.

## Errors and misuse
- When code must not be called in some state, refuse the call (an ensure, then do nothing or fail) and state the rule where callers look. Don't add machinery that makes the misuse work.
- Ensure and log messages are short, start with the module (`EcoSim:`), and name what is wrong: the action, fact, goal or need.
- An ensure fires once per session, so every ensure also logs a warning, every time its check fails; tests fail on that warning once the ensure is used up. Where a caller already warns with more detail each time (the executor for `FEcoActionResult::Failed`), that warning counts.
- Mistakes in designer data log a warning without an ensure.

## Tests
- Write the test first and see it fail for the right reason. For a risky change (CLAUDE.md, Testing), check it with hand mutations, noted in the commit.
- Declare tests with `IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST` and the module's `FTestBase` (`EcoSimTests::FTestBase`, `EcoPlannerTests::FTestBase`): an unexpected warning fails the test, so a warning that fires when it shouldn't, or too often, is caught. An engine warning that is normal in a test world is expected, with a comment saying why. Any warning logged while a test runs counts against it, from any system or thread, including one in the frame after `RunTest` returns; when a test fails on a warning, read its category in the log before blaming the test.
- Check warnings with `AddExpectedMessagePlain`; its count is exact. Swallow ensures with `FEnsureScope` and never count them: they fire once per session, so a second run in the same editor would fail.
- After a mutation, restore the file and touch it, or the build skips it as unchanged.

## Files and commits
- Every source file starts with `// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.` The plugin's `CreatedBy` is the handle "Keryen".
- Includes in alphabetical order, with quotes. The generated header is last in a .h; the matching header is first in a .cpp.
- No commented-out code, `#if 0` blocks or empty stub functions in commits.
- No compiler warnings in the plugin's code: fix a warning in the change that brings it, or in the next commit if it was missed, never later. Warnings stay warnings in the build (no warnings as errors), so that a release still compiles on a newer engine that deprecates an API we use.
- TODOs as `// TODO(name) - reason`, with a specific date or event if it's "later".
- Small, incremental commits.
- Inclusive language (allow list/deny list, primary/secondary).
