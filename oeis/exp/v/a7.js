const add=e=>[['A.slice(-8)]',`A.slice(-8),${e}]`]];
module.exports=[
['add lastparen',add("s.slice(-99).match(/\\w*\\([^()]*$/)+''")],
['add 2words',add("s.slice(-99).match(/\\w*\\W*\\w*$/)")],
['add prevword',add("s.slice(-99).match(/\\w*\\W*(?=\\w*$)/)")],
['add lastparenW',add("s.slice(-99).match(/\\w*(?=\\([^()]*$)/)+''")],
['add lastparenW2',add("s.slice(-99).match(/\\w*(?=\\([^()]*$)|$/)")],
];
