# SPDX-License-Identifier: GPL-2.0-or-later
# rede.py : liga a TV modificada à internet pela rede de usuário do Beanjar (só o essencial de usernet.run).
# Serviços da LG simulados; rede da casa, este PC e endereços da LG recusados. Fica rodando; ao sair, o cabo cai.
import sys,os,re,json,socket,tempfile,subprocess,signal,time
sys.path[:0]=['/tmp/bj/host/core']; os.environ.update(VM_ADDRESS='127.0.1.2',NET_LAN_ACCESS='off',NET_LG_SERVICES='mock')
from beanjar.network import usernet,netns
H='/tmp/bj/host/helpers/network'; sys.path.insert(0,H); import lg_hosts
def qmp():                          # o soquete de controle do emulador da TV modificada (nunca o da original)
    for p in filter(str.isdigit,os.listdir('/proc')):
        try: a=open(f'/proc/{p}/cmdline').read().split('\0')
        except OSError: continue
        if 'qemu-system' in a[0] and any('/lg43-moderna/' in x for x in a):
            return next(m[1] for x in a if (m:=re.match(r'unix:(.*/beanjar-[^,]*/qmp\.sock),',x)))
    sys.exit('a TV modificada está desligada')
def comandos(*L):
    global f
    s=socket.socket(socket.AF_UNIX); s.settimeout(10); s.connect(qmp()); f=s.makefile('rw'); f.readline(); c('qmp_capabilities'); r=[c(x,**a) for x,a in L]; f.close(); s.close(); return r
def solta(): comandos(('set_link',dict(name='net0',up=False)),('netdev_del',dict(id='porta1')),('netdev_del',dict(id='rot0')))
d=tempfile.mkdtemp(prefix='rede-'); [os.makedirs(d+'/'+x,mode=0o700) for x in (usernet.SERVICES,usernet.LG_MOCK)]; P=[]
def c(x,**a):
    f.write(json.dumps({'execute':x,'arguments':a})+'\n'); f.flush()
    while 1:
        r=json.loads(f.readline())
        if 'event' not in r: return r
def fim(*_): raise SystemExit
signal.signal(signal.SIGTERM,fim)
if sys.argv[1:]==['desliga']: solta(); sys.exit()
try:
    P.append(usernet._start([sys.executable,'/tmp/lg_real.py' if sys.argv[1:]==['lg'] else H+'/lg_mock.py','--listen',usernet.SERVICE,'--unix',d+'/'+usernet.LG_MOCK],dict(os.environ),d+'/mock.log','mock'))
    a=usernet.argv(os.environ,'/tmp/beanjar-slirp',d,lg_hosts.refused_addresses()); print(' '.join(a),flush=True)
    P.append(usernet._start(a,dict(os.environ),d+'/slirp.log','slirp'))
    solta(); r=comandos(('netdev_add',dict(type='stream',id='rot0',server=False,addr={'type':'unix','path':d+'/net.sock'})),('netdev_add',dict(type='hubport',id='porta1',hubid=0,netdev='rot0')),('set_link',dict(name='net0',up=True)))
    print('ERRO '+str(r) if any('error' in x for x in r) else 'internet ligada só na TV modificada'+(' (servidores reais da LG)' if sys.argv[1:]==['lg'] else ''),flush=True)
    while all(p.poll() is None for p in P): time.sleep(1)
finally:
    usernet._kill(P)
    try: solta()
    except (OSError,SystemExit): pass
