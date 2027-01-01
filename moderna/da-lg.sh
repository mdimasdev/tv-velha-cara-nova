#!/bin/sh
# Gera, a partir da TV virtual original ligada (lg43), os arquivos que são da LG e por isso não estão no repositório:
# as fontes dos menus com as letras da Inter e três listas com poucas linhas a mais. Não altera a TV.
set -eu
cd "$(dirname "$0")"; D=extra/usr/share/moderna; F=saida/fontes-lg; mkdir -p "$D" "$F"
tv() { docker exec beanjar-lab beanjar shell lg43 -- cat "$1"; }
tem() { grep -q "$2" "$D/$1" || { echo "$1: o firmware não é o 05.00.06 esperado" >&2; exit 1; }; }

# serviços: relatório de falhas desligado e navegador só quando for usado
tv /usr/local/bin/svclist.rc | sed -e '/^svc .*crashmgr$/a disable' -e '/^svc \/mnt\/browser\//a svctype instant' > "$D/svclist.rc"
tem svclist.rc '^disable$'; tem svclist.rc '^svctype instant$'
# países: Brasil no grupo do modelo dos EUA (o arquivo da LG tem fim de linha do Windows)
tv /mnt/addon/contents/cmn_data/country_codes_v2.xml |
  sed '/<group code="US" tv_country="USA">/a \\t\t<country fullname="Brazil"\t\tcode2="BR" code3="BRA" str_name ="IDSTR_COUNTRY_BR"/>\r' > "$D/paises.xml"
tem paises.xml 'code3="BRA"'
# aplicativos da tela inicial no Brasil
tv /mnt/addon/contents/stub/stub_applist_us.xml | sed '/^<list>/a \\t<applist code="BRA">\n\t\t<app alias="netflix" app_id="328815" type="stub"></app>\n\t\t<app alias="youtube" app_id="95384" type="stub"></app>\n\t</applist>' > "$D/apps-us.xml"
tem apps-us.xml 'applist code="BRA"'

for f in LG_Display LG_Display_Light; do tv "/mnt/lg/res/lgfont/$f.ttf" > "$F/$f.ttf"; done
docker run --rm -u "$(id -u):$(id -g)" -v "$PWD":/w -w /w beanjar-toolchain python3 -W ignore fontes.py "$F" "$D"
