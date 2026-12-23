#!/bin/bash
# Build one web module: web/build.sh en enus61 | web/build.sh de "dede61 enus61"
# Needs emcc on PATH. Output: web/dist/reloq-<name>.{mjs,wasm} plus the demo page.
set -euo pipefail
name=$1; languages=$2
cd "$(dirname "$0")/.."
root=$PWD; vendor=$root/vendor/openevv61; out=$root/web/dist; build=$root/web/build
mkdir -p "$out" "$build/host"
flags="-O2 -fsigned-char -sSUPPORT_LONGJMP=wasm -DEVV_NO_THREADS -DARENA_DEFAULT=33554432 -Wno-everything"
make -j"$(nproc)" -C "$vendor" -f Makefile.native BUILD="$build/rules" OPT="$flags" PORT=posix CC=emcc AR=emar

# Same source selection as eci/Makefile.
find src -maxdepth 1 -name '*.c' | grep -vE '/reloq_(host|voice_filter|orthography|german_word_edges|english.*)\.c$' > "$build/sources"
echo src/reloq_english_spr.c >> "$build/sources"
export build
export host="-O2 -std=c11 -fsigned-char -ffp-contract=off -ffunction-sections -fdata-sections -sSUPPORT_LONGJMP=wasm -Iinclude"
xargs -P"$(nproc)" -I{} sh -c 'emcc $host -c {} -o "$build/host/$(basename {} .c).o"' < "$build/sources"
# Its SSE2 path maps to WASM SIMD, a third faster at 16 kHz and up.
emcc $host -msimd128 -msse2 -DRELOQ_RATE_TRANSFER_NO_AVX2 -c src/reloq_rate_transfer.c -o "$build/host/reloq_rate_transfer.o"

# A registry naming only the wanted languages lets the linker drop the others.
keep=$(echo $languages | tr ' ' '|')
awk -v keep="_($keep)(,|\\\\(\\\\);)\$" '!/^    (&delta_lang_|delta_lang_bind_)/ || $0 ~ keep' "$vendor/src/reloq61_languages.c" > "$build/languages-$name.c"
emcc $flags -DEVV_ARENA=1 -I"$vendor/src/delta" -I"$vendor/src/port" -c "$build/languages-$name.c" -o "$build/languages-$name.o"

# The rule engine calls C functions through generic prototypes, which WASM only allows emulated.
emcc -Oz -msimd128 -sSUPPORT_LONGJMP=wasm -Iinclude web/reloq_web.c "$build/languages-$name.o" "$build"/host/*.o "$build/rules/libreloq61.a" \
  -o "$out/reloq-$name.mjs" -sMODULARIZE=1 -sEXPORT_ES6=1 -sENVIRONMENT=web,worker,node -sFILESYSTEM=0 \
  -sALLOW_MEMORY_GROWTH=1 -sINITIAL_MEMORY=67108864 -sSTACK_SIZE=2097152 \
  -sEXPORTED_RUNTIME_METHODS=ccall,HEAPU8,HEAP16 -sINCOMING_MODULE_JS_API=onPcm,locateFile,wasmBinary \
  -sEMULATE_FUNCTION_POINTER_CASTS=1 -sBINARYEN_EXTRA_PASSES=--pass-arg=max-func-params@32
cp web/*.html web/*.mjs web/*worker.js "$out/"
# Feedback has to name the exact build. Set BUILD_ID when the tree is not a clean checkout.
echo "\"${BUILD_ID:-$(git describe --always --dirty)}\"" > "$out/reloq-$name.json"
ls -l "$out"
