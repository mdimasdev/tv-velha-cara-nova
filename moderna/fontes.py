"""Põe as letras latinas da Inter (OFL) dentro das fontes dos menus da LG, com a largura das originais para nenhum texto
estourar. O resto (coreano, símbolos do controle) continua da LG. uso: fontes.py PASTA_DAS_FONTES_LG PASTA_DE_SAIDA"""
import sys
from fontTools.ttLib import TTFont
from fontTools.varLib.instancer import instantiateVariableFont
from fontTools.pens.ttGlyphPen import TTGlyphPen
from fontTools.pens.recordingPen import DecomposingRecordingPen
from fontTools.pens.transformPen import TransformPen
LATINAS = [*range(0x21, 0x7f), *range(0xa1, 0x180), 0x2013, 0x2014, 0x2018, 0x2019, 0x201c, 0x201d, 0x2022, 0x2026]
AZ = [ord(c) for c in 'abcdefghijklmnopqrstuvwxyz']
def altura(f, c): g = f['glyf'][f.getBestCmap()[c]]; return g.yMax / f['head'].unitsPerEm
for nome, peso in (('LG_Display.ttf', 500), ('LG_Display_Light.ttf', 400)):
    lg = TTFont(f'{sys.argv[1]}/{nome}'); it = instantiateVariableFont(TTFont('arte/InterVariable.ttf'), {'wght': peso, 'opsz': 20})
    cl, ci = lg.getBestCmap(), it.getBestCmap(); gs = it.getGlyphSet(); ul, ui = lg['head'].unitsPerEm, it['head'].unitsPerEm
    larg = lambda f, c: sum(f['hmtx'][c[x]][0] for x in AZ) / f['head'].unitsPerEm
    sy = altura(lg, 72) / altura(it, 72) * ul / ui; sx = larg(lg, cl) / larg(it, ci) * ul / ui
    usados = {}
    for c, g in cl.items(): usados.setdefault(g, set()).add(c)
    n = 0
    for c in LATINAS:
        if c not in cl or c not in ci or not usados[cl[c]] <= set(LATINAS): continue
        rec = DecomposingRecordingPen(gs); gs[ci[c]].draw(rec)   # acentuadas: junta letra e acento num desenho só
        pen = TTGlyphPen(None); rec.replay(TransformPen(pen, (sx, 0, 0, sy, 0, 0))); g = pen.glyph()
        lg['glyf'][cl[c]] = g; g.recalcBounds(lg['glyf']); lg['hmtx'][cl[c]] = (round(it['hmtx'][ci[c]][0] * sx), getattr(g, 'xMin', 0)); n += 1
    for t in ('GPOS', 'GSUB', 'kern', 'hdmx', 'VDMX', 'LTSH', 'fpgm', 'prep', 'cvt ', 'DSIG'):
        if t in lg: del lg[t]
    lg.save(f'{sys.argv[2]}/{nome}'); print(nome, n, 'letras; largura %.2f altura %.2f' % (sx / sy, sy * ui / ul))
