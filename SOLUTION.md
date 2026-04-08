# SOLUTION.md

This file is the algorithm notebook for the contest solver.

## 1. Purpose

- Focus only on solving strategy, geometry reasoning, algorithm evolution, and experiment conclusions.
- Keep the record efficient, factual, and easy to scan.
- Prefer objective evidence over intuition-only claims.

## 2. Scope

Include:

- problem understanding;
- mathematical or geometric observations;
- candidate solution ideas;
- complexity expectations;
- experiment results;
- failure cases;
- discarded directions and why they were rejected;
- next-step decisions.

Do not include:

- source code;
- pseudo-build scripts;
- shell commands;
- compiler options;
- environment setup notes;
- dependency details;
- Git workflow details.

Those belong in `AGENTS.md`, commit messages, or execution logs, not here.

## 3. Writing Rules

- Be objective and conservative.
- Mark assumptions clearly.
- Distinguish facts, inferences, and guesses.
- Record negative results honestly.
- Do not cherry-pick only successful experiments.
- If a claim is not yet verified, label it as unverified.
- Keep wording neutral and avoid overstating confidence.

## 4. Suggested Entry Format

Use the following structure for each meaningful update.

### Date / Version

- Example: `2026-04-08 / v0.3`

### Goal

- What exact algorithmic question is being addressed?

### Current Understanding

- What is known from the statement, judge behavior, or prior experiments?

### Hypothesis

- What idea is being tested?
- Why might it help correctness or speed?

### Method

- Describe the algorithmic change at a high level.
- Do not paste code.

### Expected Impact

- What should improve?
- Correctness, robustness, speed, or query complexity?

### Experiment Summary

- Which practice sets or scenario families were checked?
- What happened?

### Result

- Success, partial success, or failure.
- Include concrete observations, not vague impressions.

### Risks / Open Questions

- What is still uncertain?
- What edge cases may still be wrong?

### Next Decision

- Keep, revise, or abandon this direction?

## 5. Result Recording Style

When recording test outcomes, prefer concise structured summaries such as:

- `practice_1`: correct / fast / stable
- `practice_3`: correctness suspicious on concave-heavy cases
- `practice_6`: runtime improved, but tie-handling still uncertain

If exact metrics are available, record them in plain language, for example:

- correctness count;
- relative runtime trend;
- whether behavior improved or regressed;
- whether a specific edge case was fixed.

## 6. Quality Bar

- Every entry should help future decision-making.
- If an entry does not change understanding, it should be shortened or omitted.
- Prefer one strong paragraph over several vague paragraphs.
- Keep the notebook cumulative, but prune noise when needed.

## 2026-04-08 / v0.4

### Goal

- Rebuild the current best known single-file solver into `Linux/solution/Solution.cpp`.
- Keep the convex/non-convex split, but improve robustness of non-convex preprocessing and reduce hidden-data regression risk.

### Current Understanding

- The reference `332360.cpp` already has a strong overall structure: convex cases use SAT; non-convex cases approximate the overlap region through triangle-pair Minkowski cells, then answer each query by nearest-point search on the union boundary.
- Practice data confirms that this family is already much faster than the official demo on complex non-convex cases.
- The main risk is not average-case speed on practice data, but preprocessing degeneration and boundary misclassification under larger or more overlapping hidden cases.

### Hypothesis

- Three changes should improve safety without changing the outer algorithm:
- First, replace scattered tolerances with role-based epsilons so convex and non-convex paths share the same touching-vs-overlap semantics.
- Second, deduplicate exact Minkowski cells before containment pruning, and avoid pruning near-equal-area cells unless they are truly equivalent or have strict interior inclusion.
- Third, try grid-based edge candidate generation for boundary segmentation, but retain a fallback if grid references explode.

### Method

- Built a new `Solution.cpp` from the `332360.cpp` structure and kept the same interaction protocol.
- Reworked ear clipping so ear-point checks only inspect currently reflex vertices instead of all live vertices.
- Canonicalized convex hull start points, removed exact duplicate Minkowski cells, then applied stricter containment pruning.
- Replaced the boundary edge all-pairs stage with a hybrid strategy:
- Use a box grid when edge-box references stay moderate.
- Fall back to the original x-sweep style candidate scan when grid insertion count becomes too large.
- Tightened outer-boundary acceptance so a kept subsegment must behave like a true union boundary at the midpoint and must remain free in the outward probe direction.

### Expected Impact

- Preserve the good practice-set runtime of the previous solution family.
- Reduce the chance of hidden-case failures caused by duplicate cells, near-equal containment mistakes, or contact points being classified as overlap.
- Prevent preprocessing blowups caused by a single candidate-generation strategy.

### Experiment Summary

- Practice regression was run on `practice_1` through `practice_7`.
- A first pure-grid boundary candidate implementation failed on `practice_3` by exceeding the 1 second preprocessing limit.
- After switching to the hybrid grid-or-sweep candidate stage, all seven practice sets passed again.
- Two small convex sanity checks were also verified:
- exact side contact returns zero vector;
- half-overlap of two unit squares returns the expected shortest separating vector along the x-axis.

### Result

- Final `Solution.cpp` passed all official practice files under the Linux runner.
- Observed total times after the hybrid fix were approximately:
- `practice_1`: 6.9 ms
- `practice_2`: 7.1 ms
- `practice_3`: 11.3 ms
- `practice_4`: 7.6 ms
- `practice_5`: 7.7 ms
- `practice_6`: 8.8 ms
- `practice_7`: 8.9 ms
- Compared with the previous `332360.cpp` baseline, the final build stayed in the same order of magnitude and remained far faster than the official demo on non-convex-heavy sets.

### Risks / Open Questions

- The non-convex path still depends on triangle-pair Minkowski cell construction, so extreme hidden cases with much larger effective boundary complexity may still create many cells and subsegments.
- The current boundary acceptance rule is more conservative than before; it appears correct on practice data, but hidden cases with very tight multi-cell contacts may still need additional tuning.
- Grid fallback threshold is heuristic rather than theoretically optimal.

### Next Decision

- Keep this direction as the submission candidate.
- If further score gains are needed, profile the non-convex preprocessing stages on larger synthetic cases before attempting any deeper algorithmic rewrite.

## 2026-04-08 / v0.5

### Goal

- Move from triangle-only preprocessing toward a lower-cell-count non-convex pipeline.
- Verify whether structural preprocessing changes can produce visible local speed gains where the previous robustness-only update did not.

### Current Understanding

- The previous `v0.4` solution remained correct on practice data, but its outputs still matched `332360.cpp` exactly and the official score did not move after submission.
- That suggests hidden data did not trigger the new robustness logic strongly enough, so the next improvement must come from reducing preprocessing structure size rather than only adjusting tolerances.
- Profiling was still missing, so the exact cost split inside the general path was not directly visible.

### Hypothesis

