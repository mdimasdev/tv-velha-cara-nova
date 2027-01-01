#!/bin/sh
# Compila a interface e publica a camada "moderna" que o Beanjar empilha sobre o firmware original.
# uso: build.sh [fonte.c]   (sem argumento: src/casa.c)
set -eu
cd "$(dirname "$0")"
SRC=${1:-src/casa.c}
mkdir -p saida; [ recursos.py -ot saida/recursos.h ] || docker run --rm -u "$(id -u):$(id -g)" -v "$PWD":/w -w /w beanjar-toolchain python3 recursos.py
docker run --rm -u "$(id -u):$(id -g)" -v "$PWD":/w -w /w beanjar-toolchain sh -ec "
arm-linux-gnueabi-gcc -std=gnu11 -O2 -Wall -Wextra -march=armv7-a -mfpu=neon -mfloat-abi=softfp -marm -fPIC -shared \
  -U_TIME_BITS -U_FILE_OFFSET_BITS -fvisibility=hidden -Wl,--gc-sections,-z,defs,-z,max-page-size=4096 -s -o saida/libmoderna.so $SRC -lm
# o firmware tem glibc 2.19: nada mais novo pode entrar
if arm-linux-gnueabi-objdump -T saida/libmoderna.so | grep -oE 'GLIBC_2\.[0-9]+' | sort -Vu | awk -F. '\$2>19{e=1;print} END{exit !e}'; then echo 'símbolo mais novo que a glibc da TV' >&2; exit 1; fi"
T=saida/camada; mkdir -p $T/etc $T/usr/lib $T/usr/share/moderna
cp saida/libmoderna.so $T/usr/lib/; echo /usr/lib/libmoderna.so > $T/etc/ld.so.preload
[ -d saida/recursos ] && cp saida/recursos/* $T/usr/share/moderna/
[ -d extra ] && cp -a extra/. $T/
H=$(cd $T && find . -type f | sort | xargs sha256sum | sha256sum | cut -c1-64)
C=camada/variants/$H; mkdir -p "$C"; cp -a $T/. "$C/"
echo "{\"m2-simplesmart\": \"$H\"}" > camada/selections.json
echo 'description = "Tela inicial moderna para o SimpleSmart (SS1A)"' > camada/layer.toml
ls -la saida/libmoderna.so; echo "camada $H"
