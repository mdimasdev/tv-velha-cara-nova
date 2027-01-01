# SPDX-License-Identifier: GPL-2.0-or-later
# lg_real.py : o lg_mock do Beanjar, mas com os servidores reais da LG para aplicativos, termos e conteúdo.
# Firmware, diagnóstico remoto, anúncios, ACR, voz, IoT e coleta de uso seguem recusados (classes "refuse" de lg_hosts.py).
import sys
sys.path.insert(0, '/tmp/bj/host/helpers/network')
import lg_hosts, lg_mock
for c in lg_hosts.CLASSES:
    if c['class'] in ('sdp', 'lg', 'content', 'online'): c['mock'] = 'reach'
# Dentro dos domínios liberados: grade de programas (IBIS, consulta por canal e região) e SmartShare continuam recusados.
lg_hosts.CLASSES = ({'class': 'ibis', 'mock': 'refuse', 'names': tuple(
    f'*{n}.{d}' for n in ('ibs', 'ibis', 'smartshare') for d in ('lgtvsdp.com', 'lgappstv.com'))},) + lg_hosts.CLASSES
for n in ('ibs.lgtvsdp.com', 'us.ibs.lgtvsdp.com', 'br.ibs.lgappstv.com', 'us.ibis.lgappstv.com', 'br.smartshare.lgtvsdp.com',
          'us.info.lgsmartad.com', 'us.cdpbeacon.lgtvcommon.com'):
    assert lg_hosts.mock_action(n) == 'refuse', n
assert lg_hosts.lookup('snu.lge.com')['mock'] == 'refuse' and lg_hosts.lookup('us.rdx2.lgtvsdp.com')['mock'] == 'refuse'
assert lg_hosts.lookup('us.lgtvsdp.com')['mock'] == 'reach'
lg_mock.main()
