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
