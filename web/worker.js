let mod, name, t0;
onmessage = async ({data: d}) => {
  try {
    if (name !== d.module) {
      t0 = performance.now(); name = d.module;
      const {default: create} = await import(`./reloq-${name}.mjs`);
      mod = await create({onPcm: pcm => { postMessage({pcm, ms: performance.now() - globalThis.start}, [pcm.buffer]); return 1; }});
      postMessage({loaded: performance.now() - t0});
    }
    const start = globalThis.start = performance.now();
    const ok = mod.ccall('speak', 'number', [...Array(7).fill('number'), 'string'], [d.lang, d.rate, d.voice, d.speed ?? -1, -1, 0, 0, d.text]);
    postMessage({done: ok, ms: performance.now() - start, heap: mod.HEAPU8.length});
  } catch (e) { postMessage({error: String(e.stack || e)}); }
};
