#!/bin/sh
# Compila, publica a camada e reinicia só a TV modificada. Volta quando a tela HOME já responde.
set -eu
cd "$(dirname "$0")"; sh moderna/build.sh "$@"
docker exec beanjar-lab sh -c 'beanjar stop lg43-moderna --force >/dev/null 2>&1 || beanjar stop lg43-moderna >/dev/null 2>&1 || true; beanjar start lg43-moderna >/dev/null 2>&1; beanjar vnc start lg43-moderna >/dev/null 2>&1 || true
i=0; until beanjar shell lg43-moderna -- pidof appctrl 2>/dev/null | grep -q .; do sleep 1; i=$((i+1)); [ $i -lt 60 ]; done; sleep 12; beanjar list'
