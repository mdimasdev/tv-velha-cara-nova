/* Desenho por software direto no pixmap da janela: 1280x720, BGRA. Tudo respeita o recorte `R`. */
#include <math.h>
#include "release.h"
#include "../saida/recursos.h"
enum { LARG = 1280, ALT = 720, FUNDO_W = 160, FUNDO_H = 90 };
typedef struct { int x0, y0, x1, y1; } Ret;
static u32 *tela;
static Ret R;
__asm__(".section .rodata\n.balign 4\nrecursos: .incbin \"saida/recursos.bin\"\n.text");
extern const u8 recursos[] __attribute__((visibility("hidden")));

static inline int mn(int a, int b) { return a < b ? a : b; }
static inline int mx(int a, int b) { return a > b ? a : b; }
static Ret cruzar(Ret a, Ret b) { return (Ret){ mx(a.x0, b.x0), mx(a.y0, b.y0), mn(a.x1, b.x1), mn(a.y1, b.y1) }; }
static Ret unir(Ret a, Ret b) { return (Ret){ mn(a.x0, b.x0), mn(a.y0, b.y0), mx(a.x1, b.x1), mx(a.y1, b.y1) }; }
static Ret crescer(Ret a, int n) { return (Ret){ a.x0 - n, a.y0 - n, a.x1 + n, a.y1 + n }; }

/* mistura cor (0xRRGGBB) sobre o pixel com opacidade a (0..255) */
static inline u32 misturar(u32 d, u32 c, u32 a) {
    u32 i = 255 - a, rb = (d & 0xff00ff) * i + (c & 0xff00ff) * a + 0x800080, g = ((d >> 8) & 0xff) * i + ((c >> 8) & 0xff) * a + 0x80;
    return 0xff000000u | (((rb + ((rb >> 8) & 0xff00ff)) >> 8) & 0xff00ff) | ((g + (g >> 8)) & 0xff00);
}
static u32 entre(u32 a, u32 b, int t, int n) { return n > 0 ? misturar(a, b, t * 255 / n) & 0xffffff : a; }

static void fundo(void) {
    const u32 *f = (const u32 *)(recursos + FUNDO.pos);
    static const u32 grao[4] = { 0x0000, 0x8000, 0xc000, 0x4000 };     /* tira os degraus do degradê */
    enum { PASSO = (FUNDO_W - 1) * 65536 / LARG };
    for (int y = R.y0; y < R.y1; y++) {
        int fy = y * (FUNDO_H - 1) * 256 / ALT, ty = fy & 255; const u32 *l = f + (fy >> 8) * FUNDO_W;
        int v[FUNDO_W][3];
        for (int i = 0; i < FUNDO_W; i++) for (int k = 0; k < 3; k++) v[i][k] = (l[i] >> 8 * k & 255) * (256 - ty) + (l[i + FUNDO_W] >> 8 * k & 255) * ty;
        u32 *d = tela + y * LARG; const u32 *g = grao + (y & 1) * 2;
        for (int x = R.x0; x < R.x1;) {
            int fx = x * PASSO, i = fx >> 16, t = (fx & 0xffff) >> 8, n = mn(R.x1, x + ((0x10000 - (fx & 0xffff)) + PASSO - 1) / PASSO);
            int c[3], p[3];
            for (int k = 0; k < 3; k++) { int q = v[i + 1][k] - v[i][k]; c[k] = v[i][k] * 256 + q * t; p[k] = q * PASSO / 256; }
            for (; x < n; x++) {
                u32 o = g[x & 1];
                d[x] = 0xff000000u | ((c[2] + o) & 0xff0000) | ((c[1] + o) >> 8 & 0xff00) | (c[0] + o) >> 16;
                c[0] += p[0]; c[1] += p[1]; c[2] += p[2];
            }
        }
    }
}

static inline float limitar(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }
static void vao(u32 *d, int n, u32 c, u32 a) {                          /* trecho de uma cor só */
    if (a == 255) { for (int i = 0; i < n; i++) d[i] = 0xff000000u | c; return; }
    if (a) for (int i = 0; i < n; i++) d[i] = misturar(d[i], c, a);
}

/* Todo retângulo arredondado passa por aqui. `alfa` diz a opacidade pela distância à borda, em 1/16 de pixel:
 * alfa[0] vale para 8 px ou mais para dentro; a tabela vai até `fora` px do lado de fora. */
