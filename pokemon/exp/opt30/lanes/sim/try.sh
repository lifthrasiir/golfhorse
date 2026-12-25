# each arg: feature list; tune at per=4 (single thread), then report at per=3
one(){ x=$(timeout 55 ./b per=4 t=1 r=99 tl=20 "f=$1" | tail -1); f=${x#* }; f=${f%,}; echo "tuned ${x%% *} -> $(./b per=3 "f=$f" | head -1) :: $f"; }
for a in "$@"; do one "$a" & done; wait
