import serial, time, sys, os
P=sys.argv[1]
t0=time.time(); buf=b""
while time.time()-t0<15:
    try:
        s=serial.Serial(P,115200,timeout=0.2)
    except Exception:
        time.sleep(0.05); continue
    end=time.time()+8
    while time.time()<end:
        buf+=s.read(4096)
    s.write(b"\r\napisens stats\r\n"); time.sleep(1.5); buf+=s.read(8192)
    break
sys.stdout.write(buf.decode(errors="replace"))