#!/usr/bin/env bash
# Generates the Linux (GCC/Itanium) bindings of LuaBindings-v2.7.3.0 and EEex-v2.7.3.0 into their *_generated_linux /
# Generated_linux dirs: the RUN_GENERATE_HEADER.bat passes plus -abi=itanium, fixup_linux.py and manual_types_linux.txt.
# `generate_linux.sh --windows <dir>` instead writes the Windows (.bat) outputs to <dir>, to check generator edits.
set -euo pipefail
root=$(cd "$(dirname "$0")/../.." && pwd)
core=$root/Core-Shared-Files/generate_bindings/in
lua=$root/Core-Shared-Files/generate_bindings/in_lua
# The generator iterates sets: other seeds drop some VariableArray<T> getReference/set bindings (phase-4.md).
export PYTHONHASHSEED=0

windows=${2:-}
[ "${1:-}" = "--windows" ] && [ -n "$windows" ] || windows=

# pixi reruns this for every configure and CI step: skip while the outputs (the first and the last one written) are newer than
# every input. Rewriting the 14 MB EEexLua_generated.cpp would recompile it, and its line order is not always stable.
first=$root/LuaBindings-v2.7.3.0/headers/LuaBindings-v2.7.3.0_generated_linux/Baldur_generated.h
last=$root/EEex-v2.7.3.0/source/EEex-v2.7.3.0/Generated_linux/EEexLua_generated_baseclass_offsets.cpp
if [ -z "$windows" ] && [ -f "$first" ] && [ -f "$last" ] && [ -z "$(find "$core" "$lua" "$root/scripts/generate_bindings" \
	-type f -not -path '*/__pycache__/*' -newer "$first" -print -quit)" ]; then
	echo "bindings are up to date"; exit 0
fi

gen() { python "$root/scripts/generate_bindings/generate_bindings_main.py" -mode=GenerateHeader "$@"; }

for proj in LuaBindings EEex; do
	if [ -n "$windows" ]; then
		hdr=$windows/$proj/headers src=$windows/$proj/source abi=() fixup=$core/fixup.py extra=
	else
		hdr=$root/$proj-v2.7.3.0/headers/$proj-v2.7.3.0_generated_linux src=$root/$proj-v2.7.3.0/source/$proj-v2.7.3.0/Generated_linux
		abi=(-abi=itanium) fixup=$core/fixup_linux.py extra=,$core/manual_types_linux.txt
	fi
	mkdir -p "$hdr" "$src"
	tmp=$(mktemp -d)
	if [ $proj = LuaBindings ]; then
		args=(-dllName=LuaBindings.dll -preludeFile=$core/prelude_luabindings.txt -wantedFiles=$core/wanted_types.txt
			-inFiles=$core/manual_types.txt,$core/manual_reimplementations_export.txt,$core/engine_lua_wrappers.txt$extra,$core/Baldur-v2.7.3.0.h)
	else
		nb="NO_BINDINGS;NO_HARDCODED_BINDINGS:"
		args=(-dllName=EEex.dll -preludeFile=$core/prelude_eeex.txt -suffixFile=$core/suffix_eeex.txt
			-wantedFiles=$core/wanted_types.txt,$core/wanted_types_eeex.txt
			"-inFiles=$nb$core/manual_types.txt,$nb$core/manual_reimplementations_import.txt${extra:+,$nb${extra#,}},$nb$core/Baldur-v2.7.3.0.h,$core/bindings.txt")
	fi
	gen -allowDebug "${abi[@]}" -abstractTypesFile=$core/abstract_types.txt -aliasFiles=$core/alias_v2.7.txt \
		-alreadyDefinedUsertypesFile=$core/already_defined_usertypes.txt -bindingsOutFile=$tmp/EEexLua_generated.cpp \
		-bindingsPreludeFile=$core/bindings_prelude.txt -fixupFile=$fixup -ignoreHeaderFile=$core/ignore_header_types.txt \
		-outFile=$tmp/Baldur_generated.h -packingFile=$core/packing.txt -printFuncWideString=FPrintT "${args[@]}"
	gen "${abi[@]}" -ignoreHeaderFile=$lua/ignore_header_types.txt -inFiles=$lua/manual_types.txt,$core/Baldur-v2.7.3.0.h \
		-noCustomTypes -outFile=$tmp/Baldur_lua_generated.h -packingFile=$core/packing.txt -preludeFile=$lua/prelude.txt \
		-wantedFiles=$lua/wanted_types.txt
	mv "$tmp"/Baldur_generated.h "$tmp"/Baldur_lua_generated.h "$hdr"/
	mv "$tmp"/*.cpp "$src"/
	rm -rf "$tmp"
done