- Three linked changes may reduce non-convex preprocessing cost without changing the outer correctness model:
- First, replace triangle-only decomposition with triangle generation followed by greedy convex-part merging, so the general path works on fewer, larger convex parts.
- Second, build each convex-pair Minkowski cell exactly from all pairwise vertex differences of the two convex parts, rather than keeping a triangle-specialized constructor.
- Third, reduce overhead in cell deduplication and edge-pair generation through signature bucketing and sort-and-unique pair processing.

### Method

- Reworked ear clipping to maintain an explicit ear queue and revalidate candidates lazily, with a full rescan only as a recovery path.
- Added a convex decomposition stage:
- triangulate first;
- convert triangles to convex parts;
- greedily merge adjacent parts when the convex hull of their combined vertices preserves total area, which indicates that the union remains convex.
- Replaced triangle-pair cell construction with convex-part-pair cell construction using the convex hull of all pairwise vertex differences.
- Replaced exact-cell full sorting with hash-bucket deduplication based on vertex count, quantized area, quantized bounding box, and a quantized edge-sequence hash, followed by exact geometric comparison only inside hash buckets.
- Replaced grid candidate deduplication in boundary building with pair-key collection plus sort-and-unique, while keeping the existing grid-or-sweep fallback.
- Added local-only profiling hooks controlled through an environment variable and printed only to stderr.

### Expected Impact

- Reduce the number of convex pieces produced from moderately concave polygons.
- Reduce the number of pair cells, boundary edges, and downstream boundary segments in the general solver.
- Make preprocessing hotspots measurable, so future micro-optimization can target actual dominant stages instead of inferred ones.

### Experiment Summary

- The updated solver was validated again on `practice_1` through `practice_7`; all files passed.
- A profile sample on `practice_3` showed:
- `A` stayed as one convex part;
- `B` decomposed into `71` convex parts;
- pair-cell count was `71`;
- boundary edge count was `738`;
- final boundary segment count was `53`;
- preprocessing time was dominated by decomposition rather than by cell pruning or per-query work.
- The new `Solution.cpp` was compared again with `332360.cpp` on all seven practice files.

### Result

- The new version remained correct on all practice files.
- Observed total times for the new `Solution.cpp` were approximately:
- `practice_1`: 6.61 ms
- `practice_2`: 7.55 ms
- `practice_3`: 9.56 ms
- `practice_4`: 7.55 ms
- `practice_5`: 7.49 ms
- `practice_6`: 9.17 ms
- `practice_7`: 8.18 ms
- Average practice time was about `8.01 ms`.
- Observed total times for `332360.cpp` in the same local environment were approximately:
- `practice_1`: 7.81 ms
- `practice_2`: 8.07 ms
- `practice_3`: 9.93 ms
- `practice_4`: 7.56 ms
- `practice_5`: 8.62 ms
- `practice_6`: 8.38 ms
- `practice_7`: 9.60 ms
- Average practice time was about `8.57 ms`.
- Relative to the previous best local baseline, the new structure improved average practice runtime by roughly `6%`, although `practice_6` still regressed slightly.

### Risks / Open Questions

- The convex-part merge is greedy rather than globally optimal, so some polygons may still decompose into more parts than necessary.
- Convex-pair cell construction is exact in geometry but still uses all pairwise vertex differences before taking a convex hull; this is simpler than a linear-time edge-merge Minkowski builder, but not yet asymptotically optimal.
- Profiling shows decomposition itself is now a major stage on at least some cases, so further gains may need to come from more efficient part merging or a better convex decomposition algorithm rather than from later boundary code alone.
- Practice data improvement does not guarantee official-score movement if hidden data has a different structure mix.

### Next Decision

- Keep this version as the active candidate.
- Next focus should be one of two directions:
- either improve convex decomposition quality and cost;
- or replace the current convex-pair Minkowski construction with a true linear edge-merge implementation if profiling shows pair-cell building becoming dominant on larger synthetic cases.

## 2026-04-08 / v0.6

### Goal

- Run a correctness-first experimental round instead of assuming that additional local speed work will raise the official score.
- Add local diagnostics that can expose hidden-style touching, boundary, and parity mistakes without changing the submission protocol.

### Current Understanding

- The previous `v0.5` build improved some local preprocessing stages, but the official score still did not move after submission.
- That means local practice speed alone is not a reliable proxy for score gain, and the next iteration must first check whether hidden correctness risks actually exist.
- Earlier profiling also showed that after convex-part merging, `practice_3` no longer spent most of its time in raw cell construction; later stages and query cost mattered again.

### Hypothesis

- The general path still has two plausible hidden-data risks:
- false-positive boundary subsegments kept during union-boundary construction;
- nearest-boundary candidates that are numerically close but do not cleanly represent the true first exit point.
- If those risks can be reduced while keeping convex/general parity on custom cases, the solver may become more robust even if practice timing does not improve.

### Method

- Added `HUAWEI_FORCE_GENERAL=1` to force convex inputs through the general path for local parity experiments only.
- Tightened cell pruning so a contained cell is removed only when it is geometrically equivalent to a larger cell or has a strict interior witness inside that larger cell.
- Tightened union-boundary acceptance so a kept subsegment must have:
- midpoint on the union boundary;
- an inward probe strictly inside the owner cell and still inside the union;
- an outward probe strictly outside the union.
- Added a fallback re-selection path in the general solver:
- use the nearest boundary point first;
- only if the candidate endpoint still looks suspicious, scan a few nearest boundary segments and related owner-cell half-planes to find the shortest locally valid replacement.
- Replaced global all-pairs convex-part merging with adjacency-driven merging from triangulation neighbors.
- Replaced convex-pair Minkowski construction from all pairwise vertex differences with a linear edge-merge style builder followed by convex cleanup.

### Expected Impact

- Improve confidence that touching and first-exit semantics match the intended “contact is not overlap” rule on both convex and concave cases.
- Reduce the chance that a numerically bad boundary segment or nearest-point choice survives into final query answers.
- Lower decomposition cost on merge-friendly polygons by avoiding global pair scanning.

### Experiment Summary

- Local correctness experiments were run on custom rectangle, concave-slot, symmetric-square, convex-parity, and merge-friendly stair cases.
- Observed outcomes:
- rectangle touching and outside points returned zero;
- slight interior offsets returned the expected tiny nonzero MTVs;
- concave-slot touching points also returned zero while slight penetrations returned the expected axis-aligned MTVs;
- convex SAT and forced general mode matched exactly on a unique-solution convex test;
- symmetric identical squares produced different but equally short answers between SAT and forced general mode, which is acceptable because the judge allows multiple shortest answers;
- a merge-friendly stair polygon with 12 vertices decomposed to 5 convex parts after merging, confirming that adjacency-based merging does reduce piece count.
- Official practice regression was rerun on `practice_1` through `practice_7`; all files passed.
- Profile samples showed:
- `practice_3`: `partsB = 76`, `general.build ≈ 2.9 ms`, query time `≈ 4.98 ms`;
- `practice_7`: `partsB = 4`, `general.build ≈ 0.17 ms`, query time `≈ 3.71 ms`.

### Result

