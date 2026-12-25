# al.sh pr seed secs ctx
./sa "alpha=${5:-$(cat al0)}" ctx=${4:-0,2,~,u,1,-,3} form=pow div=.2 c=.8 cons=0 pr=$1 seed=$2 secs=$3 T=.5
