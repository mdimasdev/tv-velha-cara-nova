#!/bin/sh
# Sobe o Beanjar com as duas TVs virtuais: lg43 (original) e lg43-moderna (modificada).
set -eu
cd "$(dirname "$0")"
docker rm -f beanjar-lab >/dev/null 2>&1 || true
docker run -d --name beanjar-lab --init --network host --memory 6g --device /dev/dri/renderD128 \
  --group-add "$(stat -c %g /dev/dri/renderD128)" \
  -v "$PWD/beanjar-vms":/home/tv/.local/share/beanjar \
  -v "$PWD/moderna/camada":/usr/share/beanjar/guest/layers/moderna:ro \
  beanjar-lab beanjar-web serve --hosts local >/dev/null
sleep 2
docker logs beanjar-lab 2>&1 | grep token | tail -1
