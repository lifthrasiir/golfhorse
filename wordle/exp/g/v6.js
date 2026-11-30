const fs=require('fs'); module.exports = st => ['a9','a9b','a8'].map(f => [f, JSON.parse(fs.readFileSync(f+'.json'))]);
