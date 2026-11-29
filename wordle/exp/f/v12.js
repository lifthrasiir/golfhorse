module.exports = st => ['(j+1)/50','(j+1)/99','(j+1)/150','(j+3)/99'].flatMap(a => [['w0 j/300 a0 ' + a, { opt: { w0e: 'j/300', a0e: a } }], ['w0 .04 a0 ' + a, { opt: { w0e: '.04', a0e: a } }]]);
