M='~l>>3'; W='[D<0,j,s,d]'
# suffix-word match for E; suffix-prefix match for L
SW='(()=>{for(let k=1;k<$.length-1;k++)if(SET.has($.slice(k)))return $.length-k;return 0})()'
SP='(()=>{const s=$+AL[l];for(let k=1;k<s.length-1;k++)if(PRE.has(s.slice(k)))return s.length-k;return 0})()'
SPW='(()=>{const s=$+AL[l];for(let k=1;k<s.length-1;k++)if(SET.has(s.slice(k)))return s.length-k;return 0})()'
node mx.js "$M" "$W" l "[D==0?'sw'+$SW:undefined]"
node mx.js "$M" "$W" l "[D>0?'sp'+$SP:undefined]"
node mx.js "$M" "$W" l "[D==0?'sw'+$SW:D>0?'sp'+$SP:undefined]"
node mx.js "$M" "$W" l "[D==0?'sw'+$SW:D>0?'sp'+$SP+'.'+l:undefined]"
node mx.js "$M" "$W" l "[D==0?'sw'+$SW:D>0?'sp'+$SP+'.'+$SPW:undefined]"
node mx.js "$M" "$W" l "[D==0?'sw'+$SW:D>0?'sp'+$SP:'m'+$SW]"
