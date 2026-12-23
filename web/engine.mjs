// One engine wrapper for the browser worker and Node, so both render a feedback item identically.
export const RATE = 11025;
export async function load(name) {
  const {default: create} = await import(`./reloq-${name}.mjs`);
  let pcm = [], samples = 0, marks = [], known = [];
  const mod = await create({onPcm: p => { pcm.push(p); samples += p.length; return 1; }, onMark: () => marks.push(samples)});
  const n = 'number', s = 'string';
  const knobs = wanted => {
    for (const k of known) if (!(k in wanted)) mod.ccall('knob', null, [s, n], [k, 0]);
    known = Object.keys(wanted);
    for (const k of known) mod.ccall('knob', null, [s, s], [k, String(wanted[k])]);
  };
  return {
    preset: (lang, voice, parameter) => mod.ccall('preset', n, [n, n, n], [lang, voice, parameter]),
    // item: {lang, voice, speed, pitch, knobs, text, phonemes}. Phonemes win over text when present.
    render(item) {
      pcm = []; samples = 0; marks = [];
      knobs(item.knobs ?? {});
      const input = item.phonemes || item.text, tags = item.phonemes ? 1 : 0;
      const ok = mod.ccall('speak', n, [n, n, n, n, n, n, n, s], [item.lang, 1, item.voice, item.speed, item.pitch, tags, 1, input]);
      if (!ok || !samples) throw new Error('The engine could not speak this text.');
      const audio = new Int16Array(samples); let at = 0;
      for (const p of pcm) { audio.set(p, at); at += p.length; }
      return {audio, marks, spoken: mod.ccall('phonemes', s, [n, n, s], [item.lang, tags, input])};
    },
  };
}
export const hash = async audio => [...new Uint8Array(await crypto.subtle.digest('SHA-256', audio))].map(b => b.toString(16).padStart(2, '0')).join('');
