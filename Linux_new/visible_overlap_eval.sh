#!/usr/bin/env bash
set -euo pipefail

if [[ $# -lt 2 ]]; then
    echo "Usage: $0 <solver_cpp_path_from_linux_new> <exe_name>" >&2
    exit 2
fi

solver_file="$1"
exe_name="$2"

script_dir="$(cd "$(dirname "$0")" && pwd)"
cd "${script_dir}"

chmod +x Runner Interactor Checker
g++ -std=c++17 "${solver_file}" -o "./solution/${exe_name}" -O2

artifacts=("./solution/${exe_name}")
cleanup() {
    if [[ "${KEEP_VISIBLE_EVAL_ARTIFACTS:-0}" == "1" ]]; then
        return
    fi
    for path in "${artifacts[@]}"; do
        if [[ -e "${path}" ]]; then
            rm -f -- "${path}"
        fi
    done
}
trap cleanup EXIT

echo "NOTE|visible_overlap_only|uses_non_official_../Linux/data/practice_*.out_only_to_drive_Checker"
echo "NOTE|score_fields_removed|do_not_treat_this_flow_as_formal_round_score_proxy"

for i in 1 2 3 4 5 6 7; do
    input="../Linux/data/practice_${i}.in"
    ref="../Linux/data/practice_${i}.out"
    output="./solution/${exe_name}_visible_${i}.player.out"
    artifacts+=("${output}")

    runner_log="$(./Runner "${input}" "${output}" CPP ./solution "${exe_name}" 90000 2>&1)"
    runner_status=$?
    checker_log="$(./Checker "${input}" "${output}" "${ref}" 2>&1)"
    checker_status=$?

    pre="$(printf '%s\n' "${runner_log}" | sed -n 's/.*preprocessing time: \([0-9][0-9]*\) ms.*/\1/p' | tail -n 1)"
    solve="$(printf '%s\n' "${runner_log}" | sed -n 's/.*The solving time: \([0-9][0-9]*\) ms.*/\1/p' | tail -n 1)"
    overlap="$(printf '%s\n' "${checker_log}" | sed -n 's/.*#correct: \([0-9][0-9]*\), #total: \([0-9][0-9]*\).*/\1\/\2/p' | tail -n 1)"
    verdict="$(printf '%s\n' "${checker_log}" | tail -n 1)"

    echo "practice_${i}|runner=${runner_status}|checker=${checker_status}|pre_ms=${pre:-NA}|solve_ms=${solve:-NA}|overlap_correct=${overlap:-NA}|verdict=${verdict}|ref_answer=non_official_visible_only"
done
