#!/bin/sh
# Troca a aparência da TV modificada (lg43-moderna) e reinicia só ela (~35 s). A TV original (lg43) nunca é tocada.
# uso: interface.sh moderna | original
set -eu
case "${1:-}" in moderna) C='["moderna", "normal", "gl"]';; original) C='["normal", "gl"]';; *) echo "uso: $0 moderna|original" >&2; exit 1;; esac
F="$(dirname "$0")/beanjar-vms/vms/lg43-moderna/vm.toml"
docker exec beanjar-lab beanjar stop lg43-moderna >/dev/null 2>&1 || true
sed -i "/^\[layers\]/,/^\[[a-z]/s/^enabled *=.*/enabled = $C/" "$F"; grep -qF "enabled = $C" "$F"
docker exec beanjar-lab sh -ec 'V=lg43-moderna; beanjar start $V >/dev/null 2>&1; beanjar vnc start $V >/dev/null 2>&1
i=0; until beanjar shell $V -- pidof appctrl 2>/dev/null | grep -q .; do sleep 1; i=$((i+1)); [ $i -lt 60 ]; done; sleep 12'
echo "lg43-moderna ligada com a interface $1"
