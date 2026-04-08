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
