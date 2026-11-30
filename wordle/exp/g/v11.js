module.exports = st => ['Y.search(x)>5', 'x>1|Y.search(x)>5', 'x>0|Y.search(x)>5', 'x>2|Y.search(x)>5', 'x>3|Y.search(x)>5'].map(c => ['cls ' + c, { opt: { cls: c } }]);
