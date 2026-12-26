// node make-round.mjs dist/ round-nl.json changes.patch base-commit out/ : pack a build as a round folder for the feedback site.
import {readFileSync, writeFileSync, mkdirSync, copyFileSync} from 'node:fs';
import {brotliCompressSync, constants} from 'node:zlib';
import {resolve} from 'node:path';
import {pathToFileURL} from 'node:url';
const [dist, definition, patch, base, out] = process.argv.slice(2), round = JSON.parse(readFileSync(definition, 'utf8')), {module} = round;
round.build = JSON.parse(readFileSync(`${dist}/reloq-${module}.json`, 'utf8'));

// A comparison between identical sounds wastes a listener's time.
const {load, hash} = await import(pathToFileURL(resolve(dist, 'engine.mjs')).href), engine = await load(module), knobs = Object.fromEntries(round.variants.map(v => [v.name, v.knobs]));
for (const {text, phonemes, compare = []} of round.samples) {
  const item = {lang: round.lang, voice: 1, speed: -1, pitch: -1, text, phonemes};
  const heard = await Promise.all((compare.length ? compare : [round.variants[0].name]).map(name => hash(engine.render({...item, knobs: knobs[name]}).audio)));
  if (new Set(heard).size < heard.length) throw new Error(`These versions sound the same: ${text} (${compare.join(', ')})`);
}

// A control that changes nothing would puzzle a tester. The middle step is the voice as it is now.
for (const {title, samples, controls} of round.tune ?? []) for (const text of samples) for (const {label, steps} of controls) {
  const heard = await Promise.all(steps.map(step => hash(engine.render({lang: round.lang, voice: 1, speed: -1, pitch: -1, text, knobs: {...round.variants[0].knobs, ...step}}).audio)));
  if (new Set(heard).size < heard.length) throw new Error(`Steps sound the same: ${title}, ${label}, in: ${text}`);
}

mkdirSync(out); // Fails when the folder exists: testers' browsers keep a published round forever.
for (const name of ['engine.mjs', 'feedback-worker.js', 'replay.mjs', `reloq-${module}.mjs`, `reloq-${module}.json`, `reloq-${module}.wasm`]) copyFileSync(`${dist}/${name}`, `${out}/${name}`);
const wasm = readFileSync(`${dist}/reloq-${module}.wasm`);
writeFileSync(`${out}/reloq-${module}.wasm.br`, brotliCompressSync(wasm, {params: {[constants.BROTLI_PARAM_QUALITY]: 9, [constants.BROTLI_PARAM_LGWIN]: 24, [constants.BROTLI_PARAM_SIZE_HINT]: wasm.length}}));
copyFileSync(patch, `${out}/changes.patch`);
writeFileSync(`${out}/round.json`, JSON.stringify(round, null, 1));
writeFileSync(`${out}/SOURCE.txt`, `Source of the speech module, build ${round.build}
Licence: GNU GPL version 3, see LICENSE in the source. Origin of the voice data: vendor/openevv61/NOTICE.

1. Get ReLoq C at commit ${base}:
   https://github.com/hozosch/Reloq-C/archive/${base}.tar.gz
2. Apply changes.patch from this site in the unpacked folder: patch -p1 < changes.patch
3. Install Emscripten 7.0.5 and run: bash web/build.sh ${module} "${round.languages}"
`);
console.log(`${out}: ${round.samples.length} sentences, ${round.samples.filter(s => s.compare).length} comparisons`);
