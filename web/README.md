# ReLoq C in WebAssembly: feasibility study

A working proof of concept, not a product. The full engine runs client-side,
single-threaded in a Web Worker, and needs no special HTTP headers.

## Build and try

    source /path/to/emsdk/emsdk_env.sh     # tested with Emscripten 7.0.5
    bash web/build.sh en enus61
    bash web/build.sh de "dede61 enus61"
    bash web/build.sh fr frfr61
    python3 -m http.server -d web/dist 8765

The first build compiles every language (a few minutes); later ones only link.

## Measured (2.7.0, commit d402d169)

- 17 languages, 148 test lines at 11025 Hz: same sample count as the native
  Linux build on every line, at most 3 of 32767 sample steps apart.
- English, German and French spoke in headless Chrome, Edge and Firefox,
  without cross-origin isolation. Safari and phones are untested.
- Memory stayed at 64 MB over 351 consecutive utterances.
- Speed in Node on a desktop: about 120 times real time at 11025 Hz and 20
  times at 16 to 48 kHz. The native build slows down at those rates too.

| Module | Raw | Brotli |
| --- | --- | --- |
| English | 30 MB | 5.9 MB |
| German with English | 37 MB | 6.3 MB |
| French | 22 MB | 5.6 MB |
| English, Japanese and Chinese/Korean dictionaries removed | 25 MB | 3.7 MB |
| All 17 languages | 95 MB | 10.5 MB |

The row with dictionaries removed was a one-off link; `build.sh` does not do this yet.

## What the port needed

- `EVV_NO_THREADS`: engine messages run on the caller instead of two threads.
- Prototypes that disagreed between C files. WASM checks them, native ABIs do not.
- Fixed arguments for the two variadic rule entries, as on Apple ARM64.
- `EMULATE_FUNCTION_POINTER_CASTS`, because rules call C functions through
  generic prototypes. Generating exact prototypes would remove this.

With the flag off, the native Linux build's output is bit-identical to before.

## Open

- Permission. Publishing a module distributes the engine to every visitor.
  `vendor/openevv61/NOTICE` says parts derive from IBM and ETI material that
  the project cannot license. GPL-3.0 source obligations also apply.
- Leave the unused CJK dictionaries and Unicode names out of single-language builds.
- Dictionaries, index marks, pause and mid-sentence stop in the JavaScript API.
