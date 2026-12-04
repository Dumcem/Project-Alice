# Maintaining the TGC fork of Project Alice

The `tgc` branch is the Project Alice variant maintained for The Grand Combo
(TGC). TGC supports Victoria II 3.04 and the explicitly adopted Alice checkpoint.
Official Alice 1.3.0 remains a historical reference. Contributions to the original
mod follow the destination project's supported runtimes.
[TGC compatibility policy](https://github.com/Dumcem/The-Grand-Combo/blob/master/AGENTS.md#project-alice-compatibility-policy)

## Maintenance scope

Prioritize restoring Victoria II features used by TGC, fixing engine defects
with concrete effects on the mod, reducing mod workarounds, and making significant
simulation improvements relevant to TGC. Treat general engine maintenance as a
separate remit. Record incidental findings when they can inform a later decision.

Keep this document current by updating the applicable contracts and decisions in
place. Retain historical evidence when it supports reproducibility, regression
prevention, synchronization or an unresolved decision. Refer to Git history for
superseded material.

## Branches and synchronization

- `upstream/main` tracks `schombert/Project-Alice`. The fork's `origin/main`
  mirrors it through fast-forward updates.
- `origin/tgc` combines the official base with justified and validated TGC
  differences. Record each difference's upstream reference, rationale and
  regression evidence.
- Keep upstream contributions in independent branches such as `codex/*`.
  Integrate their verified revisions into `tgc` with traceable provenance.

For each checkpoint, fetch the official base and review changes relevant to TGC.
Integrate upstream by default and carry justified fixes across conflicts and
automatic merges. Compare equivalent upstream fixes and replace local variants
when the replacement preserves the verified behavior or improves it.

Run proportionate regressions for retained differences and their interactions.
Check scenario and save formats when a change affects persisted data or compiled
scripts. Publish the consolidated branch after validation and retain stable
references to the latest validated build and each adopted build, with the
upstream revision, build configuration, test results and checksums. Runtime adoption is a separate project decision.
Use the adopted checkpoint until a replacement is explicitly qualified and
approved.

## Adopted runtime and qualified package

The adopted engine is [`f126b642`](https://github.com/Dumcem/Project-Alice/commit/f126b642cff401e229765c1f29486eaa3ba0e616),
tagged [`tgc-checkpoint-2026-12-02`](https://github.com/Dumcem/Project-Alice/tree/tgc-checkpoint-2026-12-02).
Its official base is [`a3006d9e`](https://github.com/schombert/Project-Alice/commit/a3006d9e8d229dc52877a5dd76a6cfab230a745d),
which includes [#2362](https://github.com/schombert/Project-Alice/pull/2362).
The checkpoint combines the five TGC engine contributions listed below and uses
scenario format **193** and save format **47**. MSVC 2022 and Ninja built
`Alice`, `AliceIncremental` and `tests_project` in Windows Debug x64 and
Release SSE x64. Each build passed 46 Catch2 cases with 1,237 assertions and
46 CTest cases, including cross-fix interactions, round trips and loader rejection
of earlier standalone formats.

The adopted Windows package is `2026-12-03-f126b642-win64-sse-runtime`.
Its `BUILD.json` identifies the engine and build and its `SHA256SUMS.txt`
covers 713 payload files, including 141 generated Lua bindings. The payload
manifest SHA-256 is
`aacceac94667d84a04947111bab63a46c00d1ec51637ff87cbd1fd6bd9722598`.
The engine executable SHA-256 is
`9beedf1d9acf849102595730a540eb525504e193f9fb06c3a809dc70e98ae2a6`.
The [TGC runtime matrix](https://github.com/Dumcem/The-Grand-Combo/blob/master/docs/deployment/runtime_lab_matrix.md#alice-dumcem)
records isolated scenario generation and loading for both Alice compositions.
The [TGC deployment guide](https://github.com/Dumcem/The-Grand-Combo/blob/master/docs/deployment/local_deployment.md#operational-installations)
records the versions deployed in the separate operational root, their receipts
and rollback. This qualification covers local startup and scenario loading.

The consolidated branch includes the subsequent engine integration at
[`0deda14d`](https://github.com/Dumcem/Project-Alice/commit/0deda14dfe3a87d0ea725d5d86e756c87c3d61c1)
of the #2367 review revision `c8e7acdb`. Its build and fixture evidence is
recorded under [naval AI selection](#naval-ai-selection). The operational
package continues to use `f126b642`, which provides the earlier selector.

## Verified historical OOB candidate

The Windows candidate is [`452ce45c7eded34af972192c5fc56a497e9e0da9`](https://github.com/Dumcem/Project-Alice/commit/452ce45c7eded34af972192c5fc56a497e9e0da9).
It shares official base [`a3006d9e`](https://github.com/schombert/Project-Alice/commit/a3006d9e8d229dc52877a5dd76a6cfab230a745d)
with the adopted engine. Its development base [`08638794`](https://github.com/Dumcem/Project-Alice/commit/086387940f450da9cf9638dc6694b821546031f0)
already includes the [naval AI review revision `c8e7acdb`](https://github.com/Dumcem/Project-Alice/commit/c8e7acdb3001ad2f99a335b74b36624d381c6bb3)
through `0deda14d`. The two OOB commits are documented under the engine
contracts below. The candidate commit identifies the compiled tree. The
operational checkpoint remains `f126b642`.

MSVC 19.44.35228.0 and Ninja built Debug x64 and Windows Release SSE x64.
Both configurations passed 67 selected Catch2 and CTest cases, including
the preceding naval AI changes. The national replay passed 18,220
assertions per configuration. Release SSE includes 713 files across the
engine, incremental engine, launcher, libraries, assets and metadata,
including 141 generated Lua bindings. The retained package is
`OOB-06/candidate` in the project work area and the lab input copy is
`transfer/oob06-dumcem-core/request/candidate`. Use `BUILD.json` and
`SHA256SUMS.txt` to identify and verify the whole package.

| File | SHA-256 |
| --- | --- |
| `SHA256SUMS.txt` | `2c38986c12564c25604f331cf7ab8b33de9ab092083a9e848c9030f9daeb3a47` |
| `Alice.exe` | `25b00c433af48185878d63316e19b7ead00df7a4f9e23aadb5d9cb0d3f863874` |
| `launch_alice.exe` | `b01074cb583293696d28efedc1256fb02c9e6802d5ff2b5baf33d68de6b4db1a` |

The [TGC runtime matrix](https://github.com/Dumcem/The-Grand-Combo/blob/master/docs/deployment/runtime_lab_matrix.md#alice-dumcem)
records Core deployment, scenario format 193, save format 47, serialized
OOB census and initial-window loading for session `oob06-dumcem-core`.
The candidate was generated only for Core. Timeline applicability rests on
the equivalence of the relevant inputs and prior fixtures. Evidence covers
serialized relationships and a responsive initial window. Post-load
in-memory relationships, campaign behavior and military balance remain
outside that qualification.

## Windows runtime packages

Include the generated DataContainer-Lua bindings from `assets/lua/engine`
for the same build as the executable. CMake generates them in the source tree,
and the launcher output directory can omit the subtree. For example, the
pre-qualification assembly `2026-12-02-f126b642-win64-sse` failed at startup
in `custom_ffi.lua` with uninitialized `ffi`. The adopted assembly includes
the missing bindings from the same compilation and retains the original
executables. [CMake generation rule](https://github.com/Dumcem/Project-Alice/blob/f126b642cff401e229765c1f29486eaa3ba0e616/CMakeLists.txt#L630-L639)

Verify the packaged binding inventory and hashes alongside the executable,
libraries and other assets. Generate one scenario from the assembled package in an
isolated run to check the launcher and Lua startup before qualifying it. Follow the
[TGC runtime procedures](https://github.com/Dumcem/The-Grand-Combo/blob/master/docs/deployment/runtime_lab_operations.md)
for compatibility checks on deployed compositions.

Release SSE is packaged as `Alice.exe`. When replacing engine files, set aside old
`Alice512.exe` and `AliceSSE.exe` variants that the launcher can select.
The multiplayer launch path requests `AliceSSE.exe`. Verify its executable
identity before using that path.
[Executable selection](https://github.com/Dumcem/Project-Alice/blob/f126b642cff401e229765c1f29486eaa3ba0e616/src/launcher/launcher_main_win.cpp#L244-L333)

## Upstream contributions and follow-up

For every local fix or improvement, assess whether it benefits Project Alice
independently of TGC and whether proposing it is worthwhile. Record the
recommendation and any reason to defer it. Obtain the project owner's explicit
authorization before preparing or submitting a minimal, independently testable
upstream patch.

Review submitted PRs and relevant upstream changes during normal work and at
relevant checkpoints. Track maintainer comments, change requests, CI for the
current PR head, review decisions, merges and alternative upstream
implementations. Evaluate feedback on its technical merits, apply substantiated
corrections to `tgc` and rerun affected regressions. Keep locally validated fixes
available while PRs are awaiting review, rejected, closed or otherwise unmerged.
Assess upstream acceptance and local suitability separately.

GitHub showed the five PRs open and ready for review on 4 December 2026.
The upstream CI column describes the PR head checked on that date.

| Contribution | PR head | Revision in the adopted checkpoint | Upstream CI |
| --- | --- | --- | --- |
| [Construction limits #2363](https://github.com/schombert/Project-Alice/pull/2363) | `1fd89dc0` | `1fd89dc0` | [Build Matrix](https://github.com/schombert/Project-Alice/actions/runs/46602633046) and [Build AppImage](https://github.com/schombert/Project-Alice/actions/runs/46602633040) succeeded |
| [Factory presence #2364](https://github.com/schombert/Project-Alice/pull/2364) | `4f5a62e5` | `4f5a62e5` | [Build Matrix](https://github.com/schombert/Project-Alice/actions/runs/46486111940) and [Build AppImage](https://github.com/schombert/Project-Alice/actions/runs/46486111965) require authorization |
| [Scripted naval grants #2365](https://github.com/schombert/Project-Alice/pull/2365) | `730383d1` | `730383d1` | [Build Matrix](https://github.com/schombert/Project-Alice/actions/runs/46900452961) and [Build AppImage](https://github.com/schombert/Project-Alice/actions/runs/46900452990) require authorization |
| [Battle events #2366](https://github.com/schombert/Project-Alice/pull/2366) | `f3122382` | `f3122382` | [Build Matrix](https://github.com/schombert/Project-Alice/actions/runs/46849626784) and [Build AppImage](https://github.com/schombert/Project-Alice/actions/runs/46849626429) require authorization |
| [Naval AI #2367](https://github.com/schombert/Project-Alice/pull/2367) | `c8e7acdb` | `4e58db27` | [Build Matrix](https://github.com/schombert/Project-Alice/actions/runs/47290657581) and [Build AppImage](https://github.com/schombert/Project-Alice/actions/runs/47290657566) require authorization |

The successful runs for #2363 cover compilation on Windows and Linux and Linux
AppImage packaging. The reported Catch2 and CTest evidence is from local Windows
builds. TGC script contributions are tracked in the
[TGC upstream register](https://github.com/Dumcem/The-Grand-Combo/blob/master/docs/upstream_delta_register.md).

## Engine contracts and regression evidence

### Exhausted regiment source replacement

OOB-03 fixes the damage update that previously tried to create a source
relationship for a regiment that already had one. Deleting the exhausted
POP could then leave the regiment without a source. Shared sources also
made the outcome depend on when the first regiment reached the deletion.
The [C++ fixtures](../tests/regiment_replacement_tests.cpp) reproduce
existing and missing source relationships, shared depletion, limited
replacement slots, and POP ID compaction.

The damage update debits combat and attrition against the original POPs
before resolving any source. It then processes affected regiments in
descending ID order. Each replacement must meet ordinary eligibility and
capacity and have more than one person. Replacing the DataContainer
relationship updates the regiment and POP sides. Regiments without an
eligible replacement are removed through the safe deletion path.
Distinct depleted POPs are erased after source repair, in descending ID
order to account for compaction. The common path is one linear regiment
pass. With repair, there is another linear pass, the ordinary source search
for each affected regiment, and a sort of the collected depletion entries
before deduplication. The sort is O(d log d) with O(d) temporary storage
for d depletion entries.

Commit [`78a0346a8d6a92111c55727128a50c36fed2df4e`](https://github.com/Dumcem/Project-Alice/commit/78a0346a8d6a92111c55727128a50c36fed2df4e)
includes ten focused cases with 89 assertions per configuration. The
repair is an independent upstream candidate. Recheck the upstream damage
path and run the focused regressions against the intended upstream base
before preparing a contribution with separate authorization.

### Historical order of battle preservation

Mod authors set and balance initial armies. During OOB initialization the
engine preserves ordinary and rebel sources first, then attempts to attach
the remaining national regiments to real national soldier POPs with more
than one person. An eligible POP in the owned home province takes
precedence over a national fallback. The selection compares the ratio
of commitments to base slots, then prefers a larger POP, existing engine
province order and the lower POP ID in the same province.

Only the OOB finalizer can attach regiments below the ordinary threshold or
above capacity. It applies no additional demographic ceiling. Its
diagnostics identify territorial fallback, assignments below threshold or
above capacity, and current POP load versus ordinary capacity. A regiment
without a valid source is still excluded. Existing recruitment, reinforcement
and damage rules apply once the simulation begins. Small or heavily
committed POPs can exhaust quickly and leave too few replacement slots.

Commit [`452ce45c7eded34af972192c5fc56a497e9e0da9`](https://github.com/Dumcem/Project-Alice/commit/452ce45c7eded34af972192c5fc56a497e9e0da9)
includes [C++ regressions](../tests/historical_oob_tests.cpp) for
deterministic source selection, preserved assignments, recruitment for
players and AI, damage, reinforcement and serialization. A 96-regiment
fixture exercises round-trip integrity, depletion and competition for two
ordinary replacement slots. The [verified candidate](#verified-historical-oob-candidate)
also passed the national replay and Core scenario qualification.
Discuss the initialization contract with upstream maintainers before
preparing a separate contribution. Reassess it if the upstream contract
changes or a regression affects POP links or ordinary recruitment.

### Naval construction limits

`limit_per_port` is a national construction cap for an exact class. An absent
or negative value leaves construction uncapped. Zero forbids construction.
A positive value contributes that many slots for each owned coastal province at
the class's minimum base level or above. Ownership contributes capacity,
including eligible occupied and overseas ports. The build-site command separately
checks control and overseas eligibility. Existing ships and orders use slots.
Player templates, host and AI orders must check the live state before each
enqueue. Scripted naval grants bypass construction eligibility and count in the
cap after creation. Global naval supply affects fleet logistics independently of
the class cap.
[Victoria II 3.04 evidence](https://github.com/Dumcem/The-Grand-Combo/blob/master/TGC/docs/1966_balance_audit.md#raw-values-versus-engine-applied-values) · [Implementation](../src/military/military.cpp#L1535-L1565) · [Fixtures](../tests/naval_construction_tests.cpp)

The #2363 revision `1fd89dc0` passed seven Catch2 cases with 102 assertions and
seven CTest cases in both Windows build profiles. In the consolidated checkpoint,
the combined fixtures verify the round trip, AI fallback when a class starts at
its cap, a mid-cycle cap and accounting only for accepted orders. The
[scenario checksum boundary](#scenario-and-save-compatibility) remains an engine
issue deferred separately from the cap.

### Factory presence

The official base's generic factory checks used unconditional true stubs.
The restored provincial predicate checks that province. The restored state
predicate searches provinces belonging to the actual state instance and stops at
the first factory or construction site. The scripted alias
`has_building = factory` selects state scope even from a province. The TGC
uprising predicates have a completed-factory requirement and retain their own
overlay. [Engine implementation](../src/economy/economy_stats.cpp#L1034-L1058) · [Fixtures](../tests/factory_presence_tests.cpp)

Windows Debug and Release SSE verified native scalar and vector triggers, FIF and
typed checks. A separate Release SSE audit checked 93 assertions on LLVM-generated
functions. The empty-state helper costs more than the stub. In a synthetic POP
modifier benchmark the restored helper took median times of 11.82–14.99 ns per
POP, the historical scan 12.03–19.49 ns, and the stub 3.74–3.94 ns across two
orderings. Differences against the historical scan changed sign across paired
runs. Repeated destination checks can visit the same state. Full POP cycle cost,
campaign JIT behavior and any additional reason for the earlier disablement need
targeted evidence before a further engine change.
[Historical disablement](https://github.com/schombert/Project-Alice/commit/64615ec85e8a51596f34904dd21e7256569f1d9b) · [Upstream review](https://github.com/schombert/Project-Alice/pull/2364#issuecomment-7316450652)

### Scripted naval grants

For naval `sub_unit`, `current` grants a fleet at the primary province to its
controller at execution. The `THIS`, `FROM` and mapped numerical forms use
their referenced province and the primary nation. Each valid call creates one
ship in a fresh fleet with full strength and organization. The effect bypasses
regular construction limits, cost, prerequisites and queues. Invalid input or
`current` with no national controller leaves the state intact. This includes
rebel control under Alice's separate faction relation. An inland fleet retains
its assigned location and needs a sea connection to leave it through ordinary
navigation.

Arrival updates naval range state and relevant blockable routes. New ships follow
ordinary supply and attrition rules, and the new fleet participates in class-cap
and supply totals. Fixture coverage includes occupation, delayed scopes,
spawn and round-trip data, and scripted grants counting towards the construction
cap. The standalone `730383d1` revision passed ten Catch2 cases with 377
assertions and ten CTest cases in each Windows build. The [TGC upstream register](https://github.com/Dumcem/The-Grand-Combo/blob/master/docs/upstream_delta_register.md)
tracks the script-side guards and their disposition.
[Engine implementation](../src/scripting/effects.cpp) · [Fixtures](../tests/scripted_navy_tests.cpp)

### Battle outcome events

The dispatch of `on_battle_won` and `on_battle_lost` carries the recipient
country and battle province with initially empty `FROM`. The battle event
variant keeps its signature separate from ordinary calls to the same event ID.
Pending choices and tooltips preserve the context. Battle delivery follows the
demographics worker join and precedes autosave. Ordinary and battle selections
share applicable one-time history. The battle code handles land and naval
outcomes, retreats, invalidated participants and weighted choice. The
`f3122382` revision passed 13 Catch2 cases with 464 assertions and 13 CTest
cases in each Windows build. The checkpoint's composition fixtures additionally
verify that a battle grant uses the site controller and counts against its
construction cap.
[Routing](../src/scripting/battle_event_scope.hpp) · [Fixtures](../tests/battle_on_action_tests.cpp)

Operator-specific routing still leaves effects such as `change_terrain` and
`secede_province` that need a province at the root uncovered. A national call
from the hook passes the country in `FROM`, while the 3.04 contract can also
carry the province. A broader implementation requires a concrete compatibility need and a separate mandate
with regressions for ordinary event routing, choice queues and tooltips. The
engine fixture does not establish parity for native windows in campaign.
The pre-existing parallel ordinary event scan and the wartime membership of
units left in battle after a separate peace remain distinct questions. Battle
dispatch filters participants who already lost their war role. See the
[TGC battle contract](https://github.com/Dumcem/The-Grand-Combo/blob/master/docs/event_orphan_review.md#contratto-di-fine-battaglia-in-304)
for script-level behavior.

### Naval AI selection

At official base `a3006d9e` the AI can leave the queue empty when its best
unlocked class requires a level-2 port and its only port is level 1, even with a
buildable alternative. The fork uses one class per category per cycle, ranking
by base hull with the lower class ID as a tie-breaker. The command checks each
order. Port priority, national queue admission, budget and refit are preserved.
The buildability choice precedes the selected class's budget check.
[Official selector](https://github.com/schombert/Project-Alice/blob/a3006d9e8d229dc52877a5dd76a6cfab230a745d/src/ai/ai.cpp#L515-L650) · [Fork fixtures](../tests/naval_ai_tests.cpp)

The #2367 review revision [`c8e7acdb`](https://github.com/Dumcem/Project-Alice/commit/c8e7acdb3001ad2f99a335b74b36624d381c6bb3)
tries the preferred class first and searches fallback classes incrementally,
using the minimum supply cost among unlocked classes for the category-level
budget gate. On fallback, it lazily caches the maximum owned and controlled
naval base levels for all ports and for domestic ports, only for the current
nation and cycle. It re-reads activation, ownership, control and capital each
cycle. The command still evaluates current queued orders and the available
class slots when composed with #2363. Persistent class caching would require
invalidation for scenarios, loads, scripted changes and disarmament expiry.
[Review rationale](https://github.com/schombert/Project-Alice/pull/2367#discussion_r4796862252)

With three classes and 24 ports, the review's operation model found 1 to 1
eligibility checks when the preferred class could use the first port, 49 to 25
with two classes requiring higher bases, 72 to 24 with every class requiring
higher bases,
and 25 to 26 when the preferred class was capped and a better fallback followed
another buildable one. If all classes hit their caps the bound stayed 72 checks.
Fallback can additionally read the 24 port levels. These are counts of operations.

| Scope and revision | Windows configuration | Deterministic evidence |
| --- | --- | --- |
| Standalone `c8e7acdb` | Debug x64 and Release SSE | Per build, 11 Catch2 cases with 184 assertions and 20 CTest. Includes 24 ID permutations and a repeated cycle after changes in activation, base level, control, capital and ownership. |
| `c8e7acdb` applied to the local composition `64237f527bf21aa208e711cf6cf2caa74775e037` with #2363 `1fd89dc0` | Release SSE | 10 Catch2 cases with 168 assertions and 10 CTest. Port cap, fallback and accepted orders are checked together. |
| Consolidated [`0deda14d`](https://github.com/Dumcem/Project-Alice/commit/0deda14dfe3a87d0ea725d5d86e756c87c3d61c1) | Debug x64 and Release SSE | Per build, 48 Catch2 cases with 1,376 assertions and 48 CTest, including interactions among all five engine contributions. Formats stay at scenario 193 and save 47. |

The standalone selector preserves scenario 184 and save 45. The isolated cap
composition uses scenario 192 and save 45. The #2362 global supply penalty
affects fleet supply and reinforcement.
A fixture with 36 used points out of 30 and factor 0.8 confirms fallback for
the tenth transport and preservation of the combat budget. Fleet variety,
carrier roles, attrition and disbanding through a campaign and comparative naval
balance against Victoria II remain TGC re-baseline questions. The build and
fixture results above cover command and simulation contracts exercised by the
tests.

## Scenario and save compatibility

The consolidated engine uses scenario 193 and save 47. Its loader fixture
rejects standalone scenario versions 184, 185, 187 and 190–192 and save versions
45–46. Generate scenarios afresh when the engine or relevant deployed inputs
change, including semantic changes to data that leave the layout unchanged.
Keep campaign saves with the compatible engine and scenario.
[Format declarations](../src/gamestate/serialization.hpp#L193-L209) · [Loader fixture](../tests/scripted_navy_tests.cpp#L353-L409)

**SCENARIO_CHECKSUM.** The BLAKE2b digest begins at `checksum_offset` and covers
the DataContainer section of the scenario, including `blocking_prov`. The
handwritten section precedes the offset and includes unit definitions and canal
IDs. The normal save loader checks its version and the associated scenario
checksum, independently of admission of a cache by scenario format. Different
non-local handwritten fields can share a digest at the multiplayer handshake.
Use identical scenario data for multiplayer. Session effects have no runtime
verification.
[Writer boundary](../src/gamestate/serialization.cpp#L797-L808) · [Digest](../src/gamestate/serialization.cpp#L1094-L1103) · [Save loader](../src/gamestate/serialization.cpp#L1405-L1433)

The #2363 review isolated the issue by varying only `limit_per_port`. The
handwritten bytes changed while the DataContainer bytes were identical.
The temporary experiment made the header digest differ by adding a cap-specific
contribution. The published `1fd89dc0` restored the upstream writer, kept cap
serialization and retained standalone scenario format 185 to invalidate older
caches. The broader fix was deferred outside the TGC compatibility program.
A separate mandate would need to distinguish local from non-local fields,
ensure a stable cross-platform digest and verify the handshake consequences.
[Comparison fixture](https://github.com/Dumcem/Project-Alice/blob/87e4c440a02a30e083e644be4cb4d0a9906ee10a/tests/naval_construction_tests.cpp#L126) · [Review decision](https://github.com/schombert/Project-Alice/pull/2363#discussion_r4746580026) · [Published response](https://github.com/schombert/Project-Alice/pull/2363#discussion_r4750886152)

**Official-base schema transition.** #2362 changed the standalone upstream
schema from `ed7941d2` to `a3006d9e` while keeping scenario 184 and save 45.
It replaced `canal_or_blockade_province` with relation `blocking_prov`, added
`days_low_supply` to ships and replaced the fleet's out-of-range counter with
date `outside_naval_range_since`. The current DataContainer records carry
`blocking_prov` in both scenario and save and reconstruct its inverse index.
Version equality across that upstream transition leaves cross-load value
preservation unverified. The standalone #2365 and #2366 heads use scenario/save
187/46 and 191/45 respectively. Keep the compatibility question scoped to the
affected standalone revisions.
[Upstream schema change](https://github.com/schombert/Project-Alice/compare/ed7941d2...a3006d9e)
