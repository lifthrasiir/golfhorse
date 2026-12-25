# cf.sh name log i0 i1 U : confirm annealed sa3 result
grep -v start $2 | cut -f2 > al_$1; CX=$(grep -v start $2 | cut -f3 | sed 's/,$//;s/t=//'); TI=$(grep -v start $2 | cut -f3 | tr ',' '\n' | grep -n t= | cut -d: -f1)
bash conf.sh $1 al="$(cat al_$1)" mk="${6:-~l|15}" cx="$CX" ti=$((TI-1)) guard=${7:-1} i0="$3" i1="$4" U="$5"
