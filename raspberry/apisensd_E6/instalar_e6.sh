#!/bin/sh
# Instala la calibracion de la bascula (E6) en el apisensd del sistema. Uso: sudo sh ~/apisens_e6/instalar_e6.sh
# Respaldo: /usr/local/sbin/apisensd.antes_E6 y /usr/share/apisens/web.antes_E6
# Revertir: sudo sh ~/apisens_e6/instalar_e6.sh revertir
set -e
SRC=/home/bernando/apisens_e6/linux
if [ "$(id -u)" != 0 ]; then echo "Ejecute con sudo"; exit 1; fi
for p in $(pgrep -f "linux/build/apisensd -c"); do kill $p; done   # copias de prueba (8081)
if [ "$1" = revertir ]; then
  install -m 755 /usr/local/sbin/apisensd.antes_E6 /usr/local/sbin/apisensd
  rm -rf /usr/share/apisens/web && cp -a /usr/share/apisens/web.antes_E6 /usr/share/apisens/web
  systemctl restart apisensd; echo "Revertido a la version anterior"; exit 0
fi
[ -e /usr/local/sbin/apisensd.antes_E6 ] || cp -a /usr/local/sbin/apisensd /usr/local/sbin/apisensd.antes_E6
[ -e /usr/share/apisens/web.antes_E6 ] || cp -a /usr/share/apisens/web /usr/share/apisens/web.antes_E6
install -m 755 $SRC/build/apisensd /usr/local/sbin/apisensd
install -m 644 $SRC/web/index.html $SRC/web/app.js $SRC/web/style.css /usr/share/apisens/web/
systemctl restart apisensd
sleep 3
systemctl is-active apisensd
curl -s -m 3 http://127.0.0.1:8080/api/tare | head -c 200; echo
echo "Instalado. Respaldo en /usr/local/sbin/apisensd.antes_E6 y /usr/share/apisens/web.antes_E6"