#!/bin/sh
# Etapa 4: GET /env/weight por CoAPS (DTLS-PSK, identidad apisens-kit) con la clave del equipo (archivo local ~/apisens/conf/psk).
N=${1:-fd6a:f7a3:45ff:3c65:ac08:dcf0:c656:2513}
T=$(date +%H:%M:%S.%N | cut -c1-12)
P=$(mktemp)
coap-client-openssl -m get -u apisens-kit -k "$(cat ~/apisens/conf/psk)" -B 20 -o "$P" "coaps://[$N]/env/weight" 2>/tmp/coap_err.txt
rc=$?
python3 - "$P" "$T" "$rc" <<'PY'
import sys,struct
b=open(sys.argv[1],"rb").read(); t=sys.argv[2]
hx=b.hex(" ").upper()
if len(b)==8 and b[:4]==bytes.fromhex("A16177FA"):
    print(f"{t} rc={sys.argv[3]} bytes=[{hx}] w={struct.unpack(">f",b[4:])[0]:.4f} kg")
else:
    print(f"{t} rc={sys.argv[3]} bytes=[{hx}] texto={b!r}")
PY
rm -f "$P"
