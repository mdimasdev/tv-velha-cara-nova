/* Tela inicial moderna para o SimpleSmart. Carregada em todo processo por /etc/ld.so.preload, só age no RELEASE:
 * troca o tratador da janela HOME da LG por este. Lista de apps, abertura de apps, entradas e textos continuam
 * sendo os da LG; aqui só muda o desenho e a navegação. */
#include "desenho.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/mount.h>

enum { APP_ENTRADAS = 70028, APP_AJUSTES = 70029, APP_GUIA = 70031, APP_CANAIS = 70086, APP_MIDIA = 320012,
       APP_NETFLIX = 328815, APP_YOUTUBE = 95384, APP_AMAZON = 328693 };
enum { T_RELOGIO = 40 };
enum { TINTA = 0x1c1c1e, CINZA = 0x55585e, BRANCO = 0xffffff };
enum { BOTOES, CARTOES, APPS, LINHAS };
enum { MAXAPPS = 64, MAXENT = 6, VISIVEIS = 7 };

static int (*original)(u32, Estado *, u32, u32 *);
static int modoLG;                     /* janela aberta com a tela da própria LG, para organizar os apps */
static int linha = APPS, col[LINHAS], primeiro, napps, nent, ncol[LINHAS], pronto;
static int apps[MAXAPPS];              /* posição na lista da LG; -1 = Organizar */
static u8 entradas[MAXENT];

static void gravar(u32 end, const u32 *v, int n) {
    mprotect((void *)(end & ~4095u), 8192, PROT_READ | PROT_WRITE | PROT_EXEC);
    memcpy((void *)end, v, n * 4);
    __builtin___clear_cache((char *)end, (char *)end + n * 4);
}
/* troca uma função da LG pela nossa; devolve a original (2 primeiras instruções + salto para o resto) */
static void *desviar(u32 end, void *nossa, u32 *t) {
    u32 *h = (u32 *)end, salto[2] = { 0xe51ff004, (u32)nossa };
    t[0] = h[0]; t[1] = h[1]; t[2] = 0xe51ff004; t[3] = end + 8;
    __builtin___clear_cache((char *)t, (char *)(t + 4)); gravar(end, salto, 2); return t;
}
/* janela inteira (nossa) ou a faixa de 307 linhas embaixo (LG) */
static void janela(int lg) {
    u32 pai = 0xe3a00000, alt = 0xe3006000 | (lg ? 307 : ALT);
    static u32 paiLG; if (!paiLG) paiLG = *(u32 *)A_CREATE_PAI;
    if (lg) pai = paiLG;
    gravar(A_CREATE_PAI, &pai, 1); gravar(A_CREATE_ALTURA, &alt, 1); modoLG = lg;
}

static void medir(const char *o, struct timespec *t0) {
    struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t);
    if (o && !access("/tmp/moderna.medir", F_OK)) {
        FILE *f = fopen("/tmp/moderna.medir", "a");
        if (f) { fprintf(f, "%s %.1f ms\n", o, (t.tv_sec - t0->tv_sec) * 1e3 + (t.tv_nsec - t0->tv_nsec) / 1e6); fclose(f); }
    }
    *t0 = t;
}

/* ---- textos ---- */
static int pt(void) { return GetLanguage() == 0x706f7200; }   /* 'por' */
static const u16 *nosso(const char *p, const char *e) {        /* nossos textos, escritos em Latin-1 */
    static u16 b[4][96]; static int i; u16 *d = b[i = (i + 1) & 3]; const u8 *s = (const u8 *)(pt() ? p : e); int n = 0;
    while (s[n] && n < 95) { d[n] = s[n]; n++; }
    d[n] = 0; return d;
}
static void limparLG(const u8 **s, int *l) {                   /* tira as marcas da LG do começo do texto */
    if (*l > 4 && (*s)[0] == 0xa5 && !(*s)[1] && (*s)[2] == 0xa5) { *s += 4; *l -= 4; while (*l && **s == ' ') ++*s, --*l; }   /* selo "eco", que só existe na fonte dela */
    if (*l && **s == 5) ++*s, --*l;                            /* 5: "texto com acentos" */
}
static const u16 *daLG(const Texto *t) {                       /* textos da LG: Latin-1, ou UTF-16 quando montados na hora */
    static u16 b[4][96]; static int i; u16 *d = b[i = (i + 1) & 3]; const u8 *s = t ? t->p : 0; int n = 0, l = s ? t->n : 0;
    limparLG(&s, &l);
    if (l > 1 && !s[1]) for (; n < mn(l / 2, 63); n++) d[n] = s[2 * n] | s[2 * n + 1] << 8;
    else for (; n < mn(l, 63) && s[n]; n++) d[n] = s[n];
    d[n] = 0; return d;
}
static const u16 *utf8(const char *s) {
    static u16 b[64]; int n = 0;
    while (*s && n < 63) {
        u32 c = (u8)*s++;
        if (c >= 0xc0) { int k = c >= 0xe0 ? 2 : 1; c &= k == 2 ? 15 : 31; while (k-- && (*s & 0xc0) == 0x80) c = c << 6 | (*s++ & 63); }
        b[n++] = c;
    }
    b[n] = 0; return b;
}
static const u16 *nomeItem(const Item *t) { return t->textoId && t->nome.p && t->nome.n > 0 ? daLG(&t->nome) : utf8(t->titulo); }

