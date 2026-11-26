const A='A.slice(-8)]';const add=(l,x)=>[l,[[A,'A.slice(-8),'+x+']']]];
module.exports=[
add('o4','s.slice(-4)'),add('o7','s.slice(-7)'),add('o1','s.slice(-1)'),
add('m8',"s[s.lastIndexOf(s.slice(-8),s.length-9)+8]"),
add('m12',"s[s.lastIndexOf(s.slice(-12),s.length-13)+12]"),
add('m5',"s[s.lastIndexOf(s.slice(-5),s.length-6)+5]"),
add('w2',"s.match(/\\w*\\W*\\w*$/)"),
add('linehead',"s.slice(s.lastIndexOf('\\n')).slice(0,4)"),
add('col',"s.length-s.lastIndexOf('\\n')"),
add('lastop',"s.match(/[^\\w]*$/)"),
add('s2a',"s.slice(-3,-1)"),
add('A3',"A.slice(-3)"),
add('A12',"A.slice(-12)"),
add('Ash',"A.slice(-20).match(/0*\\D?0*\\D?0*$/)"),
];
