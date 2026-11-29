const AM="s.replace(/\\w/g,c=>1/c?0:'a')";const r=(l,x)=>[l,[[AM,x]]];
const N="match(/.?0*.?0*$/)";const n=(l,x)=>[l,[[N,"match(/"+x+"/)"]]];
module.exports=[
 r('dig0',"s.replace(/\\d/g,0)"),r('dig0L',"s.replace(/\\d/g,0).replace(/[a-z]/gi,'a')"),
 r('lowup',"s.replace(/\\w/g,c=>1/c?0:c<'a'?'A':'a')"),
 r('num_kept',"s.replace(/\\w/g,c=>1/c?0:c>'Z'?'a':c)"),
 r('n_pun',"s.replace(/\\w/g,c=>1/c?0:'a').replace(/[()]/g,'(')"),
 n('H1','.?0*.?0*.?0*$'),n('H2','.?.?0*.?0*$'),n('H3','.?0*.?.?0*$'),n('H4','.?0*.?0*$'),n('H5','.?a*0*.?0*$'),n('H6','.?0*.?[0a]*$'),n('H7','.?[0a]*.?[0a]*$'),
 ['a4c',[["a=A.slice(-4),","a=A.slice(-4),A.slice(-3),"]]],
 ['A8_6',[["A.slice(-8)]","A.slice(-6)]"]]],['A8_10',[["A.slice(-8)]","A.slice(-10)]"]]],['A8_12',[["A.slice(-8)]","A.slice(-12)]"]]],
 ['a4_3',[["a=A.slice(-4),a[3]","a=A.slice(-3),a[2]"]]],['a4_5',[["a=A.slice(-4),a[3]","a=A.slice(-5),a[4]"]]],
];
