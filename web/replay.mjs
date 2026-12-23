// node replay.mjs feedback.json out/ : reproduce each item as WAV and report what the engine said.
import {readFileSync, writeFileSync, mkdirSync} from 'node:fs';
import {load, hash, RATE} from './engine.mjs';
const [file, out] = process.argv.slice(2), items = JSON.parse(readFileSync(file, 'utf8')), engines = {};
mkdirSync(out, {recursive: true});
let changed = 0;
const report = [];
for (const [i, item] of items.entries()) {
  const row = {...item, id: i + 1};
  try {
    const {audio, marks, spoken} = (await (engines[item.module] ??= load(item.module))).render(item);
    const head = Buffer.alloc(44), bytes = audio.byteLength;
    head.write('RIFF'); head.writeUInt32LE(36 + bytes, 4); head.write('WAVEfmt ', 8); head.writeUInt32LE(16, 16); head.writeUInt16LE(1, 20);
    head.writeUInt16LE(1, 22); head.writeUInt32LE(RATE, 24); head.writeUInt32LE(RATE * 2, 28); head.writeUInt16LE(2, 32); head.writeUInt16LE(16, 34);
    head.write('data', 36); head.writeUInt32LE(bytes, 40);
    row.wav = `${i + 1}.wav`; writeFileSync(`${out}/${row.wav}`, Buffer.concat([head, Buffer.from(audio.buffer)]));
    row.spoken = spoken; row.wordStarts = marks.map(m => +(m / RATE).toFixed(3));
    row.sameAudio = await hash(audio) === item.sha256;
  } catch (e) { row.error = String(e.message || e); row.sameAudio = false; }
  changed += !row.sameAudio; report.push(row);
}
writeFileSync(`${out}/report.json`, JSON.stringify(report, null, 1));
console.log(`${items.length} items, ${changed} with different audio in this build`);