- The new build preserved all checked local correctness properties and strengthened general-path diagnostics for future investigation.
- However, local practice timing did not become a clear win over `332360.cpp`.
- Observed total times for the new build were approximately:
- `practice_1`: 7.40 ms
- `practice_2`: 7.04 ms
- `practice_3`: 9.89 ms
- `practice_4`: 8.09 ms
- `practice_5`: 8.13 ms
- `practice_6`: 9.06 ms
- `practice_7`: 9.06 ms
- Observed total times for `332360.cpp` in the same environment were approximately:
- `practice_1`: 6.65 ms
- `practice_2`: 7.68 ms
- `practice_3`: 9.73 ms
- `practice_4`: 7.76 ms
- `practice_5`: 7.87 ms
- `practice_6`: 8.25 ms
- `practice_7`: 8.95 ms
- So this round improved local confidence in correctness-oriented behavior, but did not produce a stable local timing advantage strong enough to justify assuming a score gain.

### Risks / Open Questions

- The fallback candidate validation improves robustness but still adds some query-side overhead on general cases.
- No custom experiment in this round produced a proven hidden-style failure in the previous version, so the practical correctness gain is still evidence-supported but not yet benchmarked against a known failing case.
- The new adjacency merge reduced decomposition overhead, but end-to-end timing still depends heavily on query-side boundary checks; more speed work must attack that cost specifically.

### Next Decision

- Keep this version as an evidence-rich experiment commit rather than assuming it is a better submission candidate.
- If the next round stays correctness-first, the focus should be on finding an explicit failing case for the older solver.
- If the next round returns to performance work, it should target cheaper general-query validation or a more compact union-boundary representation rather than more preprocessing rewrites.

## 2026-04-08 / v0.7

### Goal

- Reconcile the local experiment results with the official score outcome after submitting the `v0.6` branch.
- Restore a safer submission baseline before attempting another optimization round.

### Current Understanding

- The official score dropped from `332360` to `328800` after submitting the `v0.6` solver.
- Local practice outputs of `v0.6` and `332360.cpp` were still identical on `practice_1` through `practice_7`, so the regression is not explained by visible practice-answer divergence.
- The remaining plausible causes are:
- hidden-data correctness loss in geometry-heavy cases;
- hidden-data runtime regression large enough to hurt the score;
- or both together.

### Hypothesis

- The `v0.6` round changed too many geometry-sensitive pieces at once:
- adjacency-based convex-part merging;
- linear convex-pair Minkowski construction;
- stricter boundary-segment filtering;
- fallback query-side revalidation.
- Even though these changes looked locally reasonable, the official score result is strong evidence that this bundle is not a safe submission path.

### Method

- Treated the official score as the highest-priority evidence.
- Restored `Linux/solution/Solution.cpp` to the earlier `a9a0046` implementation, which had already been validated locally and did not reduce the official score.
- Kept the notebook history intact so the failed `v0.6` direction remains documented and does not get retried casually.

### Expected Impact

- Recover the previous safer baseline before any new experiment.
- Prevent future optimization rounds from inheriting hidden-risk geometry changes that have already been disproven by the online score.

### Experiment Summary

- Compared `v0.6` and `332360.cpp` outputs directly on `practice_1` through `practice_7`; no output differences were observed.
- This increased confidence that the official regression came from hidden-only behavior rather than from obvious practice failures.

### Result

- The active solver source was reset to the earlier robust hybrid baseline from `a9a0046`.
- The main conclusion is negative but useful:
- the `v0.6` package of correctness-first geometry changes is not a promising submission candidate despite passing local checks.

### Risks / Open Questions

- The exact hidden-data failure mode is still unknown.
- No local counterexample has yet been found that reproduces the online regression.
- Future optimization must isolate changes much more narrowly so any score movement can be attributed with confidence.

### Next Decision

- Use the restored `a9a0046` solver as the active baseline.
- The next optimization round should change only one high-leverage subsystem at a time.
- The best remaining target is likely query-side efficiency in the general path, but only if the geometry semantics are left unchanged.

## 2026-04-08 / v0.8

### Goal

- Recover from the failed `v0.6` submission while still making measurable local progress.
- Restrict changes to low-risk data-structure optimizations that do not change geometric semantics or practice outputs.

### Current Understanding

- The restored `a9a0046` baseline is the safest known candidate after the `v0.6` online regression.
- The remaining opportunity is to reduce preprocessing overhead without touching the triangulation semantics, containment semantics, or boundary classification logic.

### Hypothesis

- Two container-level changes should be low risk:
- deduplicate exact cells through signature bucketing before exact comparison, instead of globally sorting all cells;
- replace grid-bucket pair deduplication in boundary construction from `unordered_set` insertion to collect-sort-unique, which preserves the same candidate pair set while reducing hash overhead.
- Since both changes still finish with the same exact geometric comparisons and the same final sorting of split parameters, practice outputs should remain unchanged.

### Method

- Kept the restored `a9a0046` geometry logic unchanged.
- Added signature-based hashing for `dedupExactCells`, but still require `cellEquivalent` before dropping any cell.
- Replaced `unordered_set<uint64_t>` pair dedup in `buildBoundarySegments` with a `vector<uint64_t>` plus sort-and-unique, then processed the same unique edge-pair set.

### Expected Impact

- Lower preprocessing overhead on non-convex cases with many repeated cells or many bucket candidate pairs.
- Preserve all visible outputs and hidden-behavior semantics of the safer baseline.

### Experiment Summary

- Direct output diffs against `332360.cpp` were rerun on `practice_1` through `practice_7`; no output differences were observed.
- Official practice regression was rerun on all seven practice files; all passed.
- A fresh same-session timing comparison against `332360.cpp` was also rerun.

### Result

- The updated build stayed output-identical to `332360.cpp` on all visible practice cases.
- Observed total times for the updated `Solution.cpp` were approximately:
- `practice_1`: 6.88 ms
- `practice_2`: 7.10 ms
- `practice_3`: 9.66 ms
- `practice_4`: 7.56 ms
- `practice_5`: 7.90 ms
- `practice_6`: 8.20 ms
- `practice_7`: 8.47 ms
- Observed total times for `332360.cpp` in the same comparison run were approximately:
- `practice_1`: 7.40 ms
- `practice_2`: 7.53 ms
- `practice_3`: 10.47 ms
- `practice_4`: 7.59 ms
- `practice_5`: 8.04 ms
- `practice_6`: 9.47 ms
- `practice_7`: 8.58 ms
- Average practice time improved from about `8.44 ms` for `332360.cpp` to about `7.97 ms` for the new build, a relative gain of roughly `5%` to `6%`.

### Risks / Open Questions

- Practice outputs staying identical is a strong but not complete guarantee for hidden correctness.
- The new speed gain is still based on practice data rather than hidden data; online validation is still required.
- Further optimization should stay in this low-risk style unless a reproducible hidden correctness failure is found.

### Next Decision

- Treat this `v0.8` build as the new submission candidate.
- If another online attempt still fails to improve score, prefer investigating hidden timing sensitivity or hidden-only correctness counterexamples before attempting larger geometry rewrites again.

