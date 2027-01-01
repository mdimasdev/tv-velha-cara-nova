"""Gera saida/recursos.bin e saida/recursos.h: letras Inter, símbolos, logotipos e fundo, prontos para desenhar."""
import io, subprocess
from PIL import Image, ImageDraw, ImageFilter, ImageFont

dados, h = bytearray(), ["/* gerado por recursos.py */"]
def guardar(b):
    while len(dados) % 4: dados.append(0)
    p = len(dados); dados.extend(b); return p

# Letras: ASCII + Latin-1 (cobre português, espanhol e francês) + pontuação usada na tela
CODIGOS = list(range(32, 127)) + list(range(160, 256)) + [0x2013, 0x2014, 0x2019, 0x2022, 0x2026]
h.append("typedef struct { u32 pos; u8 w, h; int8_t x, y; u16 avanco; } Letra;")
h.append("static const u16 CODIGOS[%d] = {%s};" % (len(CODIGOS), ",".join(map(str, CODIGOS))))
h.append("enum { NLETRAS = %d };" % len(CODIGOS))
FONTES = [("TITULO", 48, 650), ("MEDIA", 20, 600), ("PEQUENA", 15, 560), ("GRANDE", 32, 650), ("SUB", 24, 650), ("MINI", 12, 600)]
h.append("enum { %s };" % ", ".join("F_" + n for n, _, _ in FONTES))
linhas = []
for nome, tam, peso in FONTES:
    f = ImageFont.truetype("arte/InterVariable.ttf", tam)
    f.set_variation_by_axes([min(32, max(14, tam)), peso])
    ls = []
    for c in CODIGOS:
        ch = chr(c); x0, y0, x1, y1 = f.getbbox(ch, anchor="ls"); w, a = x1 - x0, y1 - y0
        if w <= 0 or a <= 0: w = a = x0 = y0 = 0; p = 0
        else:
            im = Image.new("L", (w, a)); ImageDraw.Draw(im).text((-x0, -y0), ch, 255, f, anchor="ls"); p = guardar(im.tobytes())
        ls.append("{%d,%d,%d,%d,%d,%d}" % (p, w, a, x0, y0, round(f.getlength(ch) * 64)))
    linhas.append("{" + ",".join(ls) + "}")
h.append("static const Letra LETRAS[%d][%d] = {%s};" % (len(FONTES), len(CODIGOS), ",\n".join(linhas)))

# Símbolos: só a transparência; a cor é dada na hora
h.append("typedef struct { u32 pos; u16 w, h; } Imagem;")
def simbolo(nome, arq, cx):
    im = arq if isinstance(arq, Image.Image) else Image.open("arte/%s.png" % arq).convert("RGBA").getchannel("A"); im.thumbnail((cx, cx), Image.LANCZOS)
    h.append("static const Imagem S_%s = {%d,%d,%d};" % (nome, guardar(im.tobytes()), *im.size))
for n, a, t in [("CANAIS", "live_tv", 24), ("ENTRADA", "hdmi", 24), ("AJUSTES", "settings", 25), ("TV", "tv", 52), ("HDMI", "hdmi", 52),
                ("IMAGEM", "tv_settings", 25), ("SOM", "speaker", 25), ("REDE", "ethernet", 24), ("ACESSO", "accessibility", 26),
                ("CERTO", "check", 16), ("SETA", "chevron_right", 13), ("USB", "usb", 52), ("MIDIA", "play", 84), ("ORGANIZAR", "apps", 36)]: simbolo(n, a, t)

# Três que o free-my-tv não tem: vídeo composto, componente e grade de programação
def conector(n):
    im = Image.new("L", (n * 160 - 20, 140)); d = ImageDraw.Draw(im)
    for i in range(n): d.ellipse((i * 160, 0, i * 160 + 139, 139), outline=255, width=20); d.ellipse((i * 160 + 46, 46, i * 160 + 93, 93), fill=255)
    return im
simbolo("AV", conector(2), 54); simbolo("COMP", conector(3), 66)
grade = Image.new("L", (400, 340)); d = ImageDraw.Draw(grade)
for y, xs in enumerate([(0, 150, 400), (0, 260, 400), (0, 90, 250, 400)]):
    for a, b in zip(xs, xs[1:]): d.rounded_rectangle((a + (8 if a else 0), y * 120, b - (8 if b < 400 else 1), y * 120 + 99), 24, fill=255 if (y, a) != (1, 0) else 150)
simbolo("GUIA", grade, 92)
cadeado = Image.new("L", (240, 300)); d = ImageDraw.Draw(cadeado)
d.rounded_rectangle((52, 4, 187, 220), 66, outline=255, width=30); d.rounded_rectangle((10, 122, 229, 295), 34, fill=255); d.ellipse((98, 184, 141, 227), fill=0)
simbolo("CADEADO", cadeado, 25)
seta = Image.open("arte/chevron_right.png").convert("RGBA").getchannel("A").transpose(Image.FLIP_LEFT_RIGHT)
simbolo("VOLTAR", seta, 17); simbolo("SETA_E", seta, 13)

# Logotipos já compostos na cor do cartão (168x94, o tamanho com foco), BGRA
def logo(nome, im, largura, cima, baixo):
    fundo = Image.new("RGBA", (168, 94))
    for y in range(94):
        t = y / 93; fundo.paste(tuple(round(a + (b - a) * t) for a, b in zip(cima, baixo)) + (255,), (0, y, 168, y + 1))
    im = im.convert("RGBA"); im = im.crop(im.getbbox()); im = im.resize((largura, round(im.height * largura / im.width)), Image.LANCZOS)
    fundo.alpha_composite(im, ((168 - im.width) // 2, (94 - im.height) // 2))
    r, g, b, a = fundo.split()
    h.append("static const Imagem L_%s = {%d,168,94};" % (nome, guardar(Image.merge("RGBA", (b, g, r, a)).tobytes())))
svg = subprocess.run(["rsvg-convert", "-w", "480", "arte/netflix.svg"], capture_output=True, check=True).stdout
logo("NETFLIX", Image.open(io.BytesIO(svg)), 32, (28, 28, 30), (0, 0, 0))
logo("YOUTUBE", Image.open("arte/youtube.png"), 116, (52, 52, 56), (18, 18, 20))
logo("PRIME", Image.open("arte/prime.png"), 112, (36, 160, 245), (8, 110, 220))

# Fundo: manchas de luz bem borradas, 160x90, ampliado na TV
im = Image.new("RGB", (160, 90), (200, 203, 208)); d = ImageDraw.Draw(im)
for caixa, cor in [((-30, -40, 60, 40), (222, 226, 232)), ((60, -30, 120, 50), (236, 238, 241)), ((110, 10, 190, 80), (186, 192, 201)),
                   ((-20, 50, 50, 120), (184, 189, 198)), ((50, 50, 110, 110), (216, 212, 214)), ((120, 60, 180, 120), (206, 212, 222))]: d.ellipse(caixa, cor)
im = im.filter(ImageFilter.GaussianBlur(16)); r, g, b = im.split()
h.append("static const Imagem FUNDO = {%d,160,90};" % guardar(Image.merge("RGBA", (b, g, r, Image.new("L", im.size, 255))).tobytes()))
open("saida/recursos.bin", "wb").write(dados); open("saida/recursos.h", "w").write("\n".join(h) + "\n")
print("recursos: %d KB" % (len(dados) // 1024))
