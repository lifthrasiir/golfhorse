const W="s.match(/\\w*$/)";const r=(l,x)=>[l,[[W,x]]];
module.exports=[
 r('wdot',"s.match(/[\\w.]*$/)"),r('wW1',"s.match(/\\W?\\w*$/)"),r('wparen',"s.match(/\\w*\\(?\\w*$/)"),r('A_w',"A.match(/\\w*$/)"),
 ['num_A',[["match(/0*\\D?0*$/)","match(/0*\\D?0*\\D?$/)"]]],
 ['num_B',[["match(/0*\\D?0*$/)","match(/\\D?0*\\D?0*$/)"]]],
 ['num_C',[["match(/0*\\D?0*$/)","match(/0*.?0*$/)"]]],
 ['num_s',[["match(/0*\\D?0*$/)","match(/a*\\W?a*$/)"]]],
 ['no_word',[["s.match(/\\w*$/),",""]]],
 ['no_num',[[".match(/0*\\D?0*$/),",","]]],
 ['A2',[["A.slice(-8)]","A.slice(-8),A.slice(-2)]"]]],
];