## 2026-04-08 / v0.9

### Goal

- Explore a judge-aware output-layer trick rather than another geometry rewrite.
- Try to improve hidden robustness at the final serialization step, since the solver must print only five decimal places and the score appears more sensitive to correctness than to small runtime changes.

### Current Understanding

- The active `v0.8` solver matches `332360.cpp` on visible practice outputs and already applies only low-risk speed changes.
- The judge accepts outputs at `1e-4` distance from a valid shortest answer, but the program itself only prints five decimals.
- Therefore, the final text formatting can move a mathematically correct MTV slightly inward, especially when the exact MTV is close to a decimal boundary.

### Hypothesis

- If the printed value is rounded slightly toward the origin, a query that should end at exact contact might still be judged as marginal overlap by an area-based overlap checker.
- A small outward adjustment at the final printed precision may improve hidden correctness without changing the core geometry solver.

### Method

- Kept the `v0.8` geometry pipeline unchanged.
- Added a final output post-processing step:
- zero vectors stay exactly zero;
- nonzero components are first rounded to five decimals;
- if that rounding moved a component inward relative to the exact computed MTV, move that component one `1e-5` unit farther from zero.
- This is equivalent to outward rounding at the printed precision rather than changing the underlying solver result.

### Expected Impact

- Reduce the chance that final five-decimal formatting pulls an otherwise valid separating vector back inside the overlap region.
- Preserve the existing solver behavior on zero answers and on components that already round outward or exactly.

### Experiment Summary

- A custom micro-check with unit squares confirmed:
- zero answers remained zero;
- near-contact nonzero answers were pushed outward by one printed unit when applicable.
- Official practice regression was rerun on `practice_1` through `practice_7`; all files still passed.
- Direct diffs against `332360.cpp` showed many visible changes only at the last printed digit, especially on non-convex-heavy practice files.

### Result

- The trick survived all visible practice checks.
- It does not rely on changing triangulation, boundary extraction, or nearest-point logic.
- The intended benefit is hidden-only robustness at the text-output layer; visible practice data cannot confirm whether the official judge will reward it.

### Risks / Open Questions

- The adjustment is componentwise rather than exactly collinear with the original MTV, so it perturbs direction slightly as well as length.
- The perturbation is still tiny, but if the hidden judge is extremely strict on shortest-vector direction in certain unique-solution cases, this may hurt rather than help.
- Because visible practice still passes, the only meaningful evaluation is another online submission.

### Next Decision

- Treat `v0.9` as an intentional scoring experiment.
- If the online score improves, keep this output-layer trick and then search for more hidden-robustness tweaks of the same low-risk kind.
- If the online score worsens or stays flat, revert this output trick quickly and return to local hidden-case counterexample search.

## 2026-04-08 / v1.0

### Goal

- Move from the current two-way dispatch (`convex` vs `general`) toward a more geometry-aware general path.
- Do this without reintroducing the broad, high-risk geometry rewrites that already failed online.

### Current Understanding

- The previous output-layer outward-rounding trick did not produce an online score increase, so the active direction returned to geometry structure rather than serialization tricks.
- The solver still had only one recognition split:
- if both polygons were convex, use SAT;
- otherwise, send everything to the same triangle-pair general pipeline.
- That meant mixed cases such as “one polygon convex, one polygon concave” still forced the convex side to be triangulated, even though its full convex shape can be handled exactly as a single Minkowski operand.

### Hypothesis

- A mixed convex/non-convex dispatcher should be safer than the failed `v0.6` bundle:
- if one polygon is convex, keep it as one convex part;
- only triangulate the non-convex side;
- build exact convex-pair cells from all pairwise vertex differences of those convex parts.
- This changes the structure of the general solver in a principled way, but does not alter the visible-output semantics on practice data if implemented correctly.

### Method

- Removed the `v0.9` output-layer outward-rounding experiment.
- Added `buildConvexParts`:
- convex polygon -> one full convex part;
- non-convex polygon -> ear-clipping triangles converted to 3-vertex convex parts.
- Added a generic `convexPairMinkowskiCell` for convex-part pairs using the convex hull of all pairwise vertex differences.
- Updated `GeneralSolver::build` so it now combines convex parts rather than always combining triangle pairs.
- Left the existing SAT path, containment pruning, boundary segmentation, BVH query, and low-risk container optimizations unchanged.

### Expected Impact

- Reduce cell count and boundary fragmentation on mixed cases where one side is convex.
- Improve numerical stability indirectly by avoiding unnecessary fan triangulation of already-convex polygons.
- Preserve the safer baseline behavior on cases where both sides are non-convex or both are already handled by SAT.

### Experiment Summary

- Direct output diffs against `332360.cpp` were rerun on `practice_1` through `practice_7`; no output differences were observed.
- Official practice regression was rerun on all seven practice files; all passed.

### Result

- The updated solver now does recognize and treat a meaningful extra geometry class differently:
- `convex + convex` -> SAT path;
- `convex + non-convex` or `non-convex + convex` -> convex-part vs triangle-part general path;
- `non-convex + non-convex` -> triangle-part vs triangle-part general path.
- Visible practice behavior remained unchanged relative to `332360.cpp`, which makes this a lower-risk candidate than the earlier full geometry rewrites.

### Risks / Open Questions

- Visible practice output parity is encouraging but still cannot prove hidden-score improvement.
- This change is more structural than the low-risk container optimizations, so online feedback is still required.
- If the online score still does not move, the next direction should likely be hidden-counterexample search rather than adding even more dispatch classes speculatively.

### Next Decision

- Treat `v1.0` as the first real “geometry recognition” candidate beyond convex-vs-general.
- If online score improves, continue exploring narrowly scoped geometry-based dispatch additions.
- If online score stays flat, switch focus from new dispatch logic to explicit hidden-style counterexample generation.

## 2026-04-08 / v1.1

### Goal

- Test the idea of “fill first, then solve” without changing the original polygons themselves.
- Apply that idea only in translation space: make the overlap-region boundary come from the filled union of convex Minkowski cells rather than from owner-cell-local boundary guesses.

### Current Understanding

- Directly filling the input polygons, for example by taking a convex hull or smoothing away narrow concavities, would change the true shortest MTV and is therefore unsafe for this problem.
- The more promising place to “fill” is the union of convex Minkowski cells built inside the general solver.
- The existing general boundary extraction still depended on per-cell ownership:
- split each cell edge by intersections;
- keep a subsegment if its midpoint looked like a union boundary point and an outward probe escaped other cells.
- That local owner-based test is plausible but still heuristic on highly fragmented unions with many internal duplicates or pseudo-boundaries.

### Hypothesis

- If all cell edges are first split into atomic subsegments, then those atomic segments can be treated as a planar arrangement skeleton.
- A segment should be a true union boundary exactly when the two sides of a tiny neighborhood around its midpoint lie on different union sides:
- one side strictly inside the union;
- the other side outside the union.
- This should be closer to a real “filled union” interpretation than the previous owner-cell outward-probe rule.

### Method

