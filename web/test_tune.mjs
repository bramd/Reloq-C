// node web/test_tune.mjs : the acceptance rules, without an engine or Claude.
import assert from 'node:assert';
import {readFileSync} from 'node:fs';
import {check} from './tune.mjs';
const knobs = JSON.parse(readFileSync(new URL('knobs-nl.json', import.meta.url), 'utf8'));
for (const [name, [low, high, normal]] of Object.entries(knobs)) assert(low <= normal && normal <= high, name);
const v = (list, feedback = [1]) => check({feedback, knobs: list.map(([name, value]) => ({name, value}))}, knobs, [1, 2]);
assert.deepEqual(v([['NL_RDIP', 12]]), {NL_RDIP: 12});
for (const bad of [v([]), v([['NL_RDIP', 99]]), v([['PATH', 1]]), v([['constructor', 1]]), v([['NL_RDIP', 12]], [7]), v([['NL_RDIP', 12]], [])]) assert.equal(typeof bad, 'string');
console.log('ok');
