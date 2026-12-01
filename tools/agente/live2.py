"""Monitor en vivo + puerta de comandos. El agente deja comandos en CMD (una linea por comando);
este proceso los envia al nodo, los muestra y escribe la respuesta en RESP."""
import serial, time, sys, re, collections, datetime, os
P, out = sys.argv[1], sys.argv[2]
Q = "/tmp/apisens_q"; os.makedirs(Q, exist_ok=True)
ANSI = re.compile(r"\x1b\[[0-9;]*[A-Za-z]")
s = serial.Serial(P, 115200, timeout=0.2)
time.sleep(0.3); s.read(65536)
win = collections.deque(maxlen=20)
def read_for(t):
    end, b = time.time()+t, b""
    while time.time()<end: b += s.read(4096)
    return ANSI.sub("", b.decode(errors="replace"))
print("ApiSens F2 - lectura en vivo de 'apisens raw' (media de 20 muestras, uV)")
print("Los comandos que envia Claude aparecen marcados con >>>. No cierres esta ventana.\n")
print("hora      raw_uV   media_ult20   desv_ult20")
with open(out, "a", buffering=1) as f:
    while True:
        for name in sorted(os.listdir(Q)):
            if not name.endswith(".cmd"): continue
            path = os.path.join(Q, name)
            cmds = open(path).read().splitlines(); os.remove(path)
            resp = ""
            for c in cmds:
                if not c.strip(): continue
                print(f"\n>>> {c}", flush=True)
                s.reset_input_buffer(); s.write(c.encode()+b"\r\n")
                r = read_for(2.5); print(r.strip(), "\n", flush=True); resp += f">>> {c}\n{r}\n"
            open(path[:-4]+".resp.tmp","w").write(resp); os.rename(path[:-4]+".resp.tmp", path[:-4]+".resp")
        s.write(b"apisens raw\r\n"); buf=b""; end=time.time()+6; v=None
        while time.time()<end:
            buf += s.read(4096)
            m = re.search(rb"raw: (-?\d+(?:\.\d+)?) uV \(mean", buf)
            if m: v=float(m.group(1)); break
            if b"failed" in buf: break
        now = datetime.datetime.now()
        if v is None: print(now.strftime("%H:%M:%S"), "  (sin lectura)", flush=True); continue
        win.append(v); mu=sum(win)/len(win); sd=(sum((x-mu)**2 for x in win)/len(win))**0.5
        print(f"{now:%H:%M:%S}  {v:8.1f}   {mu:9.1f}     {sd:6.2f}", flush=True)
        f.write(f"{now:%Y-%m-%dT%H:%M:%S},en_vivo,,{v}\n")