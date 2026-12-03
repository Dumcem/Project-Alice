# Maintaining the TGC fork of Project Alice

The `tgc` branch is the Project Alice variant maintained for The Grand Combo
(TGC). Its scope is the engine behavior TGC needs. TGC adopts supported engine
baselines through its own explicit compatibility decision.

## Branches and synchronization

- `upstream/main` tracks `schombert/Project-Alice`. The fork's `origin/main`
  mirrors it through fast-forward updates.
- `origin/tgc` combines the official base with justified and validated TGC
  differences. Record each difference's upstream reference, rationale and
  regression evidence.
- Keep upstream contributions in independent branches such as `codex/*`.
  Integrate their verified revisions into `tgc` with traceable provenance.

For each checkpoint, fetch the official base, review the changes relevant to
TGC, and reassess which local differences still serve a demonstrated need.
Integrate upstream by default and carry justified fixes across conflicts and
automatic merges. Compare merged fixes and alternative upstream
implementations against the local behavior. Replace an equivalent or better
verified implementation and remove duplicate code.

Run regressions for the retained differences and their interactions,
proportionate to the changes. Check scenario and save formats when a change
affects persisted data or compiled scripts. Publish the consolidated branch
after validation and keep a stable reference to the latest validated build
with its upstream revision, build configuration, test results and checksums.

## Windows runtime packages

Include the generated DataContainer-Lua bindings from `assets/lua/engine`
for the same build as the executable. The launcher output directory can
omit this subtree because CMake generates it in the source tree. Check the
packaged binding inventory and hashes alongside the executable, libraries
and other assets. Generate one scenario from the assembled package in an
isolated run to check the launcher and Lua startup before qualifying it.

## Upstream contributions and follow-up

For every local fix or improvement, assess whether it benefits Project Alice
independently of TGC and whether proposing it is worthwhile. Record the
recommendation and any reason to defer it. Obtain the project owner's explicit
authorization before preparing or submitting a minimal, independently
testable upstream patch.

Review submitted PRs periodically and during checkpoint reviews. Track
maintainer comments, change requests, CI results for the current PR head,
review decisions, merges and alternative upstream implementations. Evaluate
feedback on its technical merits. Apply pertinent, substantiated corrections
to `tgc` and rerun the affected regressions.

Keep locally validated fixes available while PRs are awaiting review, rejected,
closed or otherwise unmerged. Upstream acceptance and local suitability are
separate decisions. Use contributions and verified upstream replacements to
reduce divergence while preserving TGC functionality and the fork's autonomy.
