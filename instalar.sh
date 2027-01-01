#!/bin/sh
# Monta as duas TVs virtuais a partir do firmware da sua LG (05.00.06) e liga a interface nova numa delas.
# uso: ./instalar.sh CAMINHO/DO/FIRMWARE.epk     Precisa de Linux x86-64, Docker, git e /dev/dri/renderD128.
# Pode rodar de novo: o que já existe é mantido.
set -eu
[ -f "${1:-}" ] || { echo "uso: $0 FIRMWARE.epk" >&2; exit 2; }
E=$(realpath "$1"); cd "$(dirname "$0")"
for c in docker git; do command -v $c >/dev/null || { echo "falta instalar: $c" >&2; exit 1; }; done
BEANJAR=c293a60c41660538299aad370244ef22fae946eb

echo "1/6 emulador e compilador (a primeira vez demora)"
docker build -q -t beanjar-lab beanjar-docker; docker build -q -t beanjar-toolchain beanjar-toolchain
echo "2/6 programa de rede"
[ -d beanjar ] || { git clone -q https://github.com/webosbrew/beanjar.git beanjar; git -C beanjar checkout -q $BEANJAR; }
[ -x rede/beanjar-slirp ] || docker run --rm -u "$(id -u):$(id -g)" -v "$PWD":/w -w /w beanjar-toolchain sh -c \
  'gcc -O2 -Wall -o rede/beanjar-slirp beanjar/host/helpers/network/slirp.c $(pkg-config --cflags --libs slirp)'
echo "3/6 TV original"
mkdir -p beanjar-vms moderna/camada; sh iniciar-laboratorio.sh
tem() { docker exec beanjar-lab beanjar list | grep -q "^$1 "; }
if ! tem lg43; then
  docker cp -q "$E" beanjar-lab:/tmp/firmware.epk
  docker exec beanjar-lab beanjar create lg43 --firmware /tmp/firmware.epk --link off --audio none
fi
tem lg43-moderna || docker exec beanjar-lab beanjar clone lg43 lg43-moderna
echo "4/6 arquivos da LG"
docker exec beanjar-lab sh -ec 'beanjar start lg43 >/dev/null 2>&1; i=0; until beanjar shell lg43 -- pidof appctrl 2>/dev/null | grep -q .; do sleep 1; i=$((i+1)); [ $i -lt 90 ]; done'
sh moderna/da-lg.sh
echo "5/6 interface"
sh moderna/build.sh
echo "6/6 TV modificada"
./interface.sh moderna
echo "Pronto. Abra o endereço acima (o que tem \"token\") no navegador. Internet na TV: ./internet.sh liga lg"
