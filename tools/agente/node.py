"""Comando del nodo o medicion de una colocacion I-02 (no interactivo).
uso: node.py PORT cmd "apisens stats" ...
     node.py PORT i02 <masa_ref_kg> <rep> <estado> <csv> [muestras=5]
"""
import serial, time, sys, re, statistics, datetime, os
ANSI = re.compile(r"\x1b\[[0-9;]*[A-Za-z]")
GOOD = re.compile(r"last good:\s+(-?[\d.]+) kg, (\d+) s ago")
RAW = re.compile(r"last raw:\s+(-?[\d.]+|nan) uV", re.I)
P, mode = sys.argv[1], sys.argv[2]
s = serial.Serial(P, 115200, timeout=0.2)
def read_for(t):
    end, b = time.time()+t, b""
    while time.time() < end: b += s.read(4096)
    return ANSI.sub("", b.decode(errors="replace"))
read_for(0.5); s.write(b"\r\n"); read_for(0.5)
if mode == "cmd":
    for c in sys.argv[3:]:
        s.write(c.encode()+b"\r\n"); print(read_for(2.5), end="")
    sys.exit()
m, rep, estado, out = float(sys.argv[3]), int(sys.argv[4]), sys.argv[5], sys.argv[6]
n = int(sys.argv[7]) if len(sys.argv) > 7 else 5
kgs, raws = [], []
for i in range(n):
    s.reset_input_buffer(); s.write(b"apisens stats\r\n"); txt = read_for(1.2)
    g, r = GOOD.search(txt), RAW.search(txt)
    if g and int(g.group(2)) <= 5: kgs.append(float(g.group(1)))
    if r and r.group(1).lower() != "nan": raws.append(float(r.group(1)))
ref = m if estado == "con_masa" else 0.0
mean = statistics.fmean(kgs) if kgs else None
sd = statistics.stdev(kgs) if len(kgs) > 1 else None
new = not os.path.exists(out)
with open(out, "a") as f:
    if new: f.write("hora_pc,masa_ref_kg,repeticion,estado,n_muestras,kg_media,kg_desv,raw_media_uV,error_g,error_abs_g,lecturas_kg\n")
    err = (mean-ref)*1000 if mean is not None else None
    f.write(",".join([datetime.datetime.now().strftime("%H:%M:%S"), str(m), str(rep), estado, str(len(kgs)),
        f"{mean:.4f}" if mean is not None else "", f"{sd:.4f}" if sd is not None else "",
        f"{statistics.fmean(raws):.1f}" if raws else "", f"{err:+.1f}" if err is not None else "",
        f"{abs(err):.1f}" if err is not None else "", " ".join(f"{k:.4f}" for k in kgs)])+"\n")
print(f"{estado} m_ref={m} rep={rep}: n={len(kgs)} media={mean} kg sd={sd} error_g={err} lecturas={kgs}")