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
