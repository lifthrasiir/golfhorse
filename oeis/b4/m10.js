const E="A.slice(-8)]";const add=(l,x)=>[l,[[E,"A.slice(-8),"+x+"]"]]];
const W="s.match(/\\w*$/)";const w=(l,x)=>[l,[[W,x]]];
module.exports=[
 add('A2','A.slice(-2)'),add('sdig','s.match(/.?\\d*.?\\d*$/)'),add('s2num','s.match(/\\D?\\d*$/)'),add('Apw','A.match(/.?a*.?a*$/)'),
 add('Aw2','A.match(/.?0*.?0*.?0*.?0*$/)'),add('s7','s.slice(-7)'),
 w('w1',"s.match(/.?\\w*$/)"),w('w2',"s.match(/\\w*.?\\w*$/)"),w('w3',"s.match(/\\w*\\W?\\w*$/)"),w('w4',"s.match(/[\\w.]*$/)"),
 ['dD',[["a[3]+D","d+D"]]],['aD2',[["a[3]+D","a.slice(-2)+D"]]],
];
