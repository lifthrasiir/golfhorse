// usage: node exp/linemap.js prog.js — which OEIS line(s) each code line prints.
const __ids=require('./ids.json');const __E=require('fs').readFileSync(__dirname+'/../oeis.txt','utf8').trim().split('\n');
const __P=require('fs').readFileSync(process.argv[2],'utf8');
const __src=__P.replace(/^(.*)$/mg,(l)=>l.startsWith('console.log(`')||/^\d/.test(l)||/`\)$/.test(l)?l:l+'\n__M('+JSON.stringify(l)+')');
const __o=[];let __last=0;const __log=console.log;const __out=[];
globalThis.__M=l=>{__out.push((__o.length>__last?__o.slice(__last).map(w=>{const i=__E.indexOf(w);return i<0?'?':(i+1)+' '+__ids[i].a+' '+(__ids[i].name||'').slice(0,40)}).join(' | '):'-').padEnd(60)+' <= '+l.slice(0,70));__last=__o.length};
console.log=(...a)=>a.forEach(x=>(x+'').split('\n').forEach(w=>__o.push(w)));
try{new Function(__src)()}catch(e){__out.push('ERR '+e)}console.log=__log;console.log(__out.join('\n'))
