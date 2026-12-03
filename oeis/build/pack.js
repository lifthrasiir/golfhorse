// Self-contained optimal RegPack crusher (supports nested tokens in definitions via topological ordering!)
function escapeStr(s, q) {
  let r = s.replace(/\\/g, '\\\\');
  if (q === '"') r = r.replace(/"/g, '\\"');
  else if (q === "'") r = r.replace(/'/g, "\\'");
  else if (q === '`') r = r.replace(/`/g, '\\`').replace(/\$\{/g, '\\${');
  return r;
}

function getTokens(str, allowNewline) {
  const used = new Set();
  for (let i = 0; i < str.length; i++) used.add(str.charCodeAt(i));
  const toks = [];
  for (let c = 1; c < 32; c++) {
    if (c === 13) continue;
    if (c === 10 && !allowNewline) continue;
    if (!used.has(c)) toks.push(String.fromCharCode(c));
  }
  return toks;
}

function findCandidates(body, defs, q) {
  // Search in `defs + body` (or `body` + `defs` separated by a sentinel so substrings don't cross def boundaries improperly)
  // Actually, if we put new def at the END of defs (`defs = defs + sub + tok`),
  // then replacing `sub` in `body` (and any def that doesn't depend on it? Wait: if we replace `sub` inside an earlier def,
  // then the new `tok` would appear in an earlier def, which is expanded BEFORE `tok`! That breaks unless new def is placed BEFORE that earlier def.)
  // So:
  // Option 1: `sub` has NO tokens -> we can replace in `defs` AND `body`, and PREPEND `sub + tok` to `defs`!
  // Option 2: `sub` HAS tokens -> we replace ONLY in `body`, and APPEND `sub + tok` to `defs`!
  const full = defs + body;
  const dLen = defs.length;
  const n = full.length;
  const maxLen = Math.min(40, n >> 1);
  const cands = [];
  let activePos = new Map();
  for (let i = 0; i + 2 <= n; i++) {
    const sub = full.slice(i, i + 2);
    let arr = activePos.get(sub);
    if (!arr) { arr = []; activePos.set(sub, arr); }
    arr.push(i);
  }
  for (let len = 2; len <= maxLen && activePos.size > 0; len++) {
    const nextPos = new Map();
    for (const [sub, positions] of activePos) {
      if (positions.length < 2) continue;
      let bs = 0;
      for (let k = sub.length - 1; k >= 0 && sub[k] === '\\'; k--) bs++;
      const hasTok = /[\x01-\x1f]/.test(sub);
      if (bs % 2 === 0 && !sub.includes(q)) {
        if (!hasTok) {
          // Can replace across defs and body (excluding straddling dLen)
          let count = 0, last = -1e9;
          for (let k = 0; k < positions.length; k++) {
            const p = positions[k];
            if (p < dLen && p + len > dLen) continue;
            if (p >= last + len) { count++; last = p; }
          }
          const gain = (count - 1) * len - (count + 1);
          if (gain > 0) cands.push({ sub, len, count, gain, mode: 'prepend' });
        } else {
          // Can replace in body only, and append to defs!
          let count = 0, last = -1e9;
          for (let k = 0; k < positions.length; k++) {
            const p = positions[k];
            if (p < dLen) continue;
            if (p >= last + len) { count++; last = p; }
          }
          const gain = (count - 1) * len - (count + 1);
          if (gain > 0) cands.push({ sub, len, count, gain, mode: 'append' });
        }
      }
      if (len < maxLen) {
        for (let k = 0; k < positions.length; k++) {
          const p = positions[k];
          if (p + len < n) {
            const ext = sub + full[p + len];
            let arr = nextPos.get(ext);
            if (!arr) { arr = []; nextPos.set(ext, arr); }
            arr.push(p);
          }
        }
      }
    }
    activePos = nextPos;
  }
  return cands;
}

function wrapPacked(s, usedToks, q, code) {
  if (usedToks.length === 0) return code;
  const maxChar = usedToks[usedToks.length - 1];
  const minChar = usedToks[0];
  const re = `[${minChar}-${maxChar}]`;
  const varName = ['G','K','M','Q','U','V','W','Y','Z'].find(v => !code.includes(v)) || 'G';
  return `for(_=${q}${s}${q};${varName}=/${re}/.exec(_);)with(_.split(${varName}))_=join(shift());eval(_)`;
}

function verify(r, code) {
  const m = r.match(/eval\((\w)\)$/);
  if (!m && r !== code) return false;
  try {
    const un = new Function('with(this){' + r.replace(/eval\((\w)\)$/, 'return $1') + '}').call({});
    return un === code;
  } catch (e) { return false; }
}

function pack(code, beamWidth = 16) {
  let best = code;
  const quotes = ['"', "'"];
  if (!code.includes('`') && !code.includes('${')) quotes.push('`');

  for (const q of quotes) {
    const s0 = escapeStr(code, q);
    const toks = getTokens(s0, q === '`');
    let beam = [{ defs: '', body: s0, ti: 0 }];
    for (let step = 0; step < toks.length && beam.length > 0; step++) {
      const nextBeam = [];
      const seen = new Set();
      for (const st of beam) {
        const cands = findCandidates(st.body, st.defs, q);
        if (cands.length === 0) {
          const r = wrapPacked(st.defs + st.body, toks.slice(0, st.ti), q, code);
          if (r.length < best.length && verify(r, code)) best = r;
          continue;
        }
        cands.sort((a, b) => b.gain - a.gain || b.len - a.len);
        const picks = [];
        const addPick = c => { if (c && !picks.includes(c)) picks.push(c); };
        for (let k = 0; k < Math.min(beamWidth, cands.length); k++) addPick(cands[k]);
        cands.sort((a, b) => (b.gain * 2 + b.len) - (a.gain * 2 + a.len));
        addPick(cands[0]);
        cands.sort((a, b) => (b.gain * 2 + b.count) - (a.gain * 2 + a.count));
        addPick(cands[0]);

        const tok = toks[st.ti];
        for (const c of picks) {
          let ndefs, nbody;
          if (c.mode === 'prepend') {
            ndefs = c.sub + tok + st.defs.split(c.sub).join(tok);
            nbody = st.body.split(c.sub).join(tok);
          } else {
            ndefs = st.defs + c.sub + tok;
            nbody = st.body.split(c.sub).join(tok);
          }
          const full = ndefs + nbody;
          if (seen.has(full)) continue;
          seen.add(full);
          nextBeam.push({ defs: ndefs, body: nbody, ti: st.ti + 1 });
          const r = wrapPacked(full, toks.slice(0, st.ti + 1), q, code);
          if (r.length < best.length && verify(r, code)) best = r;
        }
      }
      nextBeam.sort((a, b) => (a.defs.length + a.body.length) - (b.defs.length + b.body.length));
      beam = nextBeam.slice(0, beamWidth);
    }
  }
  return best;
}

module.exports = { pack };
if (require.main === module) {
  const fs = require('fs');
  const c = fs.readFileSync(process.argv[2], 'utf8').replace(/\n$/, '');
  const r = pack(c, 8);
  console.log(c.length, '->', r.length);
  if (process.argv[3]) fs.writeFileSync(process.argv[3], r);
}
