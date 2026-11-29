module.exports = st => [
  ['sel k&&depth', { opt: { sel: 'd.k&&d.s.length' } }],
  ['sel depth*!k', { opt: { sel: 'd.s.length*!d.k' } }],
];