enum { DENTRO = 8, FORA_MAX = 32 };
typedef u8 Alfa[(DENTRO + FORA_MAX) * 16];
static void forma(Ret r, int raio, int fora, const u8 *alfa, u32 c0, u32 c1) {
    Ret k = cruzar(crescer(r, fora), R); int lim = (DENTRO + fora) * 16 - 1, e0 = r.x0 + raio, e1 = r.x1 - raio;
    for (int y = k.y0; y < k.y1; y++) {
        u32 *d = tela + y * LARG, c = entre(c0, c1, mx(0, mn(y, r.y1 - 1) - r.y0), r.y1 - r.y0 - 1);
        float qy = mx(r.y0 + raio - y, y + 1 - (r.y1 - raio)) - .5f;     /* > 0: linha que passa pelos cantos */
        for (int x = k.x0; x < k.x1; x++) {
            if (x >= e0 && x < e1) {
                int i = qy > 0 ? (qy - raio + DENTRO) * 16 : 0, n = mn(k.x1, e1);
                vao(d + x, n - x, c, i > lim ? 0 : alfa[mx(i, 0)]); x = n - 1; continue;
            }
            float qx = (x < e0 ? e0 - x : x + 1 - e1) - .5f, q = (qy > 0 ? sqrtf(qx * qx + qy * qy) : qx) - raio + DENTRO;
            int i = q * 16; if (i > lim) continue;
            u32 a = alfa[mx(i, 0)]; if (a) d[x] = a == 255 ? 0xff000000u | c : misturar(d[x], c, a);
        }
    }
}
#define TABELA(fora, expr) Alfa t; for (int i = 0; i < (DENTRO + (fora)) * 16; i++) { float d = (i + .5f) / 16 - DENTRO; t[i] = (expr); }
/* caixa em degradê vertical c0→c1 */
static void caixa(Ret r, int raio, u32 c0, u32 c1, int a) { TABELA(1, a * limitar(.5f - d)) forma(r, raio, 1, t, c0, c1); }
static void borda(Ret r, int raio, float esp, u32 c, int a) { TABELA(1, a * limitar(.5f - d) * limitar(d + esp + .5f)) forma(r, raio, 1, t, c, c); }
/* sombra suave, deslocada dy para baixo; oca = nada por dentro, para caixas translúcidas */
static void sombra(Ret r, int raio, int larg, int dy, int a, int oca) {
    TABELA(larg, (oca && d < 0 ? 0 : a * limitar(.5f - d / (2.f * larg)) * limitar(.5f - d / (2.f * larg))))
    forma((Ret){ r.x0, r.y0 + dy, r.x1, r.y1 + dy }, raio, larg, t, 0x10141c, 0x10141c);
}
static void mascara(const u8 *p, int w, int h, int x, int y, u32 c, int a) {
    Ret k = cruzar((Ret){ x, y, x + w, y + h }, R);
    for (int j = k.y0; j < k.y1; j++) for (int i = k.x0; i < k.x1; i++) {
        u32 o = p[(j - y) * w + i - x] * a / 255;
        if (o) tela[j * LARG + i] = misturar(tela[j * LARG + i], c, o);
    }
}
static void simbolo(const Imagem *s, int cx, int cy, u32 c, int a) { mascara(recursos + s->pos, s->w, s->h, cx - s->w / 2, cy - s->h / 2, c, a); }

/* imagem opaca esticada para r, com cantos arredondados */
static void figura(const Imagem *s, Ret r, int raio) {
    const u32 *f = (const u32 *)(recursos + s->pos); Ret k = cruzar(r, R); int w = r.x1 - r.x0, h = r.y1 - r.y0;
    for (int y = k.y0; y < k.y1; y++) {
        int fy = (y - r.y0) * (s->h - 1) * 256 / h, ty = fy & 255; const u32 *l = f + (fy >> 8) * s->w;
        for (int x = k.x0; x < k.x1; x++) {
            int fx = (x - r.x0) * (s->w - 1) * 256 / w; const u32 *p = l + (fx >> 8);
            u32 c = misturar(misturar(p[0], p[1], fx & 255), misturar(p[s->w], p[s->w + 1], fx & 255), ty);
            int o = 255, dx = mx(r.x0 + raio - x, x + 1 - r.x1 + raio), dy = mx(r.y0 + raio - y, y + 1 - r.y1 + raio);
            if (dx > 0 && dy > 0) o = 255 * limitar(raio + .5f - sqrtf((dx - .5f) * (dx - .5f) + (dy - .5f) * (dy - .5f)));
            if (o) tela[y * LARG + x] = misturar(tela[y * LARG + x], c, o);
        }
    }
}

static const Letra *letra(int f, u16 c) {
    for (int a = 0, b = NLETRAS - 1; a <= b;) { int m = (a + b) / 2; if (CODIGOS[m] == c) return &LETRAS[f][m]; if (CODIGOS[m] < c) a = m + 1; else b = m - 1; }
    return &LETRAS[f]['?' - 32];   /* shortcut: só letras latinas; ampliar CODIGOS em recursos.py se surgir app com outro alfabeto */
}
static int largura(int f, const u16 *t) { int w = 0; for (; *t; t++) w += letra(f, *t)->avanco; return (w + 63) >> 6; }
/* y é a linha de base; maximo > 0 corta com reticências; ancora 0 esquerda, 1 centro, 2 direita */
static void texto(int f, const u16 *t, int x, int y, int maximo, int ancora, u32 c, int a) {
    u16 b[96]; int w = largura(f, t);
    if (maximo && w > maximo) {
        int n = 0, s = letra(f, 0x2026)->avanco;
        while (t[n] && n < 94 && (s + letra(f, t[n])->avanco) >> 6 <= maximo) { s += letra(f, t[n])->avanco; b[n] = t[n]; n++; }
        while (n && b[n - 1] == ' ') n--;
        b[n] = 0x2026; b[n + 1] = 0; t = b; w = largura(f, t);
    }
    int q = (x - (ancora == 1 ? w / 2 : ancora == 2 ? w : 0)) * 64;
    for (; *t; t++) { const Letra *l = letra(f, *t); mascara(recursos + l->pos, l->w, l->h, ((q + 32) >> 6) + l->x, y + l->y, c, a); q += l->avanco; }
}
