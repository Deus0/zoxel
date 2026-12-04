#!/usr/bin/env bash
# Regenerates doc/tests.md from a full run's results.tsv: report.sh [results.tsv] [out.md]
set -euo pipefail
cd "$(dirname "$0")/../.."

results="${1:-tst/results.tsv}"
out="${2:-doc/tests.md}"
[[ -s "${results}" ]] || { echo "no results in ${results}"; exit 1; }

total=$(wc -l < "${results}" | tr -d ' ')
failed=$(awk -F'\t' '$3 != "PASSED"' "${results}" | wc -l | tr -d ' ')
passed=$((total - failed))
minutes=$(awk -F'\t' '{ s += $2 } END { printf "%.1f", s / 60 }' "${results}")
sha="${zox_tst_report_sha:-$(git rev-parse --short=10 HEAD)}"
run_url="${zox_tst_report_url:-}"
today=$(date +%F)

{
    echo "# Full test run results"
    echo
    echo "## ${today}"
    echo
    if [[ -n "${run_url}" ]]; then
        echo "Ran \`bash bsh/tst.sh all --times\` on Linux in [GitHub Actions run](${run_url}) at commit \`${sha}\`."
    elif [[ -n "$(git status --porcelain)" ]]; then
        echo "Ran \`bash bsh/tst.sh all --times\` on Linux at commit \`${sha}\`, with the working tree's uncommitted changes."
    else
        echo "Ran \`bash bsh/tst.sh all --times\` on Linux at commit \`${sha}\`."
    fi
    echo "**${passed}/${total} passed and ${failed} failed.**"
    echo "Runner wall time adds up to **${minutes} minutes** over ${total} tests, including process startup and shutdown."
    echo
    echo "| A test takes | Tests | Minutes |"
    echo "|---|---:|---:|"
    awk -F'\t' '
        function band(t) { return t < 1 ? "under 1s" : t < 3 ? "1-3s" : t < 5 ? "3-5s" : t < 10 ? "5-10s" : t < 20 ? "10-20s" : "over 20s" }
        { counts[band($2)]++; seconds[band($2)] += $2 }
        END {
            printf "| under 1s | %d | %.1f |\n", counts["under 1s"], seconds["under 1s"] / 60
            printf "| 1-3s | %d | %.1f |\n", counts["1-3s"], seconds["1-3s"] / 60
            printf "| 3-5s | %d | %.1f |\n", counts["3-5s"], seconds["3-5s"] / 60
            printf "| 5-10s | %d | %.1f |\n", counts["5-10s"], seconds["5-10s"] / 60
            printf "| 10-20s | %d | %.1f |\n", counts["10-20s"], seconds["10-20s"] / 60
            printf "| over 20s | %d | %.1f |\n", counts["over 20s"], seconds["over 20s"] / 60
        }' "${results}"
    echo
    echo "Seconds is the runner's wall time from each test's start to its process exit."
    echo
    if (( failed )); then
        echo "### Failures"
        echo
        echo "| Test | Seconds | Why |"
        echo "|---|---:|---|"
        awk -F'\t' '$3 != "PASSED" { why = $4; gsub(/\|/, "\\|", why); printf "| `%s` | %s | %s |\n", $1, $2, why }' "${results}"
    else
        echo "No failures."
    fi
    echo
    echo "### Per-test timings"
    echo
    echo "Sorted by duration, longest first."
    echo
    echo "| Test | Seconds | Result |"
    echo "| --- | ---: | --- |"
    LC_ALL=C sort -t$'\t' -k2,2rn "${results}" | awk -F'\t' '{ printf "| `%s` | %s | %s |\n", $1, $2, $3 == "PASSED" ? "Pass" : "Fail" }'
} > "${out}"

echo "${out}: ${passed}/${total} passed, ${failed} failed, ${minutes} minutes"
(( failed == 0 ))
