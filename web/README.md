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

## Permission comes first

Publishing a module distributes the engine to every visitor.
`vendor/openevv61/NOTICE` says parts derive from IBM and ETI material that the
project cannot license, and GPL-3.0 source obligations apply. The maintainer
has to decide this before anything goes online.

## Measured (2.7.0, commit d402d169)

- All 17 languages, 148 test lines at 11025 Hz: same sample count as the native
  Linux build on every line, at most 3 of 32767 steps apart. American English
  and German had 117 of those lines, the others two or three each.
- The English module from `build.sh`: at most 4 steps apart at 11025, 22050 and
  48000 Hz over 24 lines.
- Voice, speed and rate can change between utterances. Cancelling from the
  audio callback works, and the next utterance is complete.
- English, German and French spoke in headless Chrome, Edge and Firefox,
  without cross-origin isolation. Safari and phones are untested.
- First utterance at 22050 Hz, engine start included: 0.3 to 0.6 s for about
  4 s of audio in Chrome and Edge, 0.1 to 0.2 s in Firefox, on a desktop.
- One- and two-language modules stayed at 64 MB over 300 and more utterances.

| Module | Raw | Brotli |
| --- | --- | --- |
| English | 30 MB | 5.9 MB |
| German with English | 37 MB | 6.3 MB |
| French | 22 MB | 5.6 MB |
| English, Japanese and Chinese/Korean dictionaries removed | 25 MB | 3.7 MB |
| All 17 languages | 95 MB | 10.5 MB |

The row with dictionaries removed was a one-off link; `build.sh` does not do this yet.

## Language feedback prototype

Needs a source tree with the Dutch probe patch. Design:
[LANGUAGE-FEEDBACK-WEB.md](../docs/LANGUAGE-FEEDBACK-WEB.md).

    BUILD_ID=dutch-text1 bash web/build.sh nl "nlnl61 dede61 enus61"
    python3 -m http.server -d web/dist 8765     # open /feedback.html
    cd web/dist
    node replay.mjs feedback.json replayed      # same audio as the tester heard

Pack a build as a round for the feedback site. The patch must turn the public
base commit into the source of this build:

    node web/make-round.mjs web/dist web/round-nl.json changes.patch BASE_COMMIT nl-1

The step that asks `claude -p` for the next round is `job/job.mjs` in the site's
repository. It needs `knobs-nl.json`, the settings with their limits.
`knobs-nl-more.json` holds settings for sounds nobody has complained about yet. Move
one to `knobs-nl.json`, here and on the job's machine, when that changes.
Feedback stays in the tester's browser until downloaded.

## What the port needed

- `EVV_NO_THREADS`: engine messages run on the caller instead of two threads.
- Prototypes that disagreed between C files. WASM checks them, native ABIs do not.
- Fixed arguments for the two variadic rule entries, as on Apple ARM64.
- `EMULATE_FUNCTION_POINTER_CASTS`, because rules call C functions through
  generic prototypes. Generating exact prototypes would remove this.

With the flag off, the native Linux build's output is bit-identical to before.

## Open

- Leave the unused CJK dictionaries and Unicode names out of single-language builds.
- Dictionaries, index marks and pause in the JavaScript API.
- Stopping mid-utterance: a worker busy in `speak` receives no messages. Split
  long text into sentences, or restart the worker.
- Third-party pages: a worker script must be same-origin, so embed the player
  as an iframe or host the files with the page. Browsers start audio only after
  a click or key press.
- Emscripten emits the older WASM exception encoding here. It sets the minimum
  Safari version, together with SIMD and module workers.
