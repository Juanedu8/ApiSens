# uso: send.sh <id> "cmd1" "cmd2" ...  -> espera la respuesta del monitor en vivo
id=$1; shift; Q=/tmp/apisens_q
printf '%s\n' "$@" > $Q/$id.tmp && mv $Q/$id.tmp $Q/$id.cmd
for i in $(seq 1 120); do [ -f $Q/$id.resp ] && { cat $Q/$id.resp; rm $Q/$id.resp; exit 0; }; sleep 0.5; done
echo "sin respuesta del monitor"; exit 1