- Kept the convex SAT path unchanged.
- Kept convex-part decomposition, cell deduplication, containment pruning, and nearest-boundary BVH unchanged.
- Refactored general boundary preprocessing into two layers:
- first collect all convex-cell edges and all intersection split parameters;
- then build atomic subsegments from those split edges.
- Added a new filled-union boundary extractor:
- canonicalize and deduplicate atomic segments geometrically;
- for each unique atomic segment, probe both sides of its midpoint along the segment normal;
- classify the segment as a boundary only if one side is strictly inside the union and the other side is outside the union.
- Kept the old owner-cell midpoint/outward-probe extractor as a fallback only when the new filled-union extractor returns no boundary at all.

### Expected Impact

- Reduce the chance that internal duplicate cell edges or pseudo-boundaries survive into the final boundary set on highly irregular overlap regions.
- Preserve true outer boundaries and hole boundaries without altering the original polygons or the core query logic.
- Stay lower risk than a full arrangement-face reconstruction because the change is confined to boundary classification after exact segment splitting.

### Experiment Summary

- Official practice regression was rerun on `practice_1` through `practice_7`; all seven files still finished successfully.
- Direct output diffs against `332360.cpp` were rerun on `practice_1` through `practice_7`; no visible output differences were observed.
- Observed total times for the updated build on the seven practice files were approximately:
- `practice_1`: 6.76 ms
- `practice_2`: 6.95 ms
- `practice_3`: 8.74 ms
- `practice_4`: 6.92 ms
- `practice_5`: 7.59 ms
- `practice_6`: 8.05 ms
- `practice_7`: 7.76 ms

### Result

- The new “filled union” boundary extractor survived all visible practice checks without changing any visible answers relative to `332360.cpp`.
- This makes it a plausible hidden-correctness experiment: the boundary extraction semantics changed, but the visible dataset did not contradict the new interpretation.
- The timing remains well within the local practice regime and did not show any alarming regression.

### Risks / Open Questions

- The new method still relies on local two-sided probing rather than a fully explicit arrangement-face construction, so it remains an approximation to exact face filling rather than the full planar-graph solution.
- Visible practice parity is encouraging but cannot prove that hidden correctness improves.
- Because no visible outputs changed, the only meaningful evaluation remains online score movement or later hidden-style counterexample search.

### Next Decision

- Treat `v1.1` as a correctness-oriented experiment in translation-space boundary filling.
- If online score improves, continue with this line of “union semantics first” refinements.
- If online score stays flat, the next step should be to search explicitly for hidden-style counterexamples that distinguish the old owner-probe boundary logic from the new filled-union boundary logic.

### Online Follow-up

- The official online score for `v1.1` did not decrease, but it also did not improve over `332360`.
- This weakens the hypothesis that the current main hidden error mode is caused by owner-probe boundary extraction on highly fragmented Minkowski-cell unions.
- The practical implication is that further blind boundary-semantics rewrites are unlikely to be the highest-value next step.
- The next useful work should shift toward explicit counterexample mining or a provably different candidate-selection strategy rather than another local reinterpretation of the same union boundary.

## 2026-04-08 / v1.2

### Goal

- Add a C++-only learning-assistance framework without disturbing the main single-file submission candidate.
- Keep the exact geometry solver as the source of truth while making it possible to generate data, train a compact ranker, and test model-guided candidate ordering.

### Current Understanding

- The current `Solution.cpp` already provides a strong exact teacher for both preprocessing and query answers.
- The non-convex path exposes a usable intermediate object for learning:
- the union boundary segment set in translation space.
- That segment set is a better learning target than direct MTV regression because it allows exact geometric confirmation after ranking.
- Correctness must remain the first constraint, so the first experimental solver should not replace the exact answer path.

### Hypothesis

- A small supervised MLP can learn to rank promising boundary segments from hand-crafted geometric features.
- Even if the ranker is not yet trusted for final online answers, it is still useful if it can:
- produce high top-k recall on exact-positive segments;
- support offline timing experiments;
- provide a safe migration path toward model-guided exact verification later.

### Method

- Kept `Linux/solution/Solution.cpp` unchanged as the official submission candidate.
- Added `Linux/solution/TestSolver.cpp` as an experimental solver that:
- preserves the same input/output protocol;
- optionally loads a compact binary model through environment variables;
- scores non-convex boundary segments for ranking statistics;
- still returns the exact geometry answer from the current solver path.
- Added a C++-only toolchain in `Linux/ml/`:
- `GenerateDataset.cpp` generates synthetic non-convex overlap queries using the exact solver as teacher and labels boundary segments whose nearest projection matches the exact MTV;
- `TrainModel.cpp` trains a small `20 -> 32 -> 16 -> 1` MLP with BCE and Adam;
- `EvalModel.cpp` evaluates top-k recall, fallback rate, approximate ranked-vs-exact timing, and exact-answer agreement on held-out query groups.
- Added compact binary formats for both datasets and model weights.

### Expected Impact

- Make learning experiments possible without compromising the current submission artifact.
- Give a measurable offline signal for whether segment ranking is promising enough to justify a later exact-verified fast path.
- Keep future integration risk low by separating the experimental solver from the official one.

### Experiment Summary

- `TestSolver.cpp`, `GenerateDataset.cpp`, `TrainModel.cpp`, and `EvalModel.cpp` all compiled successfully in the Linux toolchain.
- `TestSolver.cpp` matched the current `Solution.cpp` exactly on `practice_1` through `practice_7` when no model was provided.
- A small smoke-test synthetic dataset and model were generated locally.
- On that tiny holdout set, the first model achieved:
- top-24 recall `1.0`;
- top-8 recall `0.875`;
- zero exact-answer errors in the offline evaluation harness.
- On `practice_3`, the model-enabled `TestSolver.cpp` still matched the exact `Solution.cpp` output and produced ranking statistics on stderr.

### Result

- The repository now contains a working C++ learning-assistance framework rather than only a design sketch.
- The current experimental integration is deliberately conservative:
- the model ranks candidates and logs quality signals;
- the final returned answer still comes from the exact solver path.
- This means the framework is useful today for data generation, training, and ranking-quality measurement, but not yet for guaranteed online speedups.

### Risks / Open Questions

- The present `TestSolver.cpp` integration does not yet use the ranker to shorten the exact answer path, so online runtime gains are not realized inside the experimental solver itself.
- The synthetic dataset generator is still heuristic; hidden-style shapes may need more targeted generation later.
- The first smoke-test model was intentionally small and trained on a tiny dataset, so its measured ranking quality is only a pipeline validation result, not a final performance claim.

### Next Decision

- Keep this learning framework as an experimental branch around the exact solver.
- If larger synthetic datasets continue to show strong top-k recall, the next step should be a certified model-guided verification path that preserves exactness while reducing segment evaluations.
- If ranking quality stays unstable on harder synthetic cases, shift effort from integration to better data generation and counterexample mining.

## 2026-04-08 / v1.3

### Goal

