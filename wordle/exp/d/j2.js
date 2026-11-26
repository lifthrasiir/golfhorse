module.exports = [
 { name: 'base', o: {} },
 { name: 'd+!k', o: { sel: 'd=>d.s.length+!d.k' } },
 { name: 'd', o: { sel: 'd=>d.s.length' } },
 { name: 'd-!k*?', o: { sel: 'd=>(d.s.length>1?d.s.length*2:0)+!d.k' } },
 { name: 'lr700', o: { lr: 700 } }, { name: 'lr900', o: { lr: 900 } },
 { name: 'w03', o: { w0: .03 } }, { name: 'w05', o: { w0: .05 } },
 { name: 'a0.25', o: { a0: .25 } }, { name: 'a0.15', o: { a0: .15 } },
];
