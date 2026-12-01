# uso: tri.sh <condicion> <n>  -> local (apisens stats) + CoAPS directo + dashboard (apisensd /api/status)
C=$1; N=${2:-5}
H=${RPI:?"define RPI=<usuario-rpi>@<ip-rpi>"}
S="-i $HOME/.ssh/apisens_rpi_ed25519 -o BatchMode=yes -o ControlMaster=auto -o ControlPath=/tmp/ssh_apisens_%r@%h -o ControlPersist=600"
OUT=/mnt/c/ApiSens/entrega/evidence/F2/2026-12-01_E4_tres_estados.csv
[ -f $OUT ] || echo "condicion,i,hora_local_pc,peso_local_kg,edad_local_s,hora_rpi,peso_coaps_kg,cbor_hex,rc,dif_coaps_g,peso_dashboard_kg,edad_dashboard_s,temp_dashboard_C,edad_temp_s" > $OUT
for i in $(seq 1 $N); do
  tl=$(date +%H:%M:%S)
  L=$(timeout 30 bash /mnt/c/ApiSens/tools/agente/send.sh tri$$_$i "apisens stats" 2>/dev/null | sed -n 's/.*last good:\s*\(-\?[0-9.]*\) kg, \([0-9]*\) s ago.*/\1 \2/p' | head -1)
  R=$(timeout 30 ssh $S $H '~/apisens_e4/get_weight.sh; ~/apisens_e4/dash.sh' 2>/dev/null)
  lk=${L% *}; la=${L#* }
  G=$(echo "$R" | head -1); D=$(echo "$R" | grep DASH)
  rh=$(echo "$G" | cut -d' ' -f1); rc=$(echo "$G" | sed -n 's/.*rc=\([0-9]*\).*/\1/p')
  hex=$(echo "$G" | sed -n 's/.*bytes=\[\([^]]*\)\].*/\1/p'); rk=$(echo "$G" | sed -n 's/.*w=\(-\?[0-9.]*\) kg.*/\1/p')
  dw=$(echo "$D" | sed -n 's/.* w=\([^ ]*\).*/\1/p'); da=$(echo "$D" | sed -n 's/.*w_age=\([^ ]*\).*/\1/p')
  dt=$(echo "$D" | sed -n 's/.* t=\([^ ]*\).*/\1/p'); ta=$(echo "$D" | sed -n 's/.*t_age=\([^ ]*\).*/\1/p')
  d=$(python3 -c "print(f'{($rk-$lk)*1000:+.1f}')" 2>/dev/null)
  echo "$C,$i,$tl,$lk,$la,$rh,$rk,$hex,$rc,$d,$dw,$da,$dt,$ta" >> $OUT
  printf "%-10s #%d %s | local %7s kg | CoAPS %8s kg (dif %s g) | dashboard %7s kg (%ss) | T %s C (%ss)\n" "$C" $i "$tl" "$lk" "$rk" "$d" "$dw" "$da" "$dt" "$ta"
done