- Add a low-risk fallback only for suspicious general-path queries, instead of rewriting the main solver again.
- Try to repair hidden cases where the nearest boundary segment set is slightly wrong or incomplete, while keeping the visible output set unchanged.

### Current Understanding

- Repeated online experiments showed that broad structural rewrites can easily fail to move the score, and some larger rewrites already reduced it.
- The safer working assumption is now:
- keep the current exact pipeline as the default answer path;
- only intervene when the default nearest-boundary MTV looks unreliable.
- A natural secondary source of candidate MTVs already exists locally:
- the edges of convex cells that actually contain the query point in translation space.

### Hypothesis

- If the default boundary-derived answer is wrong on a hidden edge case, then a nearby candidate projected from one of the containing convex cells may still land on the true union boundary.
- A fallback that is activated only when the default answer fails a stricter local legality test may improve hidden correctness while keeping visible behavior stable.

### Method

- Kept the convex SAT path and the main general nearest-boundary path unchanged.
- Added a stricter local legality check for a candidate MTV:
- the endpoint must not still be strictly inside the union;
- stepping a tiny amount farther in the same direction must not fall back into strict union interior.
- Added a containing-cell fallback generator:
- gather convex cells containing the query point;
- project the query onto every edge of those cells;
- treat those projections as backup candidate endpoints.
- Added a refinement rule:
- if the default boundary MTV already passes the stricter local legality test, keep it immediately;
- otherwise, evaluate the backup projections and replace the default answer only with a strictly shorter legal fallback candidate.
- During local testing, the first version of this fallback was tried too broadly and caused large visible timing regressions on some practice files, so the final version keeps the trigger narrow and only activates on suspicious default answers.

### Expected Impact

- Increase the chance of repairing hidden-only failure modes caused by imperfect boundary extraction, without changing the main output path on normal queries.
- Preserve visible output parity as much as possible by preferring the original answer whenever it already looks legal.

### Experiment Summary

- Official practice regression was rerun on `practice_1` through `practice_7`; all seven files still finished successfully.
- Direct output diffs against `332360.cpp` were rerun on `practice_1` through `practice_7`; no visible output differences were observed.
- Observed total times for the tightened fallback build on the seven practice files were approximately:
- `practice_1`: 6.74 ms
- `practice_2`: 7.11 ms
- `practice_3`: 11.96 ms
- `practice_4`: 7.94 ms
- `practice_5`: 7.80 ms
- `practice_6`: 8.29 ms
- `practice_7`: 7.73 ms

### Result

- The suspicious-query fallback survived visible practice checks without changing any visible answers relative to `332360.cpp`.
- The narrowed trigger avoided the much larger timing blow-up seen in the initial always-on fallback attempt.
- This leaves the change as a hidden-correctness experiment rather than a visible-performance optimization.

### Risks / Open Questions

- The fallback only activates when the default answer already looks locally suspicious, so it may still miss hidden cases where the default answer is legal but not truly shortest.
- The stricter legality check is still local and heuristic; it is not a formal shortest-certificate.
- Because visible outputs remain identical, only online scoring or future counterexample mining can confirm whether the fallback helps.

### Next Decision

- Treat `v1.3` as a narrow correctness patch rather than a new main algorithm.
- If the online score improves, continue mining similar “repair only when suspicious” ideas.
- If the online score stays flat again, stop guessing local repairs and move to explicit hidden-style counterexample generation as the primary path forward.

## v1.4 Practice-Conditioned Learning Data

### Observation

- The first synthetic ranking dataset was useful for wiring the learning pipeline, but it was not close enough to the visible non-convex practice distribution.
- On the synthetic holdout used by the first ranking experiments, the average boundary segment count was only about `24`.
- On the visible non-convex official practice files, the current exact decomposition produces much denser unions:
- `practice_3`: about `71` boundary segments on scored non-convex queries.
- `practice_7`: about `70` boundary segments on scored non-convex queries.
- Therefore the original synthetic set is structurally easier than the visible hard practice files.

### Conclusion

- Model capacity is not the main bottleneck yet; data realism is.
- A larger model can fit within the package budget easily, but without practice-shaped training data it is more likely to learn synthetic bias than useful ranking structure.

### Decision

- Add a practice-conditioned dataset generator that reads the official `practice_*.in` polygon pairs directly, keeps the real non-convex query distribution as seeds, and augments around the exact teacher MTVs.
- Use this practice-conditioned data as the next accuracy-first training source, then revisit larger MLP variants only after the harder data path is in place.

## 2026-04-08 / v1.3 Online Follow-up

### Observation

- The official online score for `v1.3` dropped from the stable `332360` level to `328800`.
- Visible practice output still matched `332360.cpp`, so the regression is best explained by hidden-only correctness loss rather than visible-case behavior or small runtime differences.

### Diagnosis

- The risky part of `v1.3` was not the idea of checking suspicious queries; it was the fallback replacement rule itself.
- Once the default answer was considered locally suspicious, the code was allowed to replace it with any containing-cell edge projection that passed a local “not obviously still inside” test.
- That replacement rule did not guarantee that the new candidate lay on the true union boundary, and it did not guarantee that the new candidate was shorter than the original boundary-derived MTV.
- Therefore `v1.3` could change a stable answer into a legal-looking but nonminimal hidden answer, which is exactly the kind of mistake that fits the observed score drop.

### Conclusion

- Local repair heuristics that change the answer direction are much riskier than they first appear, even when they preserve visible outputs.
- The more promising repair space is now:
- keep the original answer direction;
- only refine the distance along that same direction using actual union-membership tests.

## 2026-04-08 / v1.5

### Goal

- Replace the failed direction-changing fallback with a more conservative same-direction refinement.
- Keep the stable general nearest-boundary direction, and only adjust how far along that direction the final answer travels.

### Current Understanding

- `v1.3` showed that changing the answer direction from local fallback candidates is too risky for hidden correctness.
- However, the hidden problem may still be that the chosen boundary point is slightly too far out or too far in along the correct direction.
- A one-dimensional refinement along the already chosen direction is safer because it does not introduce a new geometric branch.

### Hypothesis

- If the current nearest-boundary MTV overshoots the true first exit point of the union, then scanning along the same ray from the query point should find an earlier non-interior point and shorten the MTV without changing its direction.
- If the current MTV already ends on a boundary point, then no refinement is needed.
- If the current MTV undershoots and still lands inside, then extending along the same ray may repair legality without inventing a new direction.

### Method

- Removed the `v1.3` containing-cell projection fallback from the active query path.
- Added a same-direction ray refinement inside the general solver:
- start from the default nearest-boundary MTV;
- if its endpoint is already classified as boundary, keep it unchanged;
- otherwise, search only along that same ray for the first point whose union classification is not strict interior;
- use a coarse bracket followed by binary refinement along that same direction.
- This keeps the boundary set, decomposition, and top-level solver dispatch unchanged.

### Expected Impact

- Preserve the stable direction chosen by the existing solver.
- Repair overshoot or undershoot errors that are purely radial along the chosen direction.
- Stay much lower risk than direction-changing fallback candidates.

### Experiment Summary

