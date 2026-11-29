// Frame catalogue shared by the sweep driver and the assembler.
// A frame: hash id (enc --hash), K, digit index, offsets r/h/t, direction.
// JS template: X = the charCodeAt expression, K = constant; `ipos` says where i
// appears relative to X ('L' before, 'R' after, '' not at all).
const HASHES = {
  22: ['e+=i/X', 'L'], 23: ['e-=i/X', 'L'], 24: ['e*=i/X', 'L'], 25: ['e/=X/i', 'R'],
  26: ['e/=i/X', 'L'], 27: ['e*=X/i', 'R'], 28: ['e+=X/i', 'R'], 29: ['e-=X/i', 'R'], 51: ['e-=e/X', ''],
  0: ['e+=e/X', ''], 1: ['e+=X/e', ''], 49: ['e-=X/e', ''],
  2: ['e=e/X+i', 'R'], 3: ['e=X/e+i', 'R'], 13: ['e=i-e/X', 'L'], 14: ['e=e/X-i', 'R'],
  15: ['e=i/e+X', 'L'], 17: ['e=i-X/e', 'L'], 18: ['e=X/e-i', 'R'],
  30: ['e=i+e/X', 'L'], 31: ['e=i+X/e', 'L'], 32: ['e=X-e/i', 'R'], 33: ['e=X+e/i', 'R'],
  45: ['e=i/e-X', 'L'], 46: ['e=X-i/e', 'R'],
  16: ['e=e/X+K', ''], 34: ['e=K-e/X', ''], 36: ['e=K/e+X', ''], 37: ['e=X/e+K', ''],
  38: ['e=X/e-K', ''], 39: ['e=K-X/e', ''], 40: ['e=X-e/K', ''], 6: ['e=e/K+X', ''],
  44: ['e=e/X-K', ''], 47: ['e=K/e-X', ''], 48: ['e=X-K/e', ''],
};
// read/test expressions for (r,h,t); null if the combination needs i on a given side
function loopParts(ipos, r, h, t) {
  if (t == 0) return r == 0 && h == 0 ? { rd: 'i/2', ts: 'i++%65', init: 2 } : null;
  if (r == 0 && h == 0) return { rd: 'i/2', ts: '++i%65', init: 1 };
  // the increment sits in the read: i before X sees the old value, after X the new one
  const hh = ipos == 'L' ? 0 : ipos == 'R' ? 1 : h;
  if (hh != h) return null;
  return { rd: r ? '++i/2' : 'i++/2', ts: 'i%65', init: 1 };
}
function build(f, data) {
  const [tpl, ipos] = HASHES[f.hash];
  const lp = loopParts(ipos, f.r, f.h, f.t);
  if (!lp) return null;
  const X = '`\u0000`.charCodeAt(' + lp.rd + ')';
  const H = tpl.replace('K', f.k).replace('X', X);
  const D = `e.toString(16)[${f.dig}]`;
  const body = f.fwd ? `w=${lp.ts}?w+${D}:[console.log(w)]` : `w=${lp.ts}?${D}+w:[console.log(w)]`;
  const src = `for(w=e=i=${lp.init};${H};)${body}`;
  const [pre, post] = src.split('\u0000');
  return { src, code: pre.length + post.length, init: lp.init, pre, post };
}
// enc command-line for a frame
function encArgs(f) {
  const lp = loopParts(HASHES[f.hash][1], f.r, f.h, f.t);
  return `--hash ${f.hash} --k ${f.k} --dig ${f.dig} --r ${f.r} --h ${f.h} --t ${f.t} --init ${lp.init}${f.fwd ? ' --fwd' : ''}`;
}
module.exports = { HASHES, loopParts, build, encArgs };
