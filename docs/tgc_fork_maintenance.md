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

The official base of `tgc` is [`b12907f5`](https://github.com/schombert/Project-Alice/commit/b12907f5635d4a386bd70678c6eef7a8f39b4383).
Against `3addd42a` the only engine changes are the upstream
[government tooltip guard](https://github.com/schombert/Project-Alice/pull/2369)
and [Chinese catalogue edits](https://github.com/schombert/Project-Alice/pull/2368).
The GUI header matches upstream. The catalogue differs by exactly
`unit_naval_construction_limit` and `scripted_naval_unit`. The latter resolved
the shared end-of-file insertion. The deprecated `unit_current_supply` is gone.
The cap threshold correction and preference cache postdate the adopted build.
Neither the new guard nor the translations change scenario or save data.

MSVC 2022 and Ninja rebuilt `Alice`, `AliceIncremental` and `tests_project`
incrementally on Windows x64. Debug and Release SSE each passed the 81 cases
selected for [the consolidated branch](#naval-ai-selection) with 2,497 Catch2
assertions and 81 CTest passes. This covers the integrated contracts including
OOB repair, factory predicates, battle events, research, logistics, strength,
attrition and serialization. Tooltip rendering was reviewed in source only.
The [tested merge](https://github.com/Dumcem/Project-Alice/commit/2cdbc1e4303a7bb527e74c491527858fcc90dae7)
has the following local SHA-256 digests. These development builds have no
runtime package or scenario qualification.

| Build | Alice | AliceIncremental | tests_project |
| --- | --- | --- | --- |
| Debug | `0046aae5c0ac26dcc8ecf1918d2f848d85597885492ae3620296275d20b55602` | `36ac1ad54441cfc99fd2378ae7c9c6ef72f7580f8a01e5e0bfca40439d1c7e24` | `455b5843e4bba92bffdc799375fb40bed4ecc60d98dee40652caf1838c97a6f9` |
| Release SSE | `ecb54e5e09e46b5af1086c492fa94167b778e7d55453961a9f42b6970f5086f4` | `991746e687441e30948b29543d312eeb52055f0c0001b860ad15f56f925ec37c` | `1f92dc4dc4a8334cd30be5f9ec7eea5f54307aea76cbd9411150cf2004578189` |

## Adopted runtime and qualified package

The development checkpoint adopted on 30 December 2026 is
`c11e519f0971bffe7a4127284923e575884fc7e7`, tagged `tgc-checkpoint-2026-12-30`.
The annotated tag identifies the compiled commit. Later documentation on
tgc does not change the qualified tree. The local Alice-TGC-releases archive
holds `2026-12-30-c11e519f-win64-sse-runtime`.
SHA-256 of SHA256SUMS.txt is `45141b1c2efcc787e6cc79daaa3e943c1b7001fe6109826ed41cf94b4443fdba`.
BUILD.json records the build-time adoption context (7a0d9023). Its commit
and tree identify the binary. See [07.15b](#0715b-integrated-qualification).

Generate new scenarios in format 198 from verified deployments. Start
new campaigns. Save 48 does not guarantee compatibility with earlier
scenarios. The operational installation remains f126b642.

### Historical 07.09 checkpoint

Keep `tgc-checkpoint-2026-12-26` at `7a0d90237f50364a20c6f80ee5c1b37693e16614`
and `2026-12-26-7a0d9023-win64-sse-runtime` with the matching mod,
197 scenarios and saves for rollback. See [07.08](#economic-and-infrastructure-qualification-0708).

### Historical 02.12 checkpoint

The checkpoint adopted on 10 December 2026 is
`2937c7168f2fedbd24a434a9dd9f3b8ee0020e49`, tagged `tgc-checkpoint-2026-12-10`.
Its official base is `a3006d9e8d229dc52877a5dd76a6cfab230a745d`.
The qualified package is `2026-12-10-8c207d3f-win64-sse-runtime` in the
local releases archive. It contains 713 files and 141 generated Lua bindings.
Its manifest SHA-256 is
`edcd6fe525bca6c6e622669fe2b92fb7df8171ef8469b50dad1fcd6448a1f811`.
The tag identifies the technical commit. The branch also includes later
engine and documentation commits. The package was built from `8c207d3fb611f2feab76f079c339b78b63d86ced`. Its
Git tree `ec0b0372c0891f898b660dfba9f1cbc1b3a24cc8` is identical to the
commit targeted by the tag. The historical BUILD.json, checksum manifest
and qualification receipts retain the original commit identity.
The operational installation still uses the previous checkpoint.

Scenario format 195 requires a new cache or an exact compatible fixture.
Save format 47 is shared with the previous checkpoint but loading also
requires the matching scenario checksum. Retain the matching engine, TGC
data and scenario for earlier campaigns. See the [02.12 evidence](#integrated-timeline-candidate-0212)
and the rollback package below.

### Previous operational checkpoint and rollback

The previous engine is [`f126b642`](https://github.com/Dumcem/Project-Alice/commit/f126b642cff401e229765c1f29486eaa3ba0e616),
tagged [`tgc-checkpoint-2026-12-02`](https://github.com/Dumcem/Project-Alice/tree/tgc-checkpoint-2026-12-02).
Its official base is [`a3006d9e`](https://github.com/schombert/Project-Alice/commit/a3006d9e8d229dc52877a5dd76a6cfab230a745d),
which includes [#2362](https://github.com/schombert/Project-Alice/pull/2362).
The checkpoint combines the five TGC engine contributions listed below and uses
scenario format **193** and save format **47**. MSVC 2022 and Ninja built
`Alice`, `AliceIncremental` and `tests_project` in Windows Debug x64 and
Release SSE x64. Each build passed 46 Catch2 cases with 1,237 assertions and
46 CTest cases, including cross-fix interactions, round trips and loader rejection
of earlier standalone formats.

The previous Windows package is `2026-12-03-f126b642-win64-sse-runtime`.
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

The operational package at `f126b642` uses the earlier #2367 selector
`4e58db27`. The December 10 checkpoint `2937c716` includes `c8e7acdb` through
[`0deda14d`](https://github.com/Dumcem/Project-Alice/commit/0deda14dfe3a87d0ea725d5d86e756c87c3d61c1).
The consolidated branch adds the [national preference cache](#naval-ai-selection)
after both historical checkpoints. It is included in 7a0d9023.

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

### Reproducing the Windows qualification build

Use a clean checkout pinned to the target tree and separate build directories.
For 07.08 use the archived Q0708/build.cmd, dependencies.txt, CMake caches,
package.py and package-provenance.json as a versioned recipe. Adapt paths
and expected hashes for a new build. Never overwrite an archived package.
Use the host VS 2022 x64 Build Tools prompt (vcvars64.bat), MSVC 19.44.35228,
CMake, Ninja, Python and the eight pinned offline FetchContent trees.
Verify tool paths, writable build and temporary directories and dependency
revisions before configuration. Use SSE, Release, FETCHCONTENT_FULLY_DISCONNECTED
and explicit FETCHCONTENT_SOURCE_DIR paths. Build Alice, AliceIncremental,
launch_alice and tests_project. Run the tests in Debug and Release before
the runtime lab takes its host snapshot. The strength floor test can append
to the Alice console log. Keep that log protected.

If compiler ABI detection stalls in AppContainer, check the CMake configure
log and child processes before retrying. Identify the exact build tree,
stop only its stalled processes and use an authorized normal host shell.
Keep the failed log. The host retry worked in 07.08. The underlying OS
cause was not isolated. Do not disable sandbox protection globally.

For deployed probes keep Q0708/full.cpp and full.ps1 with the matching
test objects or rebuild from the pinned source. Reconstruct derived data
before checking university orders. Archive the probe separately and
include it in the guest baseline before inventory. See the [TGC lab guide](https://github.com/Dumcem/The-Grand-Combo/blob/master/docs/deployment/runtime_lab_operations.md)
for execution and reuse.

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

On 11 December 2026 GitHub reported all five PRs open, ready for review
and mergeable against `b12907f5`.
The upstream CI column records results for the listed PR heads.

| Contribution | PR head | Revision in the adopted checkpoint | Upstream CI |
| --- | --- | --- | --- |
| [Construction limits #2363](https://github.com/schombert/Project-Alice/pull/2363) | `ac058895` | `1fd89dc0` | [Build Matrix](https://github.com/schombert/Project-Alice/actions/runs/48643878844) and [Build AppImage](https://github.com/schombert/Project-Alice/actions/runs/48643878679) require authorization. [Build Matrix](https://github.com/schombert/Project-Alice/actions/runs/46602633046) and [Build AppImage](https://github.com/schombert/Project-Alice/actions/runs/46602633040) passed for `1fd89dc0`. |
| [Factory presence #2364](https://github.com/schombert/Project-Alice/pull/2364) | `4f5a62e5` | `4f5a62e5` | [Build Matrix](https://github.com/schombert/Project-Alice/actions/runs/46486111940) and [Build AppImage](https://github.com/schombert/Project-Alice/actions/runs/46486111965) require authorization |
| [Scripted naval grants #2365](https://github.com/schombert/Project-Alice/pull/2365) | `88684e0f` | `730383d1` | [Build Matrix](https://github.com/schombert/Project-Alice/actions/runs/48743739984) and [Build AppImage](https://github.com/schombert/Project-Alice/actions/runs/48743739979) require authorization |
| [Battle events #2366](https://github.com/schombert/Project-Alice/pull/2366) | `f3122382` | `f3122382` | [Build Matrix](https://github.com/schombert/Project-Alice/actions/runs/46849626784) and [Build AppImage](https://github.com/schombert/Project-Alice/actions/runs/46849626429) require authorization |
| [Naval AI #2367](https://github.com/schombert/Project-Alice/pull/2367) | `f428a07c` | `c8e7acdb` | [Build Matrix](https://github.com/schombert/Project-Alice/actions/runs/48729203174) and [Build AppImage](https://github.com/schombert/Project-Alice/actions/runs/48729203056) require authorization. [Build Matrix](https://github.com/schombert/Project-Alice/actions/runs/47290657581) and [Build AppImage](https://github.com/schombert/Project-Alice/actions/runs/47290657566) passed for `c8e7acdb`. |

The successful runs for the previous #2363 and #2367 heads cover
compilation on Windows and Linux and Linux AppImage packaging. The
reported Catch2 and CTest evidence is from local Windows builds. TGC script
contributions are tracked in the
[TGC upstream register](https://github.com/Dumcem/The-Grand-Combo/blob/master/docs/upstream_delta_register.md).

## Engine contracts and regression evidence

### Technology research and AI selection

**Development cost and forecast contract (04.06).** The earlier checkpoint 2937c716
and [upstream](https://github.com/schombert/Project-Alice/blob/b12907f5635d4a386bd70678c6eef7a8f39b4383/src/culture/culture.cpp#L1058)
can reduce a paid technology to zero and then credit points at completion.
For an 1836 technology with a span of 150 this starts in 1986 and 1987
respectively. The local [cost functions](../src/culture/culture.cpp#L1044)
bound the year factor to [0, 1] and apply a one-point minimum to each paid
channel after category and subject adjustments. Nominal zero stays free.
Ordinary floating-point costs above the floor retain Alice's evaluation
order. A nonpositive or nonfinite span or category divisor disables that
adjustment. A negative or nonfinite subject factor is treated as neutral.

Static inspection of the local Victoria II 3.04 v2game.exe (SHA-256
`62d48c204364dd706584777c2e2b3c7ab3c5f1dd0170872554943575d53d6648`)
traces TECH_YEAR_SPAN and TECH_FACTOR_VASSAL to offsets 0xBC and 0xC0
at VA 0x42F009–0x42F068. The RP calculation divides by the category
factor at 0x57A514–0x57A523, caps the year discount at 1000 thousandths
at 0x57A5D2, applies subject relief at 0x57A643 and enforces 1000
thousandths before integer conversion at 0x57A65B–0x57A67E. Applying the
floor to paid LP and exempting zero channels are Alice decisions.

The [forecast](../src/nations/nations.cpp#L1251) assumes constant income
and bonuses, with no intervening spending. It checks both balances using
each candidate year's cost. Daily RP arrive before research. Monthly LP
arrive on day 3 after research and are usable on day 4. A bounded search
returns the next check or an estimated date. Insufficient income even at
the minimum, invalid data or an earlier scenario end can preclude an
estimate. Completion beyond calendar capacity has its own status.
Long-range estimates approximate repeated float additions. Leader hiring,
events, changing income and future subject bonuses can move the date.

The forecast is transient. Existing research uses the new costs at the next
check. Old credits are not reversed. Use matching engine builds in
multiplayer because the scenario digest cannot identify this rules change.
The [research_cost fixture](../tests/research_cost_tests.cpp) exercises
both resources and AI eligibility alongside the calendar tests.

At the adopted checkpoint, [player commands](../src/gamestate/commands.cpp#L273-L305)
and the [AI selector](../src/ai/ai_campaign.cpp#L117-L256) test the immediately
preceding global technology ID only when its folder matches. Owning that
technology suffices for the predecessor check even after a grant with earlier
gaps. The comments about all previous technologies overstate the requirement
(P3 documentation). A useful upstream clarification would include regression
cases for interleaved folders, independent year gates and nonsequential grants.
Recheck both callers if ordering or eligibility changes.

The [August 2023 development log](https://github.com/schombert/Project-Alice/blob/b12907f5635d4a386bd70678c6eef7a8f39b4383/docs/Devlogs/2023-08/log_en.md#L7-L11)
explains why evaluating bonuses helps with redesigned technology trees.
No explicit declaration that `ai_chance` is obsolete was found. Alice parses
it but ranks candidates independently. It combines effect types and unlocks,
strategy and threat with a random multiplier divided by squared effective
research cost. Leadership affordability gates eligibility. The selector
does not price inventions, successors or the national usability of each bonus.

**Decision for the adopted checkpoint (03.03–03.04).** Retain autonomous
selection. Cost sensitivity helped in controlled comparisons and author
guidance varied in usefulness. Evidence does not establish that consuming
all script weights would improve campaigns. See the [TGC comparison](https://github.com/Dumcem/The-Grand-Combo/blob/master/docs/rebaseline_backlog.md#technology-research-ai)
for the scope of the decision and conditions for reassessment. AI changes
or upstream proposals would require stronger evidence and a separate decision.

| Observation | Impact and reassessment |
|---|---|
| P2 coverage. [big_producer](../src/scripting/triggers.cpp#L4522-L4525) compares against false. | A positive test fails and its negation can succeed. This limits script comparisons, with no direct effect through unused research weights. Establish semantics and evaluation cost separately before relying on it or considering an upstream fix. |
| P3 robustness. [Strategy selection](../src/ai/ai_campaign.cpp#L10-L51) divides by noncolonial province count and neighbour count without explicit zero guards. | Empty denominators may produce infinity or NaN. No campaign failure established. Recheck islands and exclusively colonial holdings if revisiting strategy. |
| P3 theoretical. The selector multiplies nation index by technology ID value for the [random input](../src/common_types/prng.cpp#L8-L16). | Nation index zero would share one draw across candidates. Both TGC fixtures put REB there, uncivilized and without provinces, hence skipped. Reassess if indexing or eligibility changes. |

### Technology capacity and provincial building levels

Static review 05.02 uses then-adopted `2937c716` and TGC `3968c3314d508606c4b21489aad35f59322d247f`.
Development at `aabd8a3f0bf08cc59cb198897f0498194f505a98` is a separate
reference. The schema, province, construction and map files below match
across those two Alice revisions. No campaign or visual test is implied.

The [scenario schema](../src/gamestate/dcon_generated.txt#L3764-L3873)
declares contiguous pools of 400 technologies and 900 inventions. Core uses
175 and 623, Timeline 300 and 853, leaving 100 and 47 slots in Timeline.
Count effective definitions after overlays, including additions from other
mods. These capacities give no guarantee of UI fit. The
[start command](../src/gamestate/commands.cpp#L273-L305) checks the immediately
preceding global ID when its folder matches. Preserve contiguous runs.
Reordering can change both prerequisites and numeric identities. Regenerate
scenarios for changed definitions and keep matching data for old campaigns
under the [scenario and save contract](#scenario-and-save-compatibility).

[Technology and invention effects](../src/culture/culture.cpp#L470-L639)
increment national building capacity. For railways the
[province check](../src/provinces/province.cpp#L771-L777) requires national
capacity minus current level minus local penalty to be positive.
[Completion](../src/economy/construction.cpp#L1315) checks the owner's
national limit. Neither comparison clamps to the building definition's
`max_level`. That field also has display consumers, e.g. the
[fort map mode](../src/map/map_modes.cpp#L184-L188). In the Steam 3.04
executable identified above, the construction path at VA 0x00511EF0
checks the definition ceiling at 0x0051200E in addition to the local
constraint. Whether its national counter itself exceeds eight remains open.

Timeline's six railway inventions and six technology increments therefore
expose a possible 9–12 range above the declared eight in Alice. Check levels
8 and 9 with and without a local penalty, including order, completion,
effects and display, before deciding whether to align the engine. A general
engine fix could benefit other mods but could invalidate deliberate uncapped
progressions. Establish intended semantics and check upstream first.

Independently, [map model selection](../src/map/map.cpp#L2090-L2168)
covers levels 1–6 for empty bases, occupied bases and forts. No tier matches
7–8. Verify both port states and forts at the boundary before considering
a shared renderer fallback. This is a static coverage gap, with no evidence
of lost simulation effects. Neither finding warrants a TGC workaround or
an upstream submission on this evidence alone.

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
The signed `min_port_level` defaults to zero. The parser preserves in-range
negative values. Both zero and negative thresholds admit level-zero ports.
TGC Core and Timeline define thresholds from 0 to 7, with zero also the default
when omitted.
Player templates, host and AI orders must check the live state before each
enqueue. Scripted naval grants bypass construction eligibility and count in the
cap after creation. Global naval supply affects fleet logistics independently of
the class cap.
[Victoria II 3.04 evidence](https://github.com/Dumcem/The-Grand-Combo/blob/master/TGC/docs/1966_balance_audit.md#raw-values-versus-engine-applied-values) · [Implementation](../src/military/military.cpp#L1751-L1780) · [Fixtures](../tests/naval_construction_tests.cpp)

The [#2363 review change](https://github.com/Dumcem/Project-Alice/commit/ac0588959c796536c5d1b8606cd7c3131072491e)
removed the separate negative-threshold guard, which had assigned zero capacity
despite the build site's level check passing. The consolidated implementation is
[`8d3136b7`](https://github.com/Dumcem/Project-Alice/commit/8d3136b708c7ff903fa0fd477b98d2c3daa97ef9).
MSVC 2022 and Ninja built `Alice`, `AliceIncremental` and `tests_project` in
Windows Debug x64 for both revisions. The standalone PR passed 7 Catch2 cases
with 106 assertions and 7 CTest cases. The consolidated branch passed 31 Catch2
cases with 749 assertions and 31 CTest cases across construction, naval AI,
their composition and scripted grants. The fixtures cover the signed parser
round trip, zero and negative thresholds at level-zero ports, fallback at the
class cap, and accounting for accepted orders during the construction cycle.
[Review thread](https://github.com/schombert/Project-Alice/pull/2363#discussion_r4819842416) · [Published reply](https://github.com/schombert/Project-Alice/pull/2363#discussion_r4878990541)

Low severity for TGC. The shared integer parser only reports
`std::errc::invalid_argument`. Out-of-range inputs leave its initialized
value at zero without a diagnostic, so a malformed port threshold can remove
the base requirement. The TGC unit files use in-range values. Reassess during
shared parser hardening or if a real unit file triggers the overflow path.
[Integer parser](../src/parsing/parsers.cpp)

The [scenario checksum boundary](#scenario-and-save-compatibility) remains an
engine issue deferred separately from the cap.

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
assertions and ten CTest cases in each Windows build. At [`88684e0f`](https://github.com/Dumcem/Project-Alice/commit/88684e0f4d39e7c8eb25df5530fe8b48783ecb72)
on upstream `b12907f5`, the grant implementation and fixtures match `730383d1`
byte for byte. The only upstream code change guards a government tooltip.
All twelve grant translations retain their placeholders and the Chinese
catalogue preserves every upstream edit. This comparison reuses the earlier
standalone test results. The consolidated branch already contains
`730383d1`. Integrating `b12907f5` reproduces the aligned grant code and
translations without a second merge of #2365. The consolidated fixtures
extend the obsolete scenario list through 194 and retain the combined
195/47 layout. The integrated build does not qualify the standalone head.
The [TGC upstream register](https://github.com/Dumcem/The-Grand-Combo/blob/master/docs/upstream_delta_register.md)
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

The [selector](../src/ai/ai.cpp#L514) in [#2367](https://github.com/schombert/Project-Alice/pull/2367)
at `f428a07c` separates national preferences from live construction. The
[derived cache](../src/military/military_state_containers.hpp) belongs to one
game state, outside both serialization sections. One scan per construction pass
checks the naval IDs, categories, base hulls and supply costs. A change discards
all preferences, even for equal-sized definition tables. National hull modifiers
do not participate in the construction ranking.

For each eligible nation, combine default-active classes with the current
activation bits of non-default naval classes. Rebuild preferences on a changed
mask. An empty mask has no winners. Identical inputs remain valid across nation
reuse. A hook on research alone would miss other writers. Scenario setup and
[load-time reconstruction](../src/gamestate/system_state.cpp) populate derived
effects. [Technology and invention](../src/culture/culture.cpp) application and
removal, including [scripted changes](../src/scripting/effects.cpp), can set or
clear activations. [Nation initialization](../src/nations/nations.cpp) can copy
them. The generated Lua binding exposes `alice_nation_set_active_unit` directly
and [`alice_get_unit_stats`](../src/gamestate/lua_alice_api.cpp) exposes mutable
base stats. Read-time validation covers these paths without changing the writers.
[Base hull and caching](https://github.com/schombert/Project-Alice/pull/2367#discussion_r4819028771) · [Reply](https://github.com/schombert/Project-Alice/pull/2367#discussion_r4884094289)

Skip player-controlled or disarmed nations and nations with a naval queue.
Try the preferred type, then search alternatives incrementally only if no site
accepts it. The first fallback can compute maximum controlled, owned coastal
base levels, separately for all and domestic sites, for that nation and pass.
Ports retain priority by capital distance and then province ID. Capital,
ownership, control, base levels and current class slots stay live.
Reaching the #2363 cap mid-cycle stops orders for the chosen class.

Transport capacity and the ten-ship minimum use their existing thresholds.
Their entry conditions already imply demand, and both charge the actual type
after enqueueing. Light and heavy budgets still split by unlocked categories.
The cheapest unlocked combat type bounds every possible winner from below.
If its cost exceeds the allocation, no order can fit. Otherwise the winner
must pass its own cost check before each order. An unaffordable buildable
winner leaves the category idle even if a cheaper alternative is legal.
[Supply check](https://github.com/schombert/Project-Alice/pull/2367#discussion_r4819021640) · [Reply](https://github.com/schombert/Project-Alice/pull/2367#discussion_r4884093410)

Deterministic operation models give the following bounds and examples.

* For 100 eligible nations over 12 passes, use two default types and one
  non-default type initially unlocked for all in one category. Disable the
  third for one nation after pass six. Preference ranking takes 101 rebuilds
  and 201 hull comparisons, versus 1,200 scans and 2,394 comparisons at
  `c8e7acdb`. The new path performs 12 shared scans, compares ratings once
  per pass and reads 1,200 activation bits. Cache hits still check the mask.
  Fallback can scan the naval types once per blocked category. One port
  scan per nation and pass suffices for the level bounds.
* For three classes in descending hull order at three eligible sites, enumerate
  all eight unlock masks, costs {1, 3, 6} and available slots {0, 1, 3}
  independently per class. Use transport target gaps in tripled supply or ships
  {1, 2, 3, 4, 5, 6, 10} and light or heavy budgets {−1, 0, 1, 2, 3, 4, 5, 6, 10.5}.
  The previous, combat-only and unguarded searches agree on type, count and
  charge in all 186,624 cases. The first two make 355,100 command probes each.
  The last makes 427,500. With three capped classes all over budget at 24 otherwise
  eligible ports, the guard avoids 72 probes. Counts do not measure elapsed time.

| Scope and revision | Windows configuration | Deterministic evidence per build |
| --- | --- | --- |
| Standalone [`f428a07c`](https://github.com/Dumcem/Project-Alice/commit/f428a07c3ba8bd9966fb5abac879fd04181100a8) | Debug x64 and Release SSE | 13 Catch2 cases with 215 assertions and 22 selected CTest cases. Includes 24 ID permutations, technology and invention reconstruction, cold and warm choices, nation creation, base versus national hull, changes of activation, costs and ports, and both preferred and fallback budget failures. |
| Consolidated [`ba4e9472`](https://github.com/Dumcem/Project-Alice/commit/ba4e9472a670dff574e3415495c378b964c198e2) on `7138ea65` | Debug x64 and Release SSE | 81 Catch2 cases with 2,497 assertions and 81 selected CTest cases. Includes #2363 `ac058895` via patch-equivalent `8d3136b7`, level-zero ports with minima 0 and −1, capacity loss and recovery, mid-cycle saturation, scripted grants and the other consolidated engine regressions. |

MSVC 2022 and Ninja built `Alice`, `AliceIncremental` and `tests_project`.
Scenario and save versions remain 184/45 standalone and 195/47 consolidated.
These are fixture results, without scenario generation or campaign runs.
The #2362 global supply penalty affects fleet supply and reinforcement.
A fixture with 36 used points out of 30 and factor 0.8 confirms fallback for
the tenth transport and preservation of the combat budget. Fleet variety,
carrier roles, attrition and disbanding through a campaign and comparative naval
balance against Victoria II remain TGC re-baseline questions. The build and
fixture results above cover command and simulation contracts exercised by the
tests.

### Research modifiers for military upkeep

The base engine reads the unit definition's upkeep basket and scales its
amounts for military consumption. The technology and invention unit parsers
previously discarded nested supply cost groups. In Victoria II 3.04, such a
group adds amounts by commodity and can introduce a commodity absent from the
unit definition. The analysis of the Steam executable traced group parsing at
0x005BACD9, merging at 0x005BD9B4 and 0x0047DC20, unit requirements at
0x005C8F10, and national aggregation at 0x00538200. Actual purchases also
depend on the stockpile, budget and supply available.
[TGC reverse-engineering evidence](https://github.com/Dumcem/The-Grand-Combo/blob/master/docs/rebaseline_backlog.md)

The local implementation stores the declared amounts as scenario data.
Technology and invention unit modifiers reference contiguous ranges in that
data. Parsing a nonzero amount registers the commodity in the supply-only and
the combined supply/build registries. It leaves the construction-only
registry alone. A country's active research determines the effective upkeep
basket for each affected unit type. The land and naval base modifiers expand
to their respective domains using the same scope as unit statistic changes.
Research changes and nation templating refresh the affected nation. Loading
rebuilds the baskets from the active flags. The effective basket can grow past
the eight slots of a base unit definition and preserves the base lookup on
unaffected types. Zero assignments add no requirements. Invalid commodity or
amount tokens produce parser diagnostics. Signed reductions participate in the
same summation as positive additions. Victoria II uses 15 fractional bits in
its signed 64-bit supply arithmetic. Alice reads decimal inputs within that
magnitude and retains its own float arithmetic.
[Parser](../src/parsing/parsers_declarations.cpp) and [basket reconstruction](../src/military/military.cpp)

Army and navy market demand, AI stockpile targets, logistics requirements and
distribution, reports of last required goods, and unit upkeep tooltips read
the same effective basket. Their existing consumption factors and budget
calculations still apply. Reinforcements, repair and construction still use
their own base build basket. The virtual merchant fleets use their existing
market-owned cargo model. The type-only Web API continues to report base
definition metadata.
[Shared consumption](../src/military/military_templates.hpp), [demand](../src/economy/economy.cpp),
[logistics](../src/logistics/logistics.cpp) and [AI stockpiles](../src/ai/ai_economy.cpp)

The [test fixtures](../tests/research_supply_tests.cpp) exercise parsing,
research changes, nation and type isolation, army and navy demand, full and
partial supply, consumption factors, reinforcement goods, and scenario and
save reconstruction. The motorization fixture uses infantry, guards, engineers
and irregulars with 0.05 automobiles and 0.10 fuel each. TGC Core's technology
and invention directories contain no research supply cost groups. The Core
fixture exercises the base demand path with ordinary research active. The four
motorized regiments require 0.20 automobiles and 0.40 fuel with neutral
consumption factors. Their market demand is 0.30 and 0.60 in the fixture at
Alice's 150% purchasing cap. The test also checks AI reserve targets, a
separate country, and demand after removal.

The 02.08 incremental Windows Debug x64 and Release SSE x64 builds each
produced Alice, AliceIncremental and tests_project. Catch2 passed 73 cases
with 2,275 assertions per build. CTest passed the same 73 cases per build.
The selection includes eight upkeep fixtures and existing naval AI,
construction, scripted navy, battle, historical OOB, POP source replacement
and format regressions.

Victoria II's signed merge and requirements routines establish additive
contributions. Its eventual treatment of a negative net unit requirement at
purchase remains undetermined. The project approved a zero floor for Alice
to keep demand, reserve targets and routed quantities nonnegative. The
country's cache retains the signed sum of the base amount and all active
contributions. The shared upkeep iterator skips nonpositive totals before
consumption factors or any downstream consumer. A fully suppressed basket
stays empty at that interface and does not fall back to the base basket.
The normal zero-required branch handles its supply satisfaction, including
the existing naval supply cap penalty.

The negative-net fixture checks exact and excess reductions, a negative
contribution for a new commodity, both activation orders, removal, repeated
reconstruction, market demand, combined government demand, AI reserve
targets and allocation with a partially supplied route. Serialization fixtures
exercise fully suppressed upkeep after loading. The floor is derived, so
scenario 194, save 47, their payloads and checksum inputs stay the same as
the 02.07 candidate.

The [integrated qualification](#integrated-timeline-candidate-0212) covers
Core and Timeline generation and initial loading. Motorization demand
measurements above come from the deterministic fixtures.

The feature can benefit other mods and has no functional dependence on the
fork's naval selector, order of battle or regiment-source fixes. It does use
the stockpile and route architecture introduced upstream. A focused
contribution remains worthwhile after local validation. Its review should
evaluate the zero floor as an Alice economic invariant and check the change
against current upstream serialization and logistics.
[Upstream logistics architecture](https://github.com/schombert/Project-Alice/pull/2324)

### Maximum unit strength

The parser previously discarded base maximum strength and rejected the key
inside research unit modifiers. Victoria II 3.04 stores the configured
capacity separately from current strength. Its parser writes definition field
0xB0 at 0x005BAA91, and the research merge adds that field at 0x005BD94C.
The setter at 0x005C02F0 caps current strength against the effective definition.
The per-country research merge calls at 0x00568F75 and 0x00569041 write unit
definitions. The traced path has no direct credit to subunit current strength.
The recover and attrition paths use capacity to compute a change in absolute
strength. The exact combat scaling of a custom capacity remains outside
this evidence.
[TGC reverse-engineering evidence](https://github.com/Dumcem/The-Grand-Combo/blob/master/docs/rebaseline_backlog.md)

Definitions can declare a signed decimal capacity. The parser checks the
source range of Victoria II's signed thousandths and stores the value as an
Alice float. Omitted values retain Alice's implicit capacities of 3 for
land units and 100 for ships. Active
technologies and inventions add signed contributions per country and type.
The army and navy groups expand to the matching types. Alice applies the
approved minimum of 1 after summation. A runtime diagnostic names the first
affected country and type and reports the pre-floor sum. It appears at most
once per type in a loaded scenario. Source amounts remain intact for
removal and reconstruction. These bounds are Alice's resilience policy.

Current strength stays a fraction. On a research or control change that
changes capacity, the engine preserves current absolute strength, capped
at the new maximum. Queued recruits preserve their absolute amount. Units
constructed at full strength start at the current maximum. The simulation
uses standard points for combat damage, relative attrition and recovery,
and existing relative offensive efficiency and upkeep. Land losses and
troop counts translate back to nominal regiment size with
POP_SIZE_PER_REGIMENT and the capacity ratio. POP recruitment thresholds,
eligibility and source selection still use the existing rules. The POP
availability check for reinforcements uses the unit's effective capacity.
Construction and repair goods and the research upkeep basket retain their
existing definitions. Naval selection continues to use its existing
combat stats and construction constraints.
[Capacity, damage and repair](../src/military/military.cpp) and [reinforcement limits](../src/military/military_templates.hpp)

The carrier fixture exercises 123, 130, 140, 148 and 156 across four
inventions. It compares current absolute strength, combat damage,
repair, attrition and upkeep with an unmodified country and a
standard ship. The land fixture observes queued recruits, troop counts,
and the debit to the original soldier POP. Serialization fixtures check
scenario, save and full multiplayer state sections and reconstruct the
derived limits from active research. Windows Debug x64 and Release SSE x64
both built Alice, AliceIncremental and tests_project. Catch2 passed 76 cases
with 2,363 assertions per build. CTest again passed 76 cases in each build,
including upkeep, naval AI, battle, format, OOB and POP source regressions.
The previous Core replay remains baseline evidence. The standard capacity
ratio is exactly 1 and the saved strength representation and recruitment
policy are unchanged. The new tests remain synthetic.

Scenario 195 stores the expanded unit definitions and modifiers and
includes the base unit definitions in the checksummed section. Save 47
still persists the same fraction in the same field. Loading rebuilds the
limits before the next simulation step without applying the research
change again to saved strength. Existing caches need regeneration and
ordinary loading requires the corresponding scenario checksum.

The integrated qualification covers generation and loading for both
profiles. Capacity and the first damage and repair cycle of an existing
carrier remain fixture-level evidence. The independent upstream opportunity is a generic, moderate
engine change with dependencies in combat, POP accounting and
serialization. Review it against the upstream logistics and prior
naval AI work before preparing an independent contribution.
[Upstream logistics](https://github.com/schombert/Project-Alice/pull/2324) and [naval AI selection](https://github.com/schombert/Project-Alice/pull/2367)

### National naval attrition

The national naval_attrition modifier was parsed and aggregated but had no
consumer in the naval damage calculation. In Victoria II 3.04 the national
field at +0x24 is aggregated at 0x0056CC6E and read by geographic attrition
at 0x005D82D3. Naval supply range and low-supply damage use separate code
paths. The nested navy_base assignment in TGC supertankers is a separate
unit-scope discrepancy (TD22). Its observed Victoria II write targets a
reconnaissance field. The national implementation leaves that assignment
and its interpretation outside this change.
[TGC reverse-engineering evidence](https://github.com/Dumcem/The-Grand-Combo/blob/master/docs/rebaseline_backlog.md)

Alice now multiplies geographic attrition by max(0, 1 + the fleet
controller's effective national modifier). The common geographic function
feeds both daily damage and the monthly estimate used by interface alerts
and tooltips. Low-supply damage is added separately. The existing ship
strength clamp limits damage to the remaining strength. Daily cadence,
out-of-range accumulation, port and accessible coast protection,
supply_range and combat eligibility follow the existing Alice rules from
the #2362 baseline. In particular, a port clears geographic exposure
while low supply can still cause damage. The AI retains its separate
low-supply spending and ship deletion policy. Its decisions can observe
the resulting ship strength.
[Upstream #2362 merge](https://github.com/schombert/Project-Alice/commit/a3006d9e8d229dc52877a5dd76a6cfab230a745d)

The three Core inventions naval_exercises, early_radar and sonar each add
-0.10. Timeline adds a fourth -0.10 through nuclear_powered_ships. The
synthetic fixtures parse and activate those values through the normal
invention pipeline, producing geographic factors of 0.70 and 0.60.
They measure daily damage and the monthly estimate, exercise modifier
reconstruction after loading, and check geographic protection and supply
damage together, including at a fully suppressed geographic rate.
Standard and custom ship capacity still consume the same fractional
attrition rate. The supply case uses a research-added commodity and
actual logistics satisfaction. Fixture results are for Alice's daily
model. Victoria II's timing, eligibility, rounding and probabilistic
damage can produce different campaign results.

The Windows Debug x64 and Release SSE x64 builds each passed 78 Catch2
cases with 2,434 assertions and 78 CTest cases. The suite includes the
upkeep, maximum strength and existing range and scripted fleet regressions.
The range fixture changes supply_range independently and checks both
sides of the threshold. TGC upstream also declares the same three Core
values. The Steam base files independently confirm the naval_exercises
value.

Scenario 195, save 47 and checksum inputs retain their 02.09 contracts.
The 1966 semantic tooling may later describe the national geographic
factor by target engine while retaining TD22 as a separate unit-scope
limitation. The integrated qualification below includes a separate
Timeline fixture. Range transitions and simultaneous shortages remain
fixture-level evidence. A focused upstream contribution is appropriate
because the implementation only needs the national modifier and the
upstream geographic damage function.
[Shared calculation](../src/military/military.cpp) and [fixture](../tests/scripted_navy_tests.cpp)

## Integrated Timeline candidate 02.12

Tested engine revision `8c207d3fb611f2feab76f079c339b78b63d86ced` combines the local upkeep and maximum-strength
commit `a77b2e522348802e210d9e785b18d851a24eaa52` with the separate
national attrition commit. TGC revision `34641595232275acaaf3c0d7a8a47a61ebcfae4d` was deployed in independent
offline Windows Sandbox sessions for Core and Timeline. Both scenario 195 files
generated with zero errors and reached the responsive initial window. The
operational runtime remains `f126b642`. The 02.13 local fast-forward of `tgc`
records the qualified candidate and its documentation. Runtime selection
still uses the explicitly adopted commit and package manifest. Publishing
the branch, adopting a replacement checkpoint and deploying it to the
operational installation each require authorization.

The isolated Release SSE x64 package has 713 files and 141 generated Lua
bindings. Its SHA-256 manifest is
`edcd6fe525bca6c6e622669fe2b92fb7df8171ef8469b50dad1fcd6448a1f811`. The two engine executables match 02.10. The launcher
was built separately with the candidate serialization code. The archived
`BUILD.json` and `SHA256SUMS.txt` record the exact inputs and dependencies.
Engine/save section reconstruction remains covered by the same save 47 fixtures.

Debug and Release each retain the 78 Catch2 cases, 2,434 assertions and 78 CTest
results from the matching 02.10 binaries. The national replay passed 18,220
assertions twice per configuration against the historical POP and regiment
expectations. A separate Release fixture passed two cases and 80 assertions for
the verified Timeline invention values, including the 0.55 geographic factor,
its reconstruction and independent shortage damage.
[TGC qualification matrix](https://github.com/Dumcem/The-Grand-Combo/blob/master/docs/deployment/runtime_lab_matrix.md#candidato-timeline-0212)

## Provincial buildings under review on tgc

These working changes require a separate adoption decision. Neither the adopted
checkpoint nor existing installations acquire these rules automatically.

* A provincial building with either modifier list populated owns one modifier.
  During reconstruction, each eligible land province contributes its level to
  the owner's national calculation, even under hostile control. The scaled
  vector path must read and update one owner at a time because adjacent lanes
  can share an owner. Audit formerly dormant national effects and mixed
  definitions when updating mods. The same accumulation path serves other
  scaled provincial sources. Unscaled effects are outside this review.
* For a flagged building, a new site requires a state instance and no other
  completed or queued site of that type in the same instance. Enumerate the
  definition's provinces and filter by actual membership. Existing sites,
  including multiple inherited naval bases, may upgrade subject to normal
  restrictions. A naval base without the flag retains Alice's legacy rule.
  The command dispatcher validates at execution. The economic AI checks
  reservations as it submits sorted candidates. Private railway investment
  uses the generic railway check. No new persistent reservation is needed.
* History and direct level grants can create exceptions. Ownership transfer
  retains the existing cancellation of local projects. A surviving order
  uses the current owner's maximum at delivery, without another state test.
  Scripted grants and administrative changes can thus leave extra sites.
  Preserve these distinctions when rebasing construction or ownership code.

Run Catch filters `[building_modifiers]` and `[building_state]` with
`[scripted_navy],[tgc_format]`. The optional `[building_cost]` fixture reports
eligibility cost for two region sizes. Rebuild the generated parser before
testing. Recheck real mod scenarios and saves before adoption.

Release x64 on the b1273cf5 working base built Alice, AliceIncremental and
tests_project. The selected 81 regressions, eight building cases and one
timing case passed together (2,700 assertions). A synthetic compressed scenario
round-tripped levels 7 and 8, the national effect and the state rule. Separate
section tests restored pending construction. No real mod profile, multiplayer
session or campaign was exercised. The adopted build remains unchanged.

## Scenario and save compatibility

The working building revision uses scenario 196 and save 47. A former padding
byte in the 104-byte building record carries one_per_state. Economy definitions
now end the handwritten section and start the checksum input, including in
the reduced scenario layout. Regenerate caches and match peer builds. Expect
older saves to fail normal scenario checksum validation despite the unchanged
save layout. The committed base b1273cf5 and the then-adopted checkpoint use 195/47.
The installed checkpoint uses 193/47. The intermediate research upkeep
build used 194/47. Scenario 194 extends
the binary unit modifier records and places source commodity amounts at
the start of the checksummed section. The save still stores the existing active
research flags. The reconstructed baskets have no persistent fields. A new
scenario is required and its checksum differs from 193 even when it contains
no supply changes, so the ordinary checksum-checked loader does not accept a
save tied to the older cache. The network full-state and diagnostics serialization paths
include the source amounts in the local build. The generated parser gains a
research supply binding. DataContainer still uses the existing scenario pools
for unit modifiers with the updated C++ record size.

The local loader fixture includes scenarios 193 and 194 and save versions
45 and 46 among the rejected layouts. Generate scenarios afresh when the engine or
relevant deployed inputs change, including semantic changes to data that
leave the layout unchanged.
Keep campaign saves with the compatible engine and scenario.
[Format declarations](../src/gamestate/serialization.hpp#L193-L209) · [Loader fixture](../tests/scripted_navy_tests.cpp#L353-L409)

**SCENARIO_CHECKSUM.** The BLAKE2b digest begins at `checksum_offset` and covers
the DataContainer section of the scenario, including `blocking_prov`.
Scenario 194 also covers the research supply amounts immediately before it.
Scenario 195 adds base unit definitions to that checksummed region. The
handwritten section still precedes the offset and includes canal IDs. The normal save loader checks its version and the associated scenario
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

## Relative calendar and timed modifiers

Campaign limits are absolute dates. The simulation date is a one-based
16-bit offset from the scenario start. Zero is reserved. The last possible
day is start plus 65,534 days, for example 2015-06-05 for a start of
1836-01-01. That is 65,534 elapsed days and 65,535 representable dates.
From 1976-01-01, the remaining interval is 14,400 elapsed days or 14,401
dates including both endpoints. The configured end is exclusive and is still displayed at an
ordinary ending. If the configured end is beyond the relative calendar,
the last valid day can be processed. Further ticks leave that date and the
in-game menu available for saving. The GUI identifies the engine limit,
and headless runs stop instead of retrying a blocked day. Loading a save
at the limit derives the same stop from its date. The load-time repair
of stale unit arrivals also leaves them alone when no next date exists.

Timed national and provincial modifiers calculate their expiry in wider
arithmetic. An expiry after the last valid date is stored as that date.
The removal condition is strictly earlier than the current date, so an
expiry at or beyond the last date stays active through the last playable
day. The display describes that lifetime without showing a guessed
expiry. Zero still denotes an explicitly permanent modifier. Renewal
still keeps the later finite expiry and a permanent modifier takes
precedence. Script durations above 32,767 days produce a compiler error
before narrowing to the existing signed operand. Existing saved values
remain in the same format, including any previously wrapped expiry.
The game does not attempt to infer and repair the original date of an
already wrapped modifier.

Calendar stopping and modifier expiry do not qualify other date consumers.
The following risks apply when the relevant operation occurs sufficiently
close to the physical boundary.

| Consumer | Evidence | Risk and retest |
|---|---|---|
| Deferred events | `scripting/effects.cpp` adds a delay to the current date before scheduling. TGC `events/ASTFlavor.txt` contains delays of 9,650 days. | High near the boundary. An overflowing dispatch may run early. This delay could overflow from 1989-01-03 with the 1836 start if scheduled that late. Test each event queue with an intended date after the last valid day. |
| Event timeouts | `scripting/events.cpp` and `gui/gui_event.cpp` add the response period to the issue date | High near the boundary. At the default 30 days this can start on 2015-05-07 for TGC. Marked campaign recap options use elapsed-day checks in development. Validate ordinary GUI and default-choice handling together. |
| Diplomatic request timeouts | `gamestate/diplomatic_messages.cpp` and the request GUI add `alice_message_expiration_days` to the message date | Medium near the boundary. At the default 15 days a request may be declined prematurely from 2015-05-22 for the 1836 start. Test expiry, available responses and the displayed date together. |
| Elections, influence sanctions and peace terms | `culture/politics.cpp`, `gamestate/commands.cpp` and `military/military.cpp` construct deadlines | Medium to high near the boundary. A wrapped deadline can prematurely end the effect. Test each comparison at the limit, including disarmament, reparations, treaties and truces. |
| Bankruptcy state | `economy/economy.cpp` maintains a separate bankruptcy deadline in addition to the corrected modifiers | Medium near the boundary. Validate the banking rules and budget UI along with that deadline. |
| Movement and arrivals | `military/military.cpp` calculates travel and scheduled arrivals | High near the boundary. An arrival beyond capacity should stay pending. Validate the route, queue and arrival checks separately. |

The dates above are arithmetic thresholds. They do not establish that the
corresponding operation can be triggered then. With the 1836 start, the TGC
modifier durations of 23,725 and 14,600 days could already overflow from
1950-06-22 and 1975-06-16 respectively. The wider expiry calculation covers
those durations. The reviewed remaining fixed delays did not reveal a new
blocker by 1976. Travel and other variable delays need their own checks.

The `[calendar]` tests exercise the calculation with 1836, 1900 and 2000
starts, round-trip a save section, and dispatch queued tick commands in
host and client modes in process. They also call the headless loop on the
loaded date at capacity. Session transport, GUI interaction and complete
scenario and save files remain outside this verification.

## Optional national event conclusion (development)

Use `has_global_flag = alice_single_player` inside the Project Alice branch
of a free national event trigger. The interpreter and FIF read the active
session mode on every check. The stored flag bit has no authority for this
reserved name. Keep the eligibility window, acknowledgement, pending lock
and alternative engine gates in script. Free events without MTTH run on
their usual 32-day scan schedule. An older binary sees an unset flag.

Use a safe first option and name the second `alice_offer_end_game`.
Localize that key for the ordinary close action. Both scripted options
should only release the pending lock. In single player the second button
toggles a separate confirmation row. Its index is never sent as a script
choice. Only that UI action can enter the final scene. The simulation
lock protects the recipient, pending event identity, timeout, command
queue and mode checks. If commands are queued, retry after processing.
The second option executes before the native transition, so mods must
avoid gameplay effects there. Save through the ordinary menu beforehand.
The final scene displays the current year, uses the current player and
scores and offers exit. Confirmation itself is transient.

A free offer restored in multiplayer stays hidden and follows the
ordinary first-choice timeout. Manual offers retain ordinary close
actions. An old automatic preference cannot silently consume the offer.
The two marked national event paths compare elapsed days for timeout
even at calendar capacity. Other event queues retain their existing rules.

Scenario 195 and save 47 retain their layouts. Rebuild the scenario
after changing event keys or gates. Use matching binaries and data on
all peers. The scenario digest cannot establish equal runtime logic.
The [native fixture](../tests/campaign_end_tests.cpp) exercises the parser,
event scan, save section, prompt and scene transition in process.
Rendering, physical input and network transport require separate checks.
The in-process TGC fixture separately exercised both profiles with 38
assertions. The then-adopted checkpoint predates these development changes.

### Integrated candidate 04.10

The isolated candidate commit `3c0f90c2d1594ef60454863f76219aba7cc5c5df`
has tree `c23d68d9c2dab84e5f9d23018aa84a4ebb7f1af3` on `8058dc80`.
The checkpoint at that qualification was `2937c7168f2fedbd24a434a9dd9f3b8ee0020e49`.
The local project archive `Q0410` contains the incremental bundle, raw
source hashes, build log, test selectors, case lists and results. Debug
and Windows x64 Release SSE each passed the same 87 Catch2 cases with
2,809 assertions and 87 CTest passes. The selection includes calendar,
modifier expiry, costs and forecasts, recap interaction, host/client
predicates, serialization and the consolidated combat, AI, logistics,
factory, historical OOB and strength regressions.

Ninja built Alice, AliceIncremental, AliceExtra, launch_alice and
tests_project. The runtime package in `Q0410/candidate` includes the
launcher, incremental engine, 141 Lua bindings and app-local dependencies.
The SHA-256 of SHA256SUMS.txt is
`8c9a432a7a8d5bb54a544e30649ffe0aae85a1855e0e74dbaa50050b321fff1b`.
Both Alice.exe and AliceSSE.exe have SHA-256
`31b524cc7d465bd15cd287fea868d1cc003364bd4555c6af0e024a0b0b47526d`.
The launcher has SHA-256
`2e6076d9c2960a225f4b31ea55843b2797aad8a168cf442d7a65005f5eeca990`.
The candidate excludes Alice512.exe. Single player can attempt that
variant first on AVX-512, then uses AliceSSE.exe without AVX2 or
Alice.exe by default. Host and join request AliceSSE.exe directly.
Keep other variants out of the launch directory and executable search
path. Process selection and network transport require separate observations.
[Integrated qualification matrix](https://github.com/Dumcem/The-Grand-Combo/blob/master/docs/deployment/runtime_lab_matrix.md#qualificazione-finale-del-mandato-04)

Both assembled profiles generated new format 195 scenarios and loaded
them successfully. The Timeline launcher started Alice.exe. The English
recaps and confirmation led to the native results with unchanged player
scores. Format 47 restored a pending automatic event without transient
confirmation. The military score changed from 252 to 209 upon reopening
the synthetic UK save and was back at 252 by March 6. Compare derived
statistics before and after reload and the first tick in a controlled
fixture before attributing this to the candidate. The player panel
displays rank, while the great-power grid follows great_nations order.

The Italian launcher does not imply Italian gameplay support. The
it-IT directory lacks the locale.txt consumed during locale registration
in system_state.cpp. Confirm fallback and CSV mapping before enabling it.
Default spoiler settings expose immediate flag changes in the English
recap. The 1976 title overlaps icons on the tested display. Review
spacing and the effect description independently from event behavior.
No real host/client transport was tested in the offline guest.

The ordinary Timeline save picker reopened limit.bin dated 5 June 2015.
Calendar limit persisted through Play and a resume attempt, followed
by exit 0 in tgc0410-timeline-limit. This covers the terminal stop only.
TGC 04.11.2 passed manual recap and continuation on Loader in 1976.
The Victoria II 3.04 decision and continuation in 1936 remain pending.
Both deployed Alice profiles retain the qualified recap scripts. At
that review the adopted checkpoint was 2937c7168f2fedbd24a434a9dd9f3b8ee0020e49.
For future deployment regenerate the scenarios with the corrected localisation CSV
and verify the package and launcher against the [adopted runtime](#adopted-runtime-and-qualified-package).

## Cultural candidate 06.09

Development base b1273cf5, then-adopted runtime 2937c716. Candidate 2955e596 uses scenario 196 and save 47. Rebuild scenarios and verify the checksum. Never select a stale AliceSSE or Alice512 beside the Release SSE package.

55e6b674 preserves national-only and mixed building effects and reserves sites per state and type. Ownership governs national credit. Existing sites remain upgradeable, including inherited naval bases. Review differences with native multisite rules separately. 7d741de5 folds valid masked lanes in order using the latest owner value and the operation metadata. The 34-province reproducer now yields 0.034 instead of 0.009. This synthetic difference does not measure campaign impact. The test seeds cached ownership counts for multiplicative resets. c0c091d7 resolves declared economic sprites in domestic and foreign slots and bounds level frames. Unknown numbered resources have no safe semantic fallback. Do not infer tooltip accuracy from frame tests.

Run Catch filters [building_modifiers],[building_state],[building_icons],[building_cost] in Release SSE and Debug. Recheck mixed owners, unowned and inactive lanes, repeated rebuilds, queues, inherited upgrades and reload. Generic accumulation and binding fixes merit upstream review after testing other layouts and modifiers. Seek agreement first on serialization and naval policy for state limits. Keep TGC values separate. No submission or adoption implied.

With The Grand Combo b91b1ccb8 both fresh format-196 scenarios generated and loaded. The engine exited normally after two responsive samples per profile. Diagnostics matched 02.12 byte for byte. A separate Core test process read 175 technologies, 623 inventions and six university unlocks, then crashed before the first order. Its harness omitted fill_unsaved_data after loading. This does not establish a crash in the packaged game. The isolated order and mask fixtures passed. Visual confirmation of high frames and foreign tooltips remains outstanding.

### Technology pictures and native automation (06.10)

For the image lookup at 9f0e14be, inspect both src/parsing/cultures_parsing.cpp and src/graphics/texture.cpp. The parser derives the path from the technology ID, checks TGA, DDS and PNG, and falls back to noimage.tga. Loading attempts the same-stem DDS first. A valid Core social_psychology.dds can therefore win over Timeline social_psychology.tga. Neither file names the distinct social_psychology_advanced technology. Check the effective file set before renaming a resource. The TGC 6af9161c3 native continuation (6204) excludes project_alice like 6200. Keep university orders under the engine builder. These are static observations. The package and format-196 receipts above remain tied to their original commits.

### Provincial construction and capital grants (07.03)

Local candidates against ee8d938c. A1 is ea71171b and A2 is fe7eba57 on top of A1. The combined tree matches all 19 source, localization and test hashes from 07.03. SSE Debug and Release each passed 20 cases (791 assertions) and the additional 29 cases (686 assertions) on that combined input. A1 alone was not separately built.

TGC 07.04 (0d5aff6d8) moves the railroad unlock to experimental_railroad. In parsers_declarations.cpp both the provincial activation and max_railroad = 1 set increase_building. culture.cpp adds each active source once on rebuild after clearing capacities. The effective inputs now yield 1 + 5 for Core and 1 + 6 + 5 for Timeline. The existing synthetic 3 + 6 and 249 + 6 reload tests exercise that mechanism independently of TGC. Retain the distinct physical limits and qualify construction, display and saved levels before expanding. A technology-only history now unlocks railroads immediately. Review Alaska's invention-only history and the costs of unsuccessful modernization grants in TGC separately.

Neither the then-adopted 2937c716 nor the earlier 2955e596 qualification includes these changes. No scenario or save layout change.

**A1.** In src/provinces/province.cpp, level_available requires L < M and L + trunc(p) < N. Use a positive max_level from the type's definition. An absent definition has a synthetic six and an omitted maximum parses as zero. Neither previously imposed a construction ceiling. Preserve the existing route-specific gates, including defined checks, with only the byte representation bound in those cases. An absent type gains no capacity from this fallback. Steam and CWE local samples declare positive limits for their three traditional types and omit the extra civilian definitions. A zero-as-disable convention is unproven.

Public validation and execution, private screening and enqueue, AI selection, provincial script queries, map and tooltips share the numeric rule. Keep political, ownership, siege, coast, project and state checks at their respective sites. Script queries have no party or spending test. Recheck reservations within batches. Existing university sites, national modifiers and naval fallback retain the 06 rules. No railway uniqueness is implied.

Once paid and ready, resolve_constructions tests the location owner's N and M without a fresh terrain veto. Keep the order and purchases if blocked. A permanently blocked order can occupy a slot indefinitely. Revisit explicit cancellation or refunds separately. Existing cancellation on actual ownership transfer and clearing on loss of all ownership are separate lifecycle rules. No downgrade on transfer between owners or loss of technology. Historical assignments and generic scripted level effects remain separate. The latter still clamp to N and can lower inherited levels.

**A2.** capital_railway selects either the capital or its administrative instance. Require ownership, control, no siege, no local rail project, and the site's applicable reservation rule. Apply one level per eligible site and signal the mesh only after a change. Ordinary national capacity applies to civilized recipients. Uncivilized grants compare L+p against M, independent of party and national unlocks. With the world flag also require L below the highest positive national capacity among landowners excluding rebels. A zero world maximum adds no restriction. This follows the observed Steam 3.04 branches at 008A49E0, 008A4880 and 00902B2B. The civilization mapping is an inference. Control and siege are conservative Alice eligibility rules. No transfer of the grant exception to ordinary orders. Re-evaluate the recipients at effect time. The predicate alone cannot guard unrelated costs in scripts that omit it.

**Boundaries.** M is signed 32-bit. L (saved) and N (rebuilt) use unsigned bytes. A technology or invention contributes one boolean increment per type. Stay within 255 cumulative sources. Conversion on history input and increments outside that range can wrap. The uint8_t frame count supports 255 frames including zero. Province strips and reverse map dots saturate independently. No railway array indexed by L was identified in the line shader. Keep naval levels within the separate eight-entry colonial points table pending bounds work. Do not extrapolate visual coverage or economic balance from the numeric tests.

Re-run the 06 building filters plus [factory_presence] in SSE Release and Debug, including both script interpreters. Review new layouts, missing maxima, stalled paid projects and transfer rules before integration. Compare upstream against [54f1003e](https://github.com/schombert/Project-Alice/commit/54f1003e2720ecd09144eccc2465008f06bf4e78). [PR 2333](https://github.com/schombert/Project-Alice/pull/2333) separated civilian checks, leaving the ceiling and capital stub open. Review A1 and A2 independently for upstream. Agree on order retention and legacy definitions for A1, uncivilized grants and zero world maximum for A2. Retire each local difference only after equivalent behavior and regressions on the adopted target.

### Mine development and investment orders (07.06)

Local candidate on 02c63daf. Historical 2937c716 and the upstream production blob 0a5a9622 still use raw geography for investment. The [February 2025 change](https://github.com/schombert/Project-Alice/commit/85b5fab0d83aac5300afbc1ba1883d92dc870e72) separated employment from modified capacity. Preserve that distinction.

* For is_mine, mine_development_limit derives H = G × max(0, 1 + owner commodity size + national mine size + provincial mine size). Read the ownership relation and aggregate modifiers, including overseas once. No land shares. Technology cannot seed geography, raise developed size S, hire workers or increase yield directly. Keep employment and full-utilization estimates on S.
* rgo_investment_tokens serves both private allocation and the totals used by factory estimates. Existing mines remain eligible for efficiency purchases. Empty sites need H at least one for expansion priority. Use H for expansion priority and zero that priority without room. Leave the employment factor and input purchases separate.
* plan_mine_expansion takes the ceiling as an argument so order accounting can be tested independently at H = G. Retain R = 0.9999 S per ordinary investment pass. For labor L = 20 (1 + S/100000), unit cost K = L times the basic education wage, budget X and fill probability a, order d = min(max(0,H−R), clamp(X/K−1,0,500)). Demand Ld, spend Kad and add ad to R. Invalid costs or availability suppress orders. Preserve excess capacity through transfers or revocation subject to ordinary decay. Unowned provinces skip investment. Explicit resource changes and history retain their separate grants. Farm allocation, subsistence and serialization are unchanged.
* MSVC SSE Debug and Release each passed [mine_growth] (5 cases, 80 assertions), plus [building_state], [building_icons], [building_modifiers], [building_cost] and [factory_presence] (20 cases, 791 assertions). The fixture round-trips scenario and save sections, rebuilds technology effects, changes ownership directly and exercises efficiency purchases above the ceiling. No campaign, deployment or new checkpoint in 07.06. The follow-up plan was to regenerate and load both TGC profiles, check presimulation and restart, territorial modifier refresh and the monetary mine seeded in every province. Reassess extreme terrain and event bonuses before calibration.
* Propose order accounting separately upstream after agreeing on limiting orders before labor rationing. Discuss the development ceiling independently with upstream maintainers before a PR, especially monetary mines and mods with extreme modifiers. Retire each change only on equivalent tested behavior. No farm contract or land reform is implied.

### Economic roles and agricultural development (07.07)

Local changes against bd82a0a5 (mining code 7a82773a, tests 1278d580). The checkpoint at the time was 2937c716.

**B / 07-D03.** poptype_file::can_build used to overwrite a single ID during unordered map traversal. Collect enabled builders during parsing and resolve after production templates. Accept a lone custom type. Among several, prefer factory template owners, then the conventional capitalists name within the best group, then lexical order with a warning. No candidates leaves the role unset with a warning. Persist the resolved ID in the existing scenario definitions. Do not infer additional investment rights from the candidate list.

TGC has both capitalists and post_revolt_bureau enabled. Four factory templates point to capitalists. Archived 06.09 scenarios instead selected the bureau. The role affects land weights, investment, profit distribution, factory input costs, AI and UI. Preserve bureau scripts and administration income. Check recruitment independently (pioneers and soldiers). The upstream parser at 2fd954fe has the same overwrite. A general fix merits a separate proposal after agreement on ambiguous data and checking mods without owners.

**C / 07-D04.** province.rgo_land is saved per commodity. Seed non-mines once from developed jobs after history and initial distribution before presimulation. Never reseed on reload, transfer or modifier refresh. The existing active investment path retains 0.9999 of both jobs and land. Leave inactive holdings occupied. Derive shared free area F from rgo_base_size less retained farm land, floored at zero. Each crop can request at most max(0, min(F, potential − retained land)) times its positive density (one plus owner commodity, national farm and provincial farm size, overseas included once). An empty site needs room for one job. Preserve efficiency investment in developed sites.

Use the 07.06 order cost and budget rule. Scale feasible orders by min(1, F / total requested area) before labor demand. Charge only filled jobs, add their area at current density and leave unused money available. No final stock rescaling. set_rgo retains explicit geography and grants historical density up to actual free area. A full site can unlock a good without jobs. Falling limits block incompatible expansion. Subsistence still uses its own land share and can overlap commercial land. Revisit that overlap during economic review. This density contract is fork design. Defer upstream submission pending economic evidence and agreement on persistence.

**Data and verification.** Regenerate dcon bindings from dcon_generated.txt. Save 48 replaces 47. Scenario 197 embeds that save (196 at bd82a0a5, 195 at the previous checkpoint). Regenerate scenarios and start new saves. No inferred historical density. Scenario checksum coverage alone cannot validate role and saved land. Storage adds four bytes per province and good before padding. Linear scans plus transient orders per province, no performance benchmark.

MSVC SSE Debug and Release each passed [economic_roles], [farm_growth], [mine_growth] (10 cases, 354 assertions) and the five 07.06 building filters (20 cases, 791 assertions). These include section reloads and synthetic changes of owner. See the 07.08 qualification below for the consolidated build. Track roles, land and jobs through modifier refresh and territorial changes. Separate income, input and investment effects from density and order accounting. Reassess after upstream changes to parsing, investment or serialization.

### Factory throughput explanation (A7, qualified in 07.15b)

The previous 7a0d9023 and tgc at b886c31f use /1000 for the scale in
factory_operation::explain_throughput_multiplier but /100 in production.
The local candidate shares a constexpr divisor of 100.f, preserving the
production expression and order. Ten levels now display 1.10 instead of
1.01. The corrected explanation also feeds derived input and output
estimates and provincial GDP breakdowns in the UI cache, map and trade
dashboard. No simulation or AI consumer of this breakdown was found.
This does not address the separate output approximation or imitate_consume.

MSVC x64 SSE Debug and Release, tests_project, [factory_throughput]:
one case, 13 assertions per build. Compare zero, one and ten levels with
non-neutral modifiers against the production multiplier and an independent
product. Together with [factory_presence], [mine_growth], [farm_growth]
and [economic_roles], 14 cases and 530 assertions per build. No visual,
scenario or campaign qualification. Upstream cd99f65a still shows the
discrepancy. A standalone upstream correction is worthwhile after rechecking
callers and test dependencies. Reconcile on equivalent upstream coverage or
changes to throughput, GDP consumers or the scale formula. No adoption.

### 07.15a technical changes

The 07.15c checkpoint c11e519f includes the three A7 commits above and two independent fixes. No change to general production, AI weights, movement or construction rules.

* e4c33eb2 binds only the railroad legend s2_label to building_ceiling, the same denominator as the infrastructure map. Use the actual definition on every update. The blue and green gradient endpoints are 0 and M. Construction restrictions may override the gradient. Neither the national allowance nor a maximum observed on the map is suitable. Check all 12 packaged locales with [rail_legend], M6/10/12, missing and omitted definitions (255), N9. Recheck clipping and directionality in the packaged UI.
* c11e519f handles factory_goods_throughput explicitly in technology_contents. The 7a0d9023 parser tries a unit group, rejects the commodity key and then the unknown unit type. There is no modified_units insertion for the affected TGC groups. A same-named unit in another mod would formerly have intercepted this group. Victoria II 3.04 stores the technology modifier per commodity and uses it in production. See the TGC runtime matrix 07.15a for paired saves. Delayed invention discovery or a generic output bonus would change the contract.
* Both research paths resolve commodities through the same parser helper. The scenario holds a separate technology vector of commodity modifiers. Active flags in save 48 drive reconstruction after clearing the derived national totals. Require scenario 198, regenerate scenarios, and start new games for qualification. No guarantee that old saves belong to the new scenario. Preserve the existing scale of newly built factories and the investment efficiency formula. The goods component changes those two factors, not the current local flow directly. The investment calculation is extracted without changing operation order. Technology descriptions use the existing localized throughput entry.
* Q0711 MSVC x64 SSE Debug and Release each passed 39 cases and 1600 assertions across [goods_throughput], [rail_legend], [factory_throughput], [research_supply], [research_cost], [factory_presence], [mine_growth], [farm_growth], [economic_roles] and [building_state]. Includes paid research, repeated scripted grant, invention stacking, removal, section round trip, two rebuilds, control commodities and real factory creation. Generated DCon, parser, FiF and Lua headers matched across configurations. No change to the Lua surface for commodity modifier vectors. Reuse only with matching source and generated files. The Release Alice.exe SHA-256 is 04946605201dd23d50d066a9c437b44daa0086b769cf8719cf47633392aaeac6. This is not a qualified package.
* At [upstream cd99f65a](https://github.com/schombert/Project-Alice/tree/cd99f65a44390aaae85e70a096a6ac429f598d9d) the scale discrepancy, fixed English Level 6 and invention-only parser group remain. Targeted issue, PR and commit searches found no equivalent fix. Reassess at integration. A7 is separable. The legend is a good general candidate after matching upstream ceiling semantics. Consider the throughput change separately after integrated testing and agreement on the scenario version and binding generation. Both features can benefit other mods. Neither requires adopting TGC economic data.

### 07.15b integrated qualification

Code c11e519f0971bffe7a4127284923e575884fc7e7, tree 1cc29f11c3d883b711a2de2a2075c79874ef48c0. bdc02da2 changed only this document. Qualified before adoption in 07.15c. No operational installation. The separate 2026-12-30-c11e519f-win64-sse-runtime package has 719 files, 141 unchanged Lua modules and SHA256SUMS.txt digest 45141b1c2efcc787e6cc79daaa3e943c1b7001fe6109826ed41cf94b4443fdba. Reconfigure the launcher when the asset inventory changes. A cached glob omitted six new mapmodes.csv files. The dry run after reconfiguration showed only those six copies. Check all tracked assets and generated Lua before packaging.

Q0711 MSVC x64 SSE Debug and Release each passed 121 of 121 selected Catch cases with 10,685 assertions and 120 CTest cases. The hidden building benchmark runs in Catch. Of 190 registered cases, the qualification set extends 07.08 by five cases across the three new tags. TGC a4b05db1e generated and loaded fresh 198 scenarios for both profiles. The four Timeline errors disappeared without changing the 320 warnings. Actual technologies 262 and 274 add 0.05 and 0.10 to commodities 21 and 19. Inventions raise the totals to 0.08 and 0.20. Cement stays unchanged. Two save 48 cycles per profile preserved active sources, reconstructed bonuses and land. The auxiliary university check now expects 853 Timeline inventions based on the updated inventory. It reuses the exact exported scenario after the initial obsolete count of 856 stopped the probe before any orders.

With the Core LondonA7 save, all seven factories at ten levels report scale 1.10 and agree with production. The ammunition tooltip shows 63.81% overall against 0.638073 in the probe. The inherited +110.00% label denotes a multiplier, a 10% increase. Revisit the wording during localization review. English map legends show Level 6 and Level 10. Simplified Chinese shows 6 级 on Core. Eight locales are selectable in this build. The twelve tested CSV files include four without locale.txt. No changes to locale registration.

See the [07.15b runtime evidence](https://github.com/Dumcem/The-Grand-Combo/blob/master/docs/deployment/runtime_lab_matrix.md#0715b) in the corresponding TGC checkout. Recheck on changes to serialization, modifier consumers, map layout or localization. No migration, extended campaign or multiplayer claim.

### Economic and infrastructure qualification (07.08)

Qualified build 7a0d90237f50364a20c6f80ee5c1b37693e16614 includes 14dec63c for role selection and e6ebc3fa for farm development. Adopted after qualification on 26 December 2026. Windows x64 SSE Release, MSVC 19.44.35228, 713 packaged files including 141 matching Lua modules. SHA-256 of SHA256SUMS.txt is 7ffada826ac7e5952997c033088c5599bba5ef8e41d0f65c789943d2252e90ba. Preserve generated province land accessors. Use new scenarios and saves.

Debug and Release each passed 116 Catch cases with 10,399 assertions and 115 CTest cases. The hidden building benchmark ran in Catch. Fresh TGC 0eb72d5e2 Core and Timeline 197 loads passed. Separate Release probes verified university orders and two compressed save 48 cycles per profile without advancing time. Capitalists, developed jobs, occupied land, reconstructed bonuses and building limits stayed stable. The probe calls file APIs and fill_unsaved_data, without exercising the UI command or player switching. No migration or multiplayer claim. See the [runtime matrix](https://github.com/Dumcem/The-Grand-Combo/blob/master/docs/deployment/runtime_lab_matrix.md#0708) for receipts.

The initial commercial land excess predates presimulation. Do not normalize it on load. The two late precious_metal grants are TGC setup decisions. Reassess monetary output and extreme modifiers before balancing. A small end-of-step employment excess also exists in the earlier candidate. Recheck if it grows beyond a decay step. The subsequent adoption leaves economic calibration open.