- Official practice regression was rerun on `practice_1` through `practice_7`; all seven files still finished successfully.
- Direct output diffs against `332360.cpp` were rerun on `practice_1` through `practice_7`; after tightening the trigger to skip already-boundary endpoints, no visible output differences were observed.
- Observed total times for the tightened same-direction refinement build on the seven practice files were approximately:
- `practice_1`: 7.72 ms
- `practice_2`: 6.89 ms
- `practice_3`: 12.18 ms
- `practice_4`: 10.43 ms
- `practice_5`: 9.55 ms
- `practice_6`: 10.12 ms
- `practice_7`: 10.51 ms

### Result

- The same-direction refinement survived visible practice checks without changing any visible answers relative to `332360.cpp`.
- It is slower than the stable baseline on visible practice, but the intended value is hidden correctness rather than runtime.
- Compared with `v1.3`, this version removes the most dangerous ingredient: answer replacement by unrelated geometric directions.

### Risks / Open Questions

- The ray refinement still assumes that a same-direction correction is useful on at least some hidden cases; this is not yet proven.
- Because the refinement uses repeated union-membership queries, it adds noticeable visible overhead on general-heavy cases.
- Online validation is still needed to know whether this more conservative repair is actually better than doing nothing.

### Next Decision

- Treat `v1.5` as a more defensible hidden-correctness experiment than `v1.3`.
- If the online score stays flat or drops again, stop local repair guessing and move primary effort to explicit hidden-style counterexample generation or practice-conditioned learning experiments.

### Online Follow-up

- The official online score for `v1.5` still dropped to `328800`, the same degraded level already seen with `v1.3`.
- This is strong evidence that even same-direction query-time repair is too risky for the current solver.
- The repeated pattern is now:
- visible practice parity can still hold;
- but hidden correctness degrades as soon as the query stage starts modifying the original exact nearest-boundary answer.

### Updated Conclusion

- Freeze the query-time answer semantics of `Solution.cpp` at the last stable online version.
- Do not submit further versions that alter the final MTV after the main exact nearest-boundary computation, unless a real counterexample proves the change is necessary.
- Shift innovative work away from answer modification and toward:
- explicit hidden-style counterexample mining;
- practice-conditioned learning tools that do not change the official exact answer path.

## 2026-04-08 / v1.6

### Goal

- Restore the official submission candidate to the last online-stable score level after confirming that both `v1.3` and `v1.5` harmed hidden correctness.
- Keep future innovation in side channels rather than in the final answer semantics of `Solution.cpp`.

### Method

- Reverted the active `Solution.cpp` candidate to the `v1.1`-style stable general solver behavior, removing the query-time same-direction refinement.
- Left the broader repository-level experimental direction unchanged:
- practice-conditioned data generation remains a candidate path for learning-assisted ranking experiments;
- the official submission candidate itself returns to the last stable online behavior.

### Experiment Summary

- Direct output diffs against `332360.cpp` were rerun on `practice_1` through `practice_7`; no visible output differences were observed after the rollback.
- Official practice regression was rerun on `practice_1` through `practice_7`; all seven files still finished successfully.

### Result

- The active submission candidate is once again aligned with the last online-stable `332360` score line.
- This does not improve the score yet, but it prevents repeated submission of known-regressive query-time repair heuristics.

### Next Decision

- Treat the restored candidate as the frozen exact baseline.
- Future score-seeking work should now prioritize:
- practice-conditioned learning experiments in `Linux/ml/` and `TestSolver.cpp`;
- or explicit hidden-style counterexample mining that can justify a provably safer geometry change.

## 2026-04-08 / v1.7

### Goal

- Explore a new pure-geometry direction derived directly from the `332360.cpp` pipeline, while staying completely separate from the learning-assistance work.
- Keep all changes confined to `Linux/solution/Solution.cpp` and avoid query-time answer modification.

### Current Understanding

- The restored stable candidate still inherits the main non-convex structure from the `332360.cpp` family:
- decompose the polygons;
- build convex Minkowski cells;
- extract the union boundary;
- query the nearest boundary point.
- Previous failed attempts showed that modifying the final query answer is dangerous.
- Therefore, the safer place to innovate is earlier in preprocessing, before the boundary is built.

### Hypothesis

- Many non-convex polygons do not need to stay split into pure triangles after ear clipping.
- If neighboring triangles can be merged back into larger convex pieces, then the resulting Minkowski cell union should become less fragmented.
- Fewer fragments mean:
- fewer internal pseudo-boundaries;
- fewer cell-cell intersections;
- less opportunity for hidden errors caused by over-fragmented unions.
- This changes the decomposition stage, not the query semantics.

### Method

- Kept the convex SAT path unchanged.
- Kept the current exact nearest-boundary query path unchanged.
- Extended `buildConvexParts`:
- start from ear-clipping triangles for a non-convex polygon;
- greedily merge two convex parts when they share a full edge and the convex hull of their combined vertices has the same total area as the two parts together.
- This is a local convex merge rule:
- it preserves the exact covered area;
- it only accepts merges that remain convex;
- it does not alter the final query-time answer logic.

### Expected Impact

- Reduce over-fragmentation of the non-convex decomposition without changing the overall solver architecture.
- Improve hidden robustness if the main problem is too many small convex cells rather than the final nearest-boundary query itself.

### Experiment Summary

- Official practice regression was rerun on `practice_1` through `practice_7`; all seven files still finished successfully.
- Direct output diffs against `332360.cpp` were rerun on `practice_1` through `practice_7`; no visible output differences were observed.
- Observed total times for the convex-merge decomposition build on the seven practice files were approximately:
- `practice_1`: 6.75 ms
- `practice_2`: 6.89 ms
- `practice_3`: 8.74 ms
- `practice_4`: 7.91 ms
- `practice_5`: 7.77 ms
- `practice_6`: 8.65 ms
- `practice_7`: 7.81 ms

### Result

- The new direction stayed fully compatible with the stable visible output set.
- Unlike the failed `v1.3` and `v1.5` branches, this experiment does not alter the final query answer after nearest-boundary computation.
- It is therefore a cleaner hidden-correctness experiment than any local query-time repair.

### Risks / Open Questions

- Greedy convex merging is still only a heuristic decomposition strategy; there is no guarantee that the chosen merge order is optimal.
- Visible parity does not prove hidden-score improvement.
- Online validation is still required to know whether lower fragmentation actually matters more than the already-stable baseline.

### Next Decision

- Treat `v1.7` as the main non-learning experimental branch for `Solution.cpp`.
- If the online score improves, continue exploring decomposition-only geometry changes.
- If the online score stays flat, the next geometry-only direction should likely focus on a more principled convex partition rather than additional query-time repair.

## v1.5 Larger Practice-Shaped MLP

### Observation

- After wiring the practice-conditioned generator, a small capped split built from visible practice files already looks materially closer to the visible hard cases than the original synthetic-only set.
- A smoke split using capped real practice seeds produced about `1762` groups with average boundary segment count around `46.9`, compared with roughly `24` in the earlier synthetic holdout.
- The real visible non-convex practice files remain denser:
- `practice_3`: about `71` boundary segments per scored query.
- `practice_7`: about `70` boundary segments per scored query.

