#!/bin/sh
# Internet só na TV modificada: ./internet.sh liga | liga lg | desliga. Cai sozinha quando a TV reinicia.
# Rede da casa, este PC e coleta de dados da LG ficam bloqueados; os serviços da LG são simulados.
# Com "lg", aplicativos, termos e loja usam os servidores reais da LG; firmware, anúncios e coleta seguem bloqueados.
set -eu
cd "$(dirname "$0")"; L=beanjar-lab
docker exec $L sh -c '[ ! -f /tmp/rede.pid ] || kill "$(cat /tmp/rede.pid)" 2>/dev/null || true; rm -f /tmp/rede.pid; sleep 1'
case "${1:-}" in
desliga) docker exec $L python3 /tmp/rede.py desliga 2>/dev/null || true; echo "internet desligada";;
liga)
    docker exec $L mkdir -p /tmp/bj/host; for x in core helpers; do docker cp -q beanjar/host/$x $L:/tmp/bj/host/; done
    docker cp -q rede/rede.py $L:/tmp/rede.py; docker cp -q rede/lg_real.py $L:/tmp/lg_real.py; docker cp -q rede/beanjar-slirp $L:/tmp/beanjar-slirp
    docker exec -d $L sh -c 'echo $$ > /tmp/rede.pid; exec python3 /tmp/rede.py $0 > /tmp/rede.log 2>&1' "$([ "${2:-}" != lg ] || echo lg)"
    sleep 5; docker exec $L tail -n 1 /tmp/rede.log;;
*) echo "uso: ./internet.sh liga [lg] | desliga"; exit 2;;
esac
