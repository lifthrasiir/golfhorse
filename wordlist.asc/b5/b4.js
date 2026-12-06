const { ctxN, addY } = require('./h.js');
module.exports = { b4: [['d=(b=f<(e=d*m|1))?e:(f-=e,d-e);for(u=30;u--;)', 'd=(b=f<(e=d*m|1))?e:(f-=e,d-e);for(u=(b-m)**2>1e-5&&31;u--;)'], ...ctxN(49, 31, 49, 30).map(([a, b]) => typeof a == 'string' ? [a.replace('for(u=30;u--;)for(s=w[u],', 'for(s=w[u],'), b.replace('for(u=31;u--;)for(s=w[u],', 'for(s=w[u],')] : a), ...addY('[y&63,b]')] };
