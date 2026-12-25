# conf.sh name jo-args... : template + V8 7.0 ideal
n=$1; shift; ./jo one=1 "$@" | tail -1 > t/$n.js; echo "code $(( $(wc -c < t/$n.js) - 5 ))"; cd gs; /home/user/n11/node_modules/node/bin/node trace.js ../t/$n.js ../t/$n.bin; cd ..; cat t/$n.js
