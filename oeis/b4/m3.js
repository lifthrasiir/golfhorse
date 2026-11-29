const E="A.slice(-8)]";const add=(l,x)=>[l,[[E,"A.slice(-8),"+x+"]"]]];
module.exports=[
 add('s4','s.slice(-4)'),add('s6','s.slice(-6)'),add('s7','s.slice(-7)'),add('s9','s.slice(-9)'),
 add('A2','A.slice(-2)'),add('A3','A.slice(-3)'),add('A6','A.slice(-6)'),add('A12','A.slice(-12)'),add('A16','A.slice(-16)'),
 add('wW','s.match(/\w*\W*$/)'),add('Ww','s.match(/\W*\w*$/)'),add('line','s.match(/.*$/)'),add('D','D'),add('Dd','D+d'),
 add('skip1','s.slice(-2,-1)'),add('skip2','s.slice(-3,-1)'),add('pw','s.match(/\w*\W+\w*$/)'),
 add('lh','s.match(/\n.{0,3}/g).pop()'),
 ['o5to4',[["s.slice(-5)","s.slice(-4)"]]],['o5to6',[["s.slice(-5)","s.slice(-6)"]]],
 ['A8to7',[["A.slice(-8)","A.slice(-7)"]]],['A8to9',[["A.slice(-8)","A.slice(-9)"]]],['A8to10',[["A.slice(-8)","A.slice(-10)"]]],
 ['a4to3',[["a=A.slice(-4)","a=A.slice(-3)"],["a[3]","a[2]"]]],['a4to5',[["a=A.slice(-4)","a=A.slice(-5)"],["a[3]","a[4]"]]],
 ['w13',[[".13);w",".12);w"]]],
];
