module.exports = st => {
  const L = [];
  for (const al of [.6, .7, .8, .9, 1.1]) L.push(['al ' + al, { opt: { al } }]);
  for (const lr of [450, 500, 650, 700]) L.push(['lr ' + lr, { lr }]);
  return L;
};
