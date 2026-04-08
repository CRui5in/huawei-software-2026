# AGENTS.md

## 1. Competition Context

- Competition: 2026 Huawei Software Elite Challenge Preliminary.
- Core task: given polygon `A`, polygon `B`, and many translation vectors applied to `B`, output a minimum translation vector (MTV) that makes `A` and the translated `B` just stop overlapping.
- Polygon assumptions from the official statement:
  - both polygons are simple polygons;
  - vertices are listed in counterclockwise order;
  - there are no repeated vertices;
  - no three vertices are collinear.
- Query model:
  - initialization provides polygon `A` and polygon `B`;
  - preprocessing starts only after the interactor sends `OK`;
  - after preprocessing, the program must reply with `OK`;
  - then `K` test vectors are provided, and the solver must answer one MTV per test vector;
  - after all answers are printed, the solver must output a final `OK`.

## 2. Scoring And Judging

- The official score combines:
  - correctness ratio over all sample points;
  - relative runtime against a standard runtime.
- Accuracy threshold: the Euclidean distance between the submitted vector and a valid standard answer must be `<= 1e-4`.
- Multi-solution samples are allowed: if several shortest valid MTVs exist, any one of them is acceptable.
- The judge verifies two things:
  - the polygons are no longer overlapping after applying the output vector;
  - the output vector length is minimal.
- The statement says overlap detection is judged by an area-based method.
- Hard failure conditions:
  - preprocessing does not finish within `1s`;
  - solving does not finish within `10min`;
  - crash, malformed output, or memory limit violation.
- Note: the statement shows the score formula with coefficients `w`, `alpha`, and `beta`, but the concrete numeric values are not disclosed in the materials in this repo.

## 3. Official Build And Submission Constraints

- Official judge environment:
  - Linux Docker container based on `ubuntu:22.04`;
  - `1` CPU core;
  - `2GB` memory.
- Official C++ environment:
  - compiler: `g++ 11.4.0`;
  - standard: `C++17`;
  - compile command: `g++ -std=c++17 Solution.cpp -o Solution -O2 -lpthread`.
- Submission format:
  - submit a `zip`;
  - the submission file for C++ must be a single file named `Solution.cpp`;
  - the platform uses single-file compilation, so all submission logic must stay in one source file.

## 4. Local Environment Rules For This Repo

- Only use the `Linux/` directory for active work.
- Ignore `Win/` for routine development unless we are only checking official parity or diagnosing platform differences.
- Only use C++.
- Do not create or maintain Python or Java solutions for this repo.
- Prefer running and testing through WSL/Linux, not native Windows.
- Keep the local WSL toolchain aligned with the official judge as closely as practical:
  - target `Ubuntu 22.04` semantics;
  - target `gcc/g++ 11.x`;
  - if local WSL drifts from that target, fix the compiler path or toolchain before benchmarking.
- Current local findings:
  - native Windows in this workspace does not have `g++`, so `Win/run_and_test.bat` cannot compile the C/C++ demo;
  - WSL2 is available and the official Linux C++ demo runs successfully;
  - local WSL still is not fully identical to the judge image unless a dedicated `Ubuntu 22.04` environment is used.

## 5. Directory Conventions

- `docx/`
  - official PDFs only;
  - treat as read-only reference material.
- `Linux/demos/`
  - official reference demos;
  - do not treat as the main working solution.
- `Linux/data/`
  - official practice inputs;
  - read-only test assets.
- `Linux/solution/`
  - main working area for our own solver;
  - keep the actively developed submission candidate as `Linux/solution/Solution.cpp`.
- `SOLUTION.md`
  - mandatory algorithm notebook for ideas, hypotheses, experiments, and conclusions;
  - this file exists at the repo root and must be kept current.

## 6. Coding Principles

- Submission compatibility comes first:
  - keep the final solver compatible with a single-file `Solution.cpp`;
  - do not depend on extra source files, build systems, or unsupported third-party libraries.
- Prioritize correctness before micro-optimization.
- Geometry code must be numerically cautious:
  - centralize epsilon usage;
  - distinguish strict separation from touching;
  - avoid assumptions that break on concave polygons or multiple shortest answers.
- Design for `10000` queries per practice file:
  - heavy work belongs in preprocessing;
  - per-query logic should be predictable and efficient.
- Interaction discipline:
  - never print logs to stdout;
  - stdout is only for the protocol output;
  - if local debugging is needed, use stderr only;
  - flush stdout after every required interaction output.
- Output formatting:
  - print at least five decimal places;
  - keep behavior deterministic when several equivalent internal branches are possible.

## 7. Workflow Rules

- Default workflow:
  - read official docs first;
  - implement in `Linux/solution/Solution.cpp`;
  - validate under WSL with the Linux runner;
  - only after validation, prepare the final single-file submission artifact.
- Recommended local validation command:
  - from `Linux/`, run `bash run_and_test.sh ./solution/Solution.cpp ./data/practice_1.in ./data/practice_1.out`
- When a major code version update is completed:
  - commit immediately;
  - push immediately;
  - use a detailed commit message.
- Detailed commit messages must include:
  - what algorithmic change was made;
  - why the change was made;
  - what datasets or scenarios were checked;
  - what result changed;
  - remaining risks or open questions.

## 8. SOLUTION.md Usage Contract

- `SOLUTION.md` is for algorithm work only.
- `SOLUTION.md` must not contain:
  - source code;
  - shell commands;
  - compiler flags;
  - environment setup notes;
  - dependency installation notes.
- `SOLUTION.md` should contain:
  - problem understanding;
  - geometric observations;
  - candidate algorithms;
  - rejected ideas and why they were rejected;
  - experiment summaries;
  - test results;
  - next decisions.
- All entries in `SOLUTION.md` should stay objective, evidence-based, and explicit about uncertainty.