/* ---- o que há na tela ---- */
static Item *achar(Estado *e, u64 app) { for (u32 i = 0; i < e->n; i++) if (e->itens[i].app == app) return &e->itens[i]; return 0; }
/* O navegador da LG (Guia do Usuário, lojas, apps web) não sobe mais no boot: sobe ao abrir a HOME, quando a TV
   avisa "serviço disponível em breve" ou quando há internet (o celular pode pedir o YouTube sem passar pela HOME). */
static void navegador(void) {
    static const char s[] = "lg.service.normal.pwoff.nomem.browser"; int pid = 0;
    PidDoServico(s, &pid); if (pid <= 0) IniciarServico(s);
}
static int (*aviso)(u32, u32, u32, u32);
static int avisoNosso(u32 id, u32 b, u32 c, u32 d) { if (id == 9841) navegador(); return aviso(id, b, c, d); }
static int (*corLG)(u32, u32);
/* Menus da LG com as nossas cores: o rosa dela vira o roxo dos nossos cartões, e os cinzas ganham um tom azulado. */
enum { ROSA_R = 0xcf, ROSA_G = 0x06, ROSA_B = 0x52, ROXO_R = 0x6a, ROXO_G = 0x5a, ROXO_B = 0xf5 };
static u32 corGC, atual; static int temPele(u32 win); static u32 corClara(u32 c);      /* ajustes.h */
static int corNossa(u32 gc, u32 cor) {                          /* cor = ABGR */
    corGC = cor; if (temPele(atual)) cor = corClara(cor);
    switch (cor & 0xffffff) {
        case ROSA_B << 16 | ROSA_G << 8 | ROSA_R: cor = (cor & 0xff000000) | ROXO_B << 16 | ROXO_G << 8 | ROXO_R; break;
        case 0x101010: cor = (cor & 0xff000000) | 0x1c1411; break;
        case 0x1a1a1a: cor = (cor & 0xff000000) | 0x281d19; break;
    }
    return corLG(gc, cor);
}
/* mistura de rosa + cinza (bordas suavizadas incluídas) -> mesma mistura com roxo; outras cores ficam como estão */
static u32 semRosa(u32 p) {
    int r = p >> 16 & 255, g = p >> 8 & 255, b = p & 255, s = (r - g) * 256 / (ROSA_R - ROSA_G), w = g - s * ROSA_G / 256;
    int e = b - w - s * ROSA_B / 256; if (s < 24 || e > 8 || e < -8) return p;
    return (p & 0xff000000) | mn(255, mx(0, w + s * ROXO_R / 256)) << 16 | mn(255, mx(0, w + s * ROXO_G / 256)) << 8 | mn(255, mx(0, w + s * ROXO_B / 256));
}
static u32 (*imagemLG)(void *, u32, u32);
static u32 imagemNossa(void *buf, u32 n, u32 op) {
    u32 id = imagemLG(buf, n, op), *im = id ? AcharImagem(id) : 0, *h = im ? (u32 *)im[3] : 0;
    if (h && h[3] == 32 && h[17]) for (u32 y = 0; y < h[1]; y++) {          /* h: largura, altura, planos, bits, bytes por linha... [17] pixels */
        u32 *p = (u32 *)(h[17] + y * h[4]); for (u32 x = 0; x < h[0]; x++) p[x] = semRosa(p[x]);
    }
    return id;
}
#include "clima.h"
static void *esperarInternet(void *_) {
    do sleep(30); while (!TemInternet());
    navegador();
    for (;;) { int s = buscarClima() ? 1800 : 60; while (s) s = sleep(s); }
    return _;
}

