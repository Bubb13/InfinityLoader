#!/usr/bin/env bash
# Runs tests/run_e2e.py under Wine against the Windows binaries of a CI run: $RUN_ID, or the
# latest successful build.yml run of the current branch (needs `pixi run -e dev gh auth login`), or the already
# downloaded InfinityLoader-windows-x64-test artifact in $IL_WINTEST_DIR (the CI wine job).
set -euo pipefail
cd "$(dirname "$0")/.."

export WINE="${WINE:-$PWD/build/wine/bin/wine}"
export WINEPREFIX="${WINEPREFIX:-$PWD/build/wineprefix}"
export WINEDEBUG="${WINEDEBUG:--all}"
# App-local MSVC runtime from the artifact; no Mono/Gecko install prompts.
export WINEDLLOVERRIDES="msvcp140,vcruntime140,vcruntime140_1=n,b;mscoree,mshtml=;winemenubuilder.exe=d"

dir="${IL_WINTEST_DIR:-}"
if [ -z "$dir" ]; then
	repo=(-R "$(git remote get-url origin)") # not whatever remote gh would pick or prompt for
	run_id="${RUN_ID:-$(gh run list "${repo[@]}" -w build.yml -b "$(git branch --show-current)" -s success -L 1 --json databaseId -q '.[0].databaseId')}"
	if [ -z "$run_id" ]; then
		echo "No successful build.yml run for this branch: push it, or set RUN_ID" >&2
		exit 1
	fi
	gh run view "${repo[@]}" "$run_id" --json headSha,displayTitle -q '"Testing CI run '"$run_id"' at \(.headSha[:8]): \(.displayTitle)"'
	dir=build/wintest
	rm -rf "$dir"
	gh run download "${repo[@]}" "$run_id" -n InfinityLoader-windows-x64-test -D "$dir"
fi

"$WINE" wineboot -i >/dev/null # first prefix init is slow; keep it outside the test's timeout
python tests/run_e2e.py "$dir/stage/EEex/loader" "$dir/test" "$@"
