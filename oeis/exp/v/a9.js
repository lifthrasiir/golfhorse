const add=e=>[['A.slice(-8)]',`A.slice(-8),${e}]`]];
module.exports=[
['add o1D',add("s.slice(-1)+D")],
['add o2D',add("s.slice(-2)+D")],
['add cls6D',add("A.slice(-6)+D")],
['word o1',[['s.match(/\\w*$/)','s.match(/\\W?\\w*$/)']]],
];
