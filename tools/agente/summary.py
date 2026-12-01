import csv, statistics as st
F="/mnt/c/ApiSens/entrega/evidence/F2/2026-11-30_I-02.csv"
rows=list(csv.DictReader(open(F)))
mass=[r for r in rows if r["estado"]=="con_masa"]
zero=[r for r in rows if r["estado"]=="vacia"]
out=F.replace(".csv","_resumen.csv")
worst=0; allerr=[]
with open(out,"w") as f:
    f.write("masa_ref_g,n_colocaciones,peso_promedio_g,error_medio_g,error_abs_medio_g,dispersion_desv_g,error_abs_max_g,error_abs_max_pct,nota\n")
    for m in ["0.546","0.687","0.806"]:
        R=[r for r in mass if r["masa_ref_kg"]==m]
        w=[float(r["kg_media"])*1000 for r in R]; e=[float(r["error_g"]) for r in R]; a=[abs(x) for x in e]
        allerr+=a; worst=max(worst,max(a))
        note="masa de calibracion" if m=="0.806" else ""
        line=[str(round(float(m)*1000)),str(len(R)),f"{st.fmean(w):.1f}",f"{st.fmean(e):+.1f}",f"{st.fmean(a):.1f}",f"{st.stdev(w):.1f}",f"{max(a):.1f}",f"{100*max(a)/(float(m)*1000):.2f}",note]
        f.write(",".join(line)+"\n"); print(line)
    z=[float(r["error_g"]) for r in zero]
    f.write(f"vacio,{len(z)},,{st.fmean(z):+.1f},,,{max(abs(x) for x in z):.1f},,vuelta a cero entre colocaciones\n")
print("zeros:",z)
print(f"peor |error| de 15: {worst:.1f} g; media |error| 15: {st.fmean(allerr):.1f} g")
# error corregido por el cero previo (diagnostico)
seq=[r for r in rows if r["estado"] in("con_masa","vacia")]
corr=[]; prev=None
for r in rows:
    if r["estado"]=="vacia": prev=float(r["kg_media"])
    elif r["estado"]=="con_masa":
        z0 = prev if prev is not None else 0.0
        corr.append((r["masa_ref_kg"], round((float(r["kg_media"])-z0-float(r["masa_ref_kg"]))*1000,1)))
print("error restando el cero previo:",corr)