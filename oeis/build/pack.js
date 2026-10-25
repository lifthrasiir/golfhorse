// usage: node build/pack.js code.js [out.js] — RegPack (no var renaming) over a grid of crusher factors; verifies the unpacked text.
// Also usable as a module: pack(code) -> shortest verified packed string (or code itself if not shorter).
const RP=process.env.REGPACK||require('path').join(__dirname,'../../node_modules/regpack');
function pack(code,quiet){
  const {packer}=require(RP+'/regPack.js');
  let best=code;const ce=console.warn;console.warn=()=>{};
  for(const g of [0,1,2,3])for(const l of [0,1,2])for(const cp of [0,1])for(const tb of [0,1]){
    let L;try{L=packer.runPacker(code,{reassignVars:false,crushGainFactor:g,crushLengthFactor:l,crushCopiesFactor:cp,crushTiebreakerFactor:tb,useES6:true})}catch(e){continue}
    for(const d of L)for(const r of [d.contents,...d.result.map(x=>x[1])]){
      if(r.length>=best.length||/[^\x00-\x7f]/.test(r))continue;
      // verify: replace the final eval(X) with a return
      const m=r.match(/eval\((\w)\)$/);if(!m&&r!==code)continue;
      let un;try{un=new Function('with(this){'+r.replace(/eval\((\w)\)$/,'return $1')+'}').call({})}catch(e){continue}
      if(un===code)best=r;
    }
  }
  console.warn=ce;return best;
}
module.exports={pack};
if(require.main===module){const fs=require('fs');const c=fs.readFileSync(process.argv[2],'utf8').replace(/\n$/,'');const r=pack(c);console.log(c.length,'->',r.length);if(process.argv[3])fs.writeFileSync(process.argv[3],r)}