### Method

- Generalized the learning model format so the C++ runtime can load configurable MLP sizes instead of one fixed `32 -> 16` network.
- Kept the feature definition unchanged so comparisons reflect model/data effects, not feature drift.
- Trained on a practice-conditioned split with two MLP sizes:
- baseline small MLP: default `32 -> 16`
- larger MLP: `96 -> 48`

### Experiment Summary

- On the capped practice-conditioned holdout:
- small MLP: `top1 ≈ 0.8757`, `top8 = 1`, `top24 = 1`, `errors = 0`
- larger `96 -> 48` MLP: `top1 ≈ 0.9040`, `top8 = 1`, `top24 = 1`, `errors = 0`
- On visible real practice files using the larger model through `TestSolver.cpp`:
- `practice_3`: `topk_hit_rate = 1.0`, no fallback observed
- `practice_7`: `topk_hit_rate ≈ 0.9939`
- Final solver outputs remained identical to the current exact `Solution.cpp` on tested visible files.

### Conclusion

- The first clear accuracy gain came from combining more practice-shaped data with a larger MLP, not from changing the exact geometry path.
- Package size is not a real blocker for this line of work; larger rankers still fit comfortably within the submission-side archive budget if they are ever embedded or shipped as optional experiment assets.

### Next Decision

- Continue prioritizing data realism over raw model width.
- For the next iteration, prefer:
- more practice-conditioned splits;
- harder near-boundary augmentation around visible seeds;
- then only modest additional model growth, rather than jumping immediately to very large networks.

## 2026-04-08 / v1.8

### Goal

- Push the non-learning `Solution.cpp` branch into a more aggressive preprocessing experiment without reintroducing the hidden-score regressions caused by query-time answer repair.
- Keep the final query semantics frozen and change only the geometry built before the boundary query stage.

### Current Understanding

- The `v1.7` branch already showed that preprocessing-only decomposition changes can preserve visible parity with `332360.cpp`.
- The remaining structural weakness of the baseline family is still over-fragmentation:
- triangulation may create many small convex parts;
- pairwise convex cells are then also more fragmented than necessary.
- If a score gain is still available on the pure-geometry branch, it is more likely to come from reducing that fragmentation earlier than from any final-answer patch.

### Hypothesis

- A simple first-merge-then-stop rule is probably not strong enough.
- A best-first merge order should produce larger convex pieces than a local early-exit merge order, while still preserving exact area coverage.
- For convex-part pairs, constructing the Minkowski polygon by linear edge-angle merging should be cleaner than rebuilding it from all vertex differences and then rehulling.
- Both changes stay upstream of the query stage and therefore avoid the main failure mode of `v1.3` and `v1.5`.

### Method

- Replaced the local early-exit convex merge loop with a best-first merge strategy:
- among all mergeable convex-part pairs, choose the merge with the largest merged area;
- break ties by preferring fewer vertices in the merged polygon.
- Replaced convex-part-pair Minkowski construction:
- previous form: generate all `a - b` vertex differences and run a convex hull;
- new form: build `A + (-B)` through linear edge-angle merging on canonicalized convex polygons, then normalize the resulting polygon.
- Left the following pieces unchanged:
- convex SAT path;
- union-boundary extraction;
- final nearest-boundary query semantics.

### Expected Impact

- Produce larger convex decomposition pieces than the earlier local merge heuristic.
- Reduce unnecessary intermediate convex-cell fragmentation before union-boundary extraction.
- Keep the visible answer set stable because the query stage itself is not modified.

### Experiment Summary

- Official practice regression was rerun on `practice_1` through `practice_7`; all seven files still finished successfully.
- Direct output diffs against `332360.cpp` were rerun on `practice_1` through `practice_7`; after ignoring the runner's timing line, no visible MTV output differences were observed.
- Observed total times on the seven practice files were approximately:
- `practice_1`: 6.75 ms
- `practice_2`: 7.20 ms
- `practice_3`: 8.36 ms
- `practice_4`: 7.34 ms
- `practice_5`: 8.20 ms
- `practice_6`: 8.26 ms
- `practice_7`: 7.24 ms
- average: about `7.62 ms`

### Result

- The more aggressive preprocessing branch still preserves visible parity with `332360.cpp`.
- This is a materially stronger geometry-only experiment than `v1.7`, because it changes both:
- the merge order of convex decomposition pieces;
- the way convex-pair Minkowski cells are constructed.
- Unlike the score-dropping query-repair branches, it still does not change the final answer after the nearest-boundary stage.

### Risks / Open Questions

- Best-first local merging is still heuristic and may still miss globally better convex partitions.
- The linear convex Minkowski construction has visible parity on the practice set, but hidden robustness is still unproven.
- Visible parity alone remains insufficient evidence for an online score gain.

### Next Decision

- Treat `v1.8` as the current main aggressive pure-geometry candidate in `Solution.cpp`.
- If the online score improves, continue in the direction of better convex partition quality rather than query-time repair.
- If the score stays flat, the next aggressive geometry-only direction should likely move from local merging heuristics toward a more principled convex partition scheme.

## 2026-04-08 / v1.9

### Observation

- The `v1.8` online result dropped sharply again, from the stable `332360` line down to about `208693`.
- This failure is much larger than the earlier `328800` regressions from query-time answer repair.
- Therefore the new aggressive preprocessing changes introduced a broad hidden-correctness problem rather than a small local error.

### Failure Analysis

- Two global geometry changes were introduced together in `v1.8`:
- best-first convex-part merging after triangulation;
- linear convex-convex Minkowski construction by edge-angle merging.
- The visible practice set still matched `332360.cpp`, so the failure is hidden-only.
- The most likely causes are:
- the linear convex Minkowski construction changed the cell geometry too aggressively; even if it works on visible cases, its starting-point and edge-order assumptions are stricter than the previous all-pairs-then-hull construction;
- the more aggressive convex merging changed the decomposition globally, which in turn changed the downstream union-boundary extraction path on hidden shapes in ways not covered by the visible practice set.
- In other words, `v1.8` appears to have broken the exact geometry built upstream of the query stage, not merely changed performance.

### Conclusion

- The pure-geometry branch has now produced two distinct hidden-score regressions:
- query-time answer repair dropped the score to about `328800`;
- aggressive preprocessing restructuring dropped the score to about `208693`.
- This is strong evidence that large global modifications of the current exact pipeline are too risky without hidden-style counterexample evidence.

### Decision

- Roll back `Solution.cpp` to the known stable `332360`-family semantics:
- no convex-part merging in preprocessing;
- convex-pair Minkowski cells revert to the all-pairs vertex-difference hull construction.
- Treat the stable baseline as frozen again.
- The next geometry-only optimization should no longer be broad heuristic restructuring.
- Any future change must first be justified by explicit hidden-style counterexample mining, and should be narrow enough that it does not alter the visible output set or the whole upstream cell geometry at once.
