# SPDX-License-Identifier: GPL-2.0-or-later
# lg_real.py : o lg_mock do Beanjar, mas com os servidores reais da LG para aplicativos, termos e conteúdo.
# Firmware, diagnóstico remoto, anúncios, ACR, voz, IoT e coleta de uso seguem recusados (classes "refuse" de lg_hosts.py).
import sys
sys.path.insert(0, '/tmp/bj/host/helpers/network')
import lg_hosts, lg_mock
for c in lg_hosts.CLASSES:
    if c['class'] in ('sdp', 'lg', 'content', 'online'): c['mock'] = 'reach'
assert lg_hosts.lookup('snu.lge.com')['mock'] == 'refuse' and lg_hosts.lookup('us.rdx2.lgtvsdp.com')['mock'] == 'refuse'
assert lg_hosts.lookup('us.lgtvsdp.com')['mock'] == 'reach'
lg_mock.main()
