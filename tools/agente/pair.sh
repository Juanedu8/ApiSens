# uso: pair.sh <condicion> <n>
C=$1; N=${2:-5}
H=${RPI:?"define RPI=<usuario-rpi>@<ip-rpi>"}
S="-i $HOME/.ssh/apisens_rpi_ed25519 -o BatchMode=yes -o ControlMaster=auto -o ControlPath=/tmp/ssh_apisens_%r@%h -o ControlPersist=120"
P=/dev/serial/by-id/usb-Espressif_USB_JTAG_serial_debug_unit_F0:F5:BD:0E:E3:08-if00
OUT=/mnt/c/ApiSens/entrega/evidence/F2/2026-12-01_E4_local_vs_remoto.csv
[ -f $OUT ] || echo "condicion,i,hora_local_pc,peso_local_kg,edad_local_s,hora_remota_pc,hora_rpi,peso_remoto_kg,cbor_hex,rc,diferencia_g" > $OUT
source ~/zephyrproject/.venv/bin/activate
for i in $(seq 1 $N); do
  tl=$(date +%H:%M:%S.%3N)
  L=$(timeout 30 bash /mnt/c/ApiSens/tools/agente/send.sh pair$$_$i "apisens stats" 2>/dev/null | sed -n 's/.*last good:\s*\(-\?[0-9.]*\) kg, \([0-9]*\) s ago.*/\1 \2/p' | head -1)
  tr=$(date +%H:%M:%S.%3N)
  R=$(timeout 30 ssh $S $H '~/apisens_e4/get_weight.sh' 2>/dev/null)
  lk=${L% *}; la=${L#* }
  rh=$(echo "$R" | cut -d' ' -f1); rc=$(echo "$R" | sed -n 's/.*rc=\([0-9]*\).*/\1/p')
  hex=$(echo "$R" | sed -n 's/.*bytes=\[\([^]]*\)\].*/\1/p'); rk=$(echo "$R" | sed -n 's/.*w=\(-\?[0-9.]*\) kg.*/\1/p')
  d=$(python3 -c "print(f'{($rk-$lk)*1000:+.1f}')" 2>/dev/null)
  echo "$C,$i,$tl,$lk,$la,$tr,$rh,$rk,$hex,$rc,$d" >> $OUT
  printf "%-12s #%d  local %s  %s kg (edad %ss) | remoto %s (RPi %s) %s kg  rc=%s  dif %s g\n" "$C" $i "$tl" "$lk" "$la" "$tr" "$rh" "$rk" "$rc" "$d"
done