#!/bin/bash
# Game tests: the game played as a player would (input, a whole game: right click an npc, talk it through), slow and
#   broad, kept out of the regular tests (bsh/tst.sh all) and pre release runs. The logic under each has its own tests.
#   A test is made one with zox_tst_set_game(name) (src/_/tst/_.c), listed as "[tst] game: <name>".
#   bash bsh/game_tests/run.sh             every game test
#   bash bsh/game_tests/run.sh list        list them
#   bash bsh/game_tests/run.sh npc_talk    one; other arguments go to bsh/tst.sh (--gpu, --vulkan, --nobuild..)
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
tst="${root}/bsh/tst.sh"
log_dir="${zox_tst_dir:-${root}/tst}"
name="${1:-all}"
[[ $# -gt 0 ]] && shift

list_games() {
    bash "${tst}" list "$@" > /dev/null
    grep -aoP "\[tst\] game: \K\S+" "${log_dir}/list.log"
}

if [[ "${name}" == "list" ]]; then
    list_games "$@"
    exit 0
fi
if [[ "${name}" != "all" ]]; then
    bash "${tst}" "${name}" "$@"
    exit $?
fi
games=($(list_games "$@"))
if [[ ${#games[@]} == 0 ]]; then
    echo "!! no game tests found, see [${log_dir}/list.log]"
    exit 2
fi
failed=()
for game in "${games[@]}"; do
    bash "${tst}" "${game}" "$@" || failed+=("${game}")
done
echo "> game tests: [$((${#games[@]} - ${#failed[@]}))/${#games[@]}] passed${failed:+, failed: ${failed[*]}}"
[[ ${#failed[@]} == 0 ]]
