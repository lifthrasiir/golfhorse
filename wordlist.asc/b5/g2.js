const g1 = [[';l.m=new Map', ''], ['dd=l.m.get(c)', 'dd=m.get(c+1)'], ['l.m.set(c,l.m.get(c)|n)', 'm.set(c+1,m.get(c+1)|n)']];
const g4 = [[',m=g.charCodeAt(1),v=g.charCodeAt(0))', ',m,v=g.charCodeAt(0))'], ['s=Math.imul(Math.imul(C[u]^m,16777619)^v,16777619)', 's=A(g,C[u])']];
const g5 = [['Float32Array(101);q[100]=-5', 'Float32Array(101).fill(-5)']];
module.exports = { g145: [...g1, ...g4, ...g5], g14: [...g1, ...g4] };
