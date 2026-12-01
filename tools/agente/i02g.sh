# uso: i02g.sh <id> <masa_ref_kg> <rep> <estado> <csv>
id=$1; m=$2; rep=$3; est=$4; out=$5
resp=$(bash /mnt/c/ApiSens/tools/agente/send.sh $id "apisens stats" "apisens stats" "apisens stats" "apisens stats" "apisens stats")
printf '%s\n' "$resp" > /tmp/apisens_q/$id.log
python3 - "$m" "$rep" "$est" "$out" /tmp/apisens_q/$id.log <<'PY'
import sys,re,statistics,datetime,os
m,rep,est,out,log=float(sys.argv[1]),int(sys.argv[2]),sys.argv[3],sys.argv[4],sys.argv[5]
txt=open(log).read()
kgs=[float(a) for a,b in re.findall(r"last good:\s+(-?[\d.]+) kg, (\d+) s ago",txt) if int(b)<=5]
raws=[float(a) for a in re.findall(r"last raw:\s+(-?[\d.]+) uV",txt)]
ref=m if est=="con_masa" else 0.0
mean=statistics.fmean(kgs) if kgs else None
sd=statistics.stdev(kgs) if len(kgs)>1 else None
err=(mean-ref)*1000 if mean is not None else None
new=not os.path.exists(out)
with open(out,"a") as f:
    if new: f.write("hora_pc,masa_ref_kg,repeticion,estado,n_muestras,kg_media,kg_desv,raw_media_uV,error_g,error_abs_g,lecturas_kg\n")
    f.write(",".join([datetime.datetime.now().strftime("%H:%M:%S"),str(m),str(rep),est,str(len(kgs)),
      f"{mean:.4f}" if mean is not None else "",f"{sd:.4f}" if sd is not None else "",
      f"{statistics.fmean(raws):.1f}" if raws else "",f"{err:+.1f}" if err is not None else "",
      f"{abs(err):.1f}" if err is not None else ""," ".join(f"{k:.3f}" for k in kgs)])+"\n")
print(f"{est} ref={m} rep={rep}: n={len(kgs)} media={mean} kg sd={sd} error_g={err} lecturas={kgs}")
PY