static void montar(Estado *e) {
    navegador();
    napps = nent = 0;
    for (u32 i = 0; i < e->n && napps < MAXAPPS - 1; i++) switch (e->itens[i].app) {
        case APP_ENTRADAS: case APP_AJUSTES: case APP_CANAIS: case APP_GUIA: case APP_MIDIA: break;   /* têm lugar próprio */
        default: apps[napps++] = i;
    }
    apps[napps++] = -1;
    u32 info[4];
    for (int i = 0, n = NumEntradas(); i < n && nent < MAXENT; i++) if (InfoEntrada(i, info) && info[0] != 7 && info[0] != 8) entradas[nent++] = i;  /* 7 e 8: USB e rede, já em Minhas mídias */
    ncol[BOTOES] = 3; ncol[CARTOES] = nent + 2; ncol[APPS] = napps;
    for (int l = 0; l < LINHAS; l++) col[l] = mx(0, mn(col[l], ncol[l] - 1));
    primeiro = mx(0, mn(primeiro, napps - VISIVEIS));
}

static Ret lugar(int l, int c) {
    if (l == BOTOES) { int cx = 1087 + c * 58; return (Ret){ cx - 23, 45, cx + 23, 91 }; }
    if (l == CARTOES) {
        if (c >= nent) { int x = 773 + (c - nent) * 240; return (Ret){ x, 172, x + 213, 452 }; }
        int vao = 16, w = (693 - vao * (nent - 1)) / nent, x = 53 + c * (w + vao); return (Ret){ x, 172, x + w, 452 };
    }
    int x = 53 + (c - primeiro) * 172; return (Ret){ x, 557, x + 142, 636 };
}
static const Ret PRATELEIRA = { 27, 535, 1253, 689 };

/* ---- desenho ---- */
static void anel(Ret r, int raio) { borda(crescer(r, 5), raio + 5, 3, TINTA, 255); }

static void botao(int c, int foco) {
    static const Imagem *const s[] = { &S_CANAIS, &S_ENTRADA, &S_AJUSTES };
    Ret r = lugar(BOTOES, c); if (foco) r = crescer(r, 4);
    int raio = (r.x1 - r.x0) / 2;
    sombra(r, raio, foco ? 16 : 10, 4, foco ? 90 : 45, 0);
    caixa(r, raio, foco ? TINTA : BRANCO, foco ? 0x000000 : 0xe9ebee, 255);
    simbolo(s[c], (r.x0 + r.x1) / 2, (r.y0 + r.y1) / 2, foco ? BRANCO : TINTA, 255);
}
static void cartao(Estado *e, int c, int foco) {
    Ret r = lugar(CARTOES, c); int cx = (r.x0 + r.x1) / 2, w = r.x1 - r.x0 - 20;
    sombra(r, 18, foco ? 22 : 10, foco ? 10 : 4, foco ? 110 : 40, 0);
    if (c < nent) {
        u32 info[4] = { 0 }; InfoEntrada(entradas[c], info);
        int emUso = EntradaAtual(0) == entradas[c]; u32 tinta = emUso ? BRANCO : TINTA;
        const Imagem *s = info[0] == 0 ? &S_TV : info[0] == 5 || info[0] == 6 ? &S_HDMI : info[0] == 1 || info[0] == 2 ? &S_AV : &S_COMP;
        if (emUso) caixa(r, 18, 0x3a3f4b, 0x15171c, 255); else caixa(r, 18, BRANCO, 0xeef0f3, 255);
        simbolo(s, cx, r.y0 + 118, tinta, emUso ? 255 : 215);
        const u16 *nome = daLG(NomeEntrada(entradas[c]));
        texto(largura(F_MEDIA, nome) > w ? F_PEQUENA : F_MEDIA, nome, cx, r.y0 + 212, w, 1, tinta, 255);
        if (emUso) texto(F_PEQUENA, nosso("Em uso", "In use"), cx, r.y0 + 240, w, 1, BRANCO, 190);
    } else {
        int midia = c == nent; Item *t = achar(e, midia ? APP_MIDIA : APP_GUIA);
        if (midia) caixa(r, 18, 0x6a5cff, 0x2b1f8f, 255); else caixa(r, 18, 0x19b894, 0x075a55, 255);
        simbolo(midia ? &S_MIDIA : &S_GUIA, cx + (midia ? 6 : 0), r.y0 + 118, BRANCO, 240);
        if (t) texto(F_MEDIA, nomeItem(t), cx, r.y0 + 212, w, 1, BRANCO, 255);
        texto(F_PEQUENA, midia ? nosso("Fotos, v\355deos e m\372sica", "Photos, video, music") : nosso("Programa\347\343o dos canais", "What's on"), cx, r.y0 + 240, w, 1, BRANCO, 190);
    }
    if (foco) anel(r, 18);
}
static void app(Estado *e, int c, int foco) {
    Ret r = lugar(APPS, c); int cx = (r.x0 + r.x1) / 2; Item *t = apps[c] < 0 ? 0 : &e->itens[apps[c]];
    if (foco) r = crescer(r, 5);
    sombra(r, 14, foco ? 16 : 7, foco ? 7 : 3, foco ? 110 : 45, 0);
    const Imagem *l = !t ? 0 : t->app == APP_NETFLIX ? &L_NETFLIX : t->app == APP_YOUTUBE ? &L_YOUTUBE : t->app == APP_AMAZON ? &L_PRIME : 0;
    if (l) figura(l, r, 14);
    else if (!t) { caixa(r, 14, 0x6b7280, 0x3b4048, 255); simbolo(&S_ORGANIZAR, cx, (r.y0 + r.y1) / 2, BRANCO, 255); }
    else {
        u32 cor = (t->r & 255) << 16 | (t->g & 255) << 8 | (t->b & 255); int cy = (r.y0 + r.y1) / 2;
        caixa(r, 14, cor, cor, 255);
        Ret i = { cx - 37, cy - 37, cx + 37, cy + 37 }, k = cruzar(i, R);
        if (t->imagem && k.x0 < k.x1 && k.y0 < k.y1) DrawDecodedImage(HOME_PIXMAP, GetGC(), t->imagem, i.x0, i.y0, 74, 74);   /* ícone da LG, opaco e da cor do cartão */
    }
    if (foco) anel(r, 14);
    texto(F_PEQUENA, t ? nomeItem(t) : nosso("Organizar", "Edit apps"), cx, 666, 160, 1, foco ? TINTA : CINZA, 255);
}
static void cabecalho(Estado *e) {
    Hora h; int sabe = horaLocal(&h);                          /* sem canal nem rede a TV não sabe a hora */
    texto(F_TITULO, !sabe ? nosso("In\355cio", "Home") : h.hora < 5 || h.hora > 17 ? nosso("Boa noite", "Good evening") : h.hora < 12 ? nosso("Bom dia", "Good morning") : nosso("Boa tarde", "Good afternoon"), 51, 88, 0, 0, TINTA, 255);
    if (linha == BOTOES) {                                     /* nome do botão em foco */
        static const u32 id[] = { APP_CANAIS, APP_ENTRADAS, APP_AJUSTES }; Item *t = achar(e, id[col[BOTOES]]);
        if (t) texto(F_MEDIA, nomeItem(t), 1040, 75, 400, 2, TINTA, 255);
    }
    if (!sabe) return;
    static const char *const m[] = { "janeiro","fevereiro","mar\347o","abril","maio","junho","julho","agosto","setembro","outubro","novembro","dezembro" };
    static const char *const n[] = { "January","February","March","April","May","June","July","August","September","October","November","December" };
    char p[96], i[96], cp[48] = "", ci[48] = "";
    if (climaPronto) {                                         /* \267 é o ponto do meio; \260, o grau */
        snprintf(cp, sizeof cp, "  \267  " CIDADE "  %d\260, %s", graus, ceu(0)); snprintf(ci, sizeof ci, "  \267  " CIDADE "  %d\260, %s", graus, ceu(1));
    }
    snprintf(p, sizeof p, "%u de %s, %02u:%02u%s", h.dia, m[h.mes - 1], h.hora, h.min, cp); snprintf(i, sizeof i, "%s %u, %02u:%02u%s", n[h.mes - 1], h.dia, h.hora, h.min, ci);
    texto(F_MEDIA, nosso(p, i), 53, 128, 0, 0, CINZA, 255);
}
static void desenhar(Estado *e, Ret area) {
    struct timespec t; medir(0, &t);
    R = cruzar(area, (Ret){ 0, 0, LARG, ALT });
    if (!(tela = GetPixmapAddr(HOME_PIXMAP)) || R.x0 >= R.x1 || R.y0 >= R.y1) return;
    fundo(); medir("  fundo", &t);
    if (R.y0 < 150) { cabecalho(e); for (int i = 0; i < 3; i++) botao(i, linha == BOTOES && col[BOTOES] == i); }
    if (R.y1 > 150 && R.y0 < 490) for (int i = 0; i < ncol[CARTOES]; i++) if (linha != CARTOES || col[CARTOES] != i) cartao(e, i, 0);
    if (R.y1 > 150 && R.y0 < 490 && linha == CARTOES) cartao(e, col[CARTOES], 1);
    medir("  cartoes", &t);
    if (R.y1 > 500) {
        sombra(PRATELEIRA, 40, 20, 0, 50, 1); caixa(PRATELEIRA, 40, BRANCO, BRANCO, 120); borda(PRATELEIRA, 40, 1.5f, BRANCO, 210);
        for (int i = primeiro; i < mn(napps, primeiro + VISIVEIS); i++) if (linha != APPS || col[APPS] != i) app(e, i, 0);
        if (linha == APPS) app(e, col[APPS], 1);
    }
    medir("  apps", &t);
}
static const Ret TUDO = { 0, 0, LARG, ALT };
static Ret falta[4]; static int nfalta;                         /* áreas a redesenhar na próxima pintura */
static void sujar(u32 win, Ret a) { if (nfalta == 4) { falta[0] = TUDO; nfalta = 1; } else falta[nfalta++] = a; InvalidateWindow(win, 0); }
static Ret alcance(int l) {                                     /* o que muda na tela quando o foco entra ou sai */
    if (l == BOTOES) return (Ret){ 630, 30, LARG, 125 };
    if (l == APPS) return (Ret){ lugar(APPS, col[APPS]).x0 - 24, 535, lugar(APPS, col[APPS]).x1 + 24, 689 };
    return crescer(lugar(l, col[l]), 34);
}

/* ---- controle remoto ---- */
static void abrirLG(u32 win, Estado *e, Item *t) { e->foco = t - e->itens; t->estado = 1; HomeWinOnEnter(win, e); }

static void ok(u32 win, Estado *e) {
    static const u32 id[] = { APP_CANAIS, APP_ENTRADAS, APP_AJUSTES }; Item *t = 0; int c = col[linha];
    if (linha == BOTOES) t = achar(e, id[c]);
    else if (linha == CARTOES && c >= nent) t = achar(e, c == nent ? APP_MIDIA : APP_GUIA);
    else if (linha == APPS && apps[c] >= 0) t = &e->itens[apps[c]];
    else if (linha == APPS) { DestroyWindow(win); janela(1); CreateHomemenuWin(); return; }
    else if (AppAberto()) t = achar(e, APP_ENTRADAS);          /* com app aberto, quem fecha o app é a lista da LG */
    else { u8 i = entradas[c]; DestroyAllWindows(); TrocarEntrada(i); return; }
    if (t) abrirLG(win, e, t);
}
static int tecla(u32 win, Estado *e, u32 k) {
    int l = linha, c = col[linha], p = primeiro;
    switch (k) {
        case K_OK: ok(win, e); return 0;
        case K_LEFT: if (c > 0) col[l]--; break;
        case K_RIGHT: if (c < ncol[l] - 1) col[l]++; break;
        case K_UP: case K_DOWN: {
            int novo = l + (k == K_UP ? -1 : 1); if (novo < 0 || novo >= LINHAS) break;
            Ret a = lugar(l, c); int x = a.x0 + a.x1, melhor = 1 << 30;      /* vai para o item mais próximo na vertical */
            for (int i = novo == APPS ? primeiro : 0; i < (novo == APPS ? mn(napps, primeiro + VISIVEIS) : ncol[novo]); i++) {
                Ret b = lugar(novo, i); int d = b.x0 + b.x1 - x; d = d < 0 ? -d : d; if (d < melhor) melhor = d, col[novo] = i;
            }
            linha = novo; break;
        }
        default: return -1;
    }
    SetRefreshTimer(win, 3, 0, 0, 3600000);
    if (linha == l && col[l] == c) return 0;
    if (linha == APPS) primeiro = mx(mn(primeiro, col[APPS]), col[APPS] - VISIVEIS + 1);
    int nl = linha, nc = col[linha]; col[l] = linha == l ? c : col[l];
    Ret antes = alcance(l); linha = nl; col[linha] = nc;
    Ret depois = alcance(linha);
    if (primeiro != p) { antes = PRATELEIRA; depois = PRATELEIRA; }
    if (linha == l) sujar(win, unir(antes, depois)); else { sujar(win, antes); sujar(win, depois); }
    return 0;
}

static int tratador(u32 win, Estado *e, u32 msg, u32 *d) {
    struct timespec t; medir(0, &t); int r;
    if (modoLG) {
        r = original(win, e, msg, d);
        if (msg == MSG_PAINT) medir("lg abrir", &t); else if (msg == MSG_KEY) medir("lg tecla", &t);
        if (msg == MSG_DESTROY) janela(0);
        return r;
    }
    switch (msg) {
        case MSG_PAINT:
            if (!pronto) { montar(e); SetPeriodicTimer(win, T_RELOGIO, 0, 0, 30000); pronto = nfalta = 1; falta[0] = TUDO; }
            for (int i = 0; i < nfalta; i++) desenhar(e, falta[i]);
            nfalta = 0; medir("  desenho", &t); CopyRegion(win, GetGC(), 0, 0, LARG, ALT, HOME_PIXMAP, 0, 0, 0);   /* cópia simples: a tela é opaca, e a mistura que a LG usa (0x11000000) é 50x mais lenta */
            medir("moderna pintar", &t); return 0;
        case MSG_KEY: if (!pronto) montar(e); if ((r = tecla(win, e, d[0])) >= 0) { medir("moderna tecla", &t); return r; } break;
        case MSG_TIMER: if (d[0] == T_RELOGIO) { if (pronto) sujar(win, (Ret){ 40, 30, 1040, 145 }); return 0; } break;
        case MSG_DESTROY: pronto = 0; break;
        case MSG_APPS: pronto = 0; break;
    }
    return original(win, e, msg, d);
}

#include "ajustes.h"
#include "web.h"

/* "País de Serviços LG": o menu do modelo dos EUA não conhece o Brasil; as outras linhas são as da LG (STRMAP_SERVICE_COUNTRY_USA) */
enum { A_MAPA_PAISES = 0x6768d8, MAPA_PAISES = 0x105bf78, PAISES_USA = 0xc5bd50, PAIS_BRA = 0xc5bab0 };
static u32 paises[5][3]; static void (*mapaLG)(void);
static void mapaPaises(void) {
    mapaLG(); if (*(u32 *)MAPA_PAISES != PAISES_USA) return;
    memcpy(paises[0], (void *)PAIS_BRA, 12); memcpy(paises[1], (void *)PAISES_USA, 48); *(u32 *)MAPA_PAISES = (u32)paises;
}

/* aplicativo da loja que cai: o depurador da LG segura o processo e a TV não abre mais nada; aqui ele grava o relatório e sai */
__attribute__((weak)) extern int osa_signal_register_after_exclog(void (*)(void));
static void sairDeVez(void) { _exit(134); }

__attribute__((constructor)) static void iniciar(void) {
    char exe[64] = ""; if (readlink("/proc/self/exe", exe, 63) < 0) return;
    if (!strcmp(exe, "/usr/local/bin/procmgr")) {       /* navegador sob demanda, só se o RELEASE for o que sabe ligá-lo */
        u32 v = 0; int a = open("/mnt/lg/lgapp/RELEASE", O_RDONLY); if (a >= 0) { if (pread(a, &v, 4, A_WINHANDLER - 0x8000) != 4) v = 0; close(a); }
        if (v != 0xe3520006) return;
        mount("/usr/share/moderna/svclist.rc", "/usr/local/bin/svclist.rc", 0, MS_BIND, 0);
        mount("/usr/share/moderna/paises.xml", "/mnt/addon/contents/cmn_data/country_codes_v2.xml", 0, MS_BIND, 0);      /* Brasil na lista do modelo dos EUA */
        mount("/usr/share/moderna/apps-us.xml", "/mnt/addon/contents/stub/stub_applist_us.xml", 0, MS_BIND, 0);
        return;
    }
    if (!strncmp(exe, "/mnt/appstore/", 14)) { if (osa_signal_register_after_exclog) osa_signal_register_after_exclog(sairDeVez); return; }
    if (strcmp(exe, "/mnt/lg/lgapp/RELEASE")) return;
    u32 *h = (u32 *)A_WINHANDLER, *t;
    /* outra versão do RELEASE teria outros endereços: não mexe em nada */
    if (h[0] != 0xe3520006 || h[1] != 0xe92d4ff0 || *(u32 *)A_REQUESTMSGBOX != 0xe92d47f0 || *(u32 *)A_TEXTO_COREANO != 0xe2860041 || *(u32 *)A_LOADIMAGE != 0xe92d4070 || *(u32 *)A_SETFOREGROUND != 0xe92d4038 || *(u32 *)A_CREATE_ALTURA != 0xe3006133 || *(u32 *)A_MENULANG_US_KOR != 0x6b6f7200) return;
    if ((t = mmap(0, 4096, PROT_READ | PROT_WRITE | PROT_EXEC, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0)) == MAP_FAILED) return;
    if (*(u32 *)A_MAPA_PAISES == 0xe30a3700 && *(u32 *)PAIS_BRA == 0x425241) mapaLG = desviar(A_MAPA_PAISES, mapaPaises, t + 200);
    original = desviar(A_WINHANDLER, tratador, t);
    aviso = desviar(A_REQUESTMSGBOX, avisoNosso, t + 4);
    corLG = desviar(A_SETFOREGROUND, corNossa, t + 8);
    imagemLG = desviar(A_LOADIMAGE, imagemNossa, t + 12);
    if (*(u32 *)A_TRILHO == 0xe3520011 && *(u32 *)A_LISTA == 0xe92d4ff0 && *(u32 *)A_LISTA_IMAGEM == 0xe92d4ff0 && *(u32 *)A_DESPACHAR == 0xe92d41f0 && *(u32 *)A_QUADRO_1 == 0xe92d47f0 &&
        *(u32 *)A_QUADRO_2 == 0xe92d47f0 && *(u32 *)A_PREENCHER == 0xe92d40f0 && *(u32 *)A_DRAWIMAGE == 0xe92d41f0 && *(u32 *)A_GRRECT == 0xe92d40f0 && *(u32 *)A_GRTEXT == 0xe92d41f0 && *(u32 *)A_MOLDURA == 0xe92d4ff0 && *(u32 *)A_CAIXA_IMAGENS == 0xe92d4ff0 && *(u32 *)A_AJUDA == 0xe92d4ff0) {
        trilhoLG = desviar(A_TRILHO, trilhoNosso, t + 16);
        listaLG = desviar(A_LISTA, listaNossa, t + 20);
        listaImagemLG = desviar(A_LISTA_IMAGEM, listaImagemNossa, t + 24);
        despacharLG = desviar(A_DESPACHAR, despachar, t + 28);
        desviar(A_QUADRO_1, quadro, t + 32);
        desviar(A_QUADRO_2, quadro, t + 36);
        preencherLG = desviar(A_PREENCHER, preencher, t + 40);
        desenharLG = desviar(A_DRAWIMAGE, desenharImagem, t + 44);
        riscoLG = desviar(A_GRRECT, risco, t + 52);
        textoLG = desviar(A_GRTEXT, textoNosso, t + 56);
        molduraLG = desviar(A_MOLDURA, moldura, t + 60);
        desviar(A_CAIXA_IMAGENS, caixaImagens, t + 64);
        ajudaLG = desviar(A_AJUDA, ajudaNossa, t + 48);
    }
    gravar(A_TEXTO_COREANO, (u32[]){ 0xea00002d }, 1);
    /* menus da LG com as letras da Inter */
    mount("/usr/share/moderna/LG_Display.ttf", "/mnt/lg/res/lgfont/LG_Display.ttf", 0, MS_BIND, 0);
    mount("/usr/share/moderna/LG_Display_Light.ttf", "/mnt/lg/res/lgfont/LG_Display_Light.ttf", 0, MS_BIND, 0);
    unsigned long f; if (!CriarThread(&f, 0, esperarInternet, 0)) SoltarThread(f);
    u32 por[2] = { 0x706f7200, 0x26d }; gravar(A_MENULANG_US_KOR, por, 2);      /* Português no lugar do coreano em Ajustes > Idioma */
    janela(0);
}
