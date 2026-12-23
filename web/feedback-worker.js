import {load, hash} from './engine.mjs';
let engine;
onmessage = async ({data: {id, module, call, args}}) => {
  try {
    engine ??= load(module);
    const result = (await engine)[call](...args);
    if (call === 'render') result.sha256 = await hash(result.audio);
    postMessage({id, result});
  } catch (e) { postMessage({id, error: String(e.message || e)}); }
};
