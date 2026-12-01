import serial, time, sys, re, statistics
P, label, n, out = sys.argv[1], sys.argv[2], int(sys.argv[3]), sys.argv[4]
s = serial.Serial(P, 115200, timeout=0.2)
time.sleep(0.3); s.read(65536)
vals = []
with open(out, "a") as f:
    for i in range(n):
        s.write(b"apisens raw\r\n")
        buf = b""; end = time.time() + 6
        while time.time() < end:
            buf += s.read(4096)
            m = re.search(rb"raw: (-?\d+(?:\.\d+)?) uV \(mean", buf)
            if m or b"failed" in buf: break
        txt = buf.decode(errors="replace")
        m = re.search(r"raw: (-?\d+(?:\.\d+)?) uV \(mean", txt)
        v = float(m.group(1)) if m else None
        ts = time.strftime("%Y-%m-%dT%H:%M:%S")
        f.write(f"{ts},{label},{i+1},{'' if v is None else v}\n")
        print(f"{label} #{i+1}: {v}")
        if v is not None: vals.append(v)
if vals:
    print(f"RESUMEN {label}: n={len(vals)} media={statistics.mean(vals):.2f} uV  sd={statistics.pstdev(vals):.2f}  min={min(vals):.2f}  max={max(vals):.2f}  rango={max(vals)-min(vals):.2f}")