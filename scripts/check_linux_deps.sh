#!/usr/bin/env bash
# Usage: check_linux_deps.sh <stage-dir>
# Fails if any ELF under <stage-dir> NEEDs a library other than glibc, libgcc_s (the game loads both)
# or one shipped in the stage, or has an RPATH/RUNPATH entry not starting with $ORIGIN.
set -euo pipefail
stage=${1:?usage: $0 <stage-dir>}
readelf=${READELF:-readelf}
allow='^(libc\.so\.6|libm\.so\.6|libdl\.so\.2|libpthread\.so\.0|librt\.so\.1|ld-linux-x86-64\.so\.2|libgcc_s\.so\.1)$'
own=$(find "$stage" -name '*.so*' -printf '%f\n')
fail=0
count=0
while IFS= read -r -d '' f; do
	[[ $(head -c4 "$f" | od -An -tx1 | tr -d ' \n') == 7f454c46 ]] || continue
	count=$((count + 1))
	dyn=$("$readelf" -d "$f")
	for n in $(sed -n 's/.*(NEEDED).*\[\(.*\)\]/\1/p' <<<"$dyn"); do
		[[ $n =~ $allow ]] || grep -qxF "$n" <<<"$own" || { echo "$f: NEEDED $n"; fail=1; }
	done
	for r in $(sed -n 's/.*(R\(UN\)\{0,1\}PATH).*\[\(.*\)\]/\2/p' <<<"$dyn" | tr ':' ' '); do
		[[ $r == '$ORIGIN'* ]] || { echo "$f: RPATH $r"; fail=1; }
	done
done < <(find "$stage" -type f -print0)
((count > 0)) || { echo "no ELF files under $stage"; exit 1; }
((fail == 0)) && echo "OK: $count ELF file(s) under $stage"
exit $fail
