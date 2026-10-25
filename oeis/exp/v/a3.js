const add=e=>[['a[3]+D]',`a[3]+D,${e}]`]];
module.exports=[
['word',add("s.match(/\\w*$/)")],
['wordW',add("s.match(/\\w*\\W?$/)")],
['wordD',add("s.match(/\\w*\\W?\\w*$/)")],
['alpha',add("s.match(/[a-z]*$/i)")],
['wordDot',add("s.match(/[\\w.]*$/)")],
['word+cls8',add("s.match(/\\w*$/),A.slice(-8)")],
['word+o7',[...add("s.match(/\\w*$/)"),["[...'0235'","[...'02357'"],['k>3','k>4']]],
['wordrepl0',[["[...'0235'","[...'235'"],['k>3','k>2'],...add("s.match(/\\w*$/)")]],
];
