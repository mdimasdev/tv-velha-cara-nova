/* Ajustes no estilo da tela inicial. Cada janela da LG continua viva (teclas, mouse, valores, ajuda);
 * só a pintura dela é trocada por esta. Tudo é desenhado em coordenadas da tela num pixmap só, e cada
 * janela copia o seu pedaço: a barra de categorias e a lista parecem um painel único. */
static u32 pixAjustes;
static const Ret PAINEL = { 14, 12, 632, 708 }, CARTAO = { 112, 24, 622, 696 };
enum { RAIO_PAINEL = 34, RAIO_CARTAO = 26, APAGADO = 0xa3a8b0, MARGEM = 140 };
enum { SEMI = 2, FOCO = 1, DESLIGADO = 4 };

typedef struct { int x, y, x1, y1; } Area;                      /* como a LG guarda retângulos: direita e baixo no lugar de largura */
typedef struct { u32 estado; Area r[5]; } Regiao;               /* um retângulo por estado */
_Static_assert(sizeof(Regiao) == 84, "Regiao");

static int comecar(Ret r) {
    if (!pixAjustes) pixAjustes = CreatePixMap(LARG, ALT, 0, 1, 0);
    if (!pixAjustes || !(tela = GetPixmapAddr(pixAjustes))) return 0;
    R = cruzar(r, (Ret){ 0, 0, LARG, ALT }); return R.x0 < R.x1 && R.y0 < R.y1;
}
/* fora do contorno arredondado fica transparente, só com a sombra */
static void recortar(Ret r, int raio, int larg) {
    for (int y = R.y0; y < R.y1; y++) {
        float qy = mx(r.y0 + raio - y, y + 1 - (r.y1 - raio)) - .5f; u32 *d = tela + y * LARG;
        for (int x = R.x0; x < R.x1; x++) {
            if (x >= r.x0 + raio && x < r.x1 - raio && qy <= raio - 1) { x = mn(R.x1, r.x1 - raio) - 1; continue; }
            float qx = mx(r.x0 + raio - x, x + 1 - (r.x1 - raio)) - .5f, q = (qx > 0 && qy > 0 ? sqrtf(qx * qx + qy * qy) : mx(qx, qy)) - raio;
            if (q <= -.5f) continue;
            float dentro = limitar(.5f - q), s = limitar(1 - q / larg) * .30f; s = s * s * 3.3f * (1 - dentro);
            d[x] = (u32)((dentro + s) * 255) << 24 | (misturar(0x10141c, d[x] & 0xffffff, dentro * 255) & 0xffffff);
        }
    }
}
static void painel(void) {
    fundo(); caixa(CARTAO, RAIO_CARTAO, BRANCO, BRANCO, 125); borda(CARTAO, RAIO_CARTAO, 1.5f, BRANCO, 215);
}
static void mostrar(u32 win) { CopyRegion(win, GetGC(), 0, 0, R.x1 - R.x0, R.y1 - R.y0, pixAjustes, R.x0, R.y0, 0); }

/* "TIPO DE INSTALAÇÃO DE TV" -> "Tipo de instalação de TV" */
static const u16 *frase(const u16 *t) {
    static u16 b[64]; static const char *const sigla[] = { "TV", "HDMI", "USB", "AV", "PIN", "SIMPLINK", "CEC", "ID", "HD", "DTV", "IP", "LG", "DIVX", "DLNA", "3D", "MAC", "EYEQ", "RGB", "PC", "ARC", "OSD", "HDR", "OK", "FAV", "DNS", "AM", "PM" };
    int i = 0, menor = 0; for (const u16 *p = t; *p; p++) menor |= (*p >= 'a' && *p <= 'z') || p - t > 62; if (menor) return t;
    while (t[i] && i < 63) {
        int f = i, s = 0; while (f < 63 && t[f] && t[f] != ' ' && t[f] != '/' && t[f] != '(' && t[f] != ')') f++;
        for (u32 k = 0; k < sizeof sigla / sizeof *sigla && !s; k++) { int n = strlen(sigla[k]), g = f; while (g > i + n && t[g - 1] >= '0' && t[g - 1] <= '9') g--; s = n == g - i; for (int j = 0; s && j < n; j++) s = t[i + j] == (u8)sigla[k][j]; }
        for (int j = i; j < f; j++) b[j] = !s && j && t[j - 1] != '(' && ((t[j] >= 'A' && t[j] <= 'Z') || (t[j] >= 0xc0 && t[j] <= 0xde && t[j] != 0xd7)) ? t[j] + 32 : t[j];
        if (f < 63 && t[f]) b[f] = t[f], f++;
        i = f;
    }
    b[i] = 0; return b;
}
static void titulo(const u16 *t, int voltar, int focoVoltar) {
    int x = MARGEM;
    if (voltar) {
        Ret b = { 134, 74, 178, 118 }; if (focoVoltar) b = crescer(b, 3);
        sombra(b, 24, focoVoltar ? 16 : 9, 3, focoVoltar ? 90 : 40, 0); caixa(b, (b.x1 - b.x0) / 2, focoVoltar ? TINTA : BRANCO, focoVoltar ? 0 : 0xe9ebee, 255);
        simbolo(&S_VOLTAR, 155, 96, focoVoltar ? BRANCO : TINTA, 255); x = 196;
    }
    int w = CARTAO.x1 - 24 - x, f = largura(F_GRANDE, t) <= w ? F_GRANDE : largura(F_SUB, t) <= w ? F_SUB : F_MEDIA;
    texto(F_PEQUENA, nosso("Ajustes", "Settings"), x, 84, w, 0, CINZA, 255); texto(f, t, x, 118, w, 0, TINTA, 255);
}

/* ---- barra de categorias ---- */
static u8 *trilho;                                              /* dados da barra da LG enquanto os Ajustes estão abertos */
#define CAT(i, campo) (*(u32 *)(trilho + (campo) + 44 * (i)))   /* 32 título, 36 nome */
static const Imagem *iconeCat(u32 nome) {
    switch (nome) { case 9294: return &S_IMAGEM; case 9296: case 4362: return &S_SOM; case 8655: return &S_CANAIS; case 9295: return &S_REDE;
        case 8647: return &S_CADEADO; case 8651: return &S_ACESSO; default: return &S_AJUSTES; }
}
static void pintarTrilho(u32 win, u8 *st) {
    trilho = st; if (!comecar((Ret){ 0, 0, 112, ALT })) return;
    int n = *(u16 *)(st + 784), sel = *(int *)(st + 8);
    painel();
    for (int i = 0; i < n; i++) {
        u32 e = GetRegionState(st + 756, i); int cx = 63, cy = 24 + (2 * i + 1) * 336 / mx(n, 1) - 9, foco = e == FOCO, r = foco ? 27 : 23;
        int escolhido = !foco && (e == 2 || e == 3 || i == sel); Ret b = { cx - r, cy - r, cx + r, cy + r };
        sombra(b, r, foco ? 14 : 9, 3, foco ? 90 : 40, 0);
        if (foco) caixa(b, r, TINTA, 0, 255); else if (escolhido) caixa(b, r, 0x6a5cff, 0x4636c4, 255); else caixa(b, r, BRANCO, 0xe9ebee, 255);
        simbolo(iconeCat(CAT(i, 36)), cx, cy, foco || escolhido ? BRANCO : e == DESLIGADO ? APAGADO : TINTA, 255);
        texto(F_MINI, daLG(GetString(CAT(i, 36))), cx, cy + 42, 92, 1, foco || escolhido ? TINTA : e == DESLIGADO ? APAGADO : CINZA, 255);
    }
    recortar(PAINEL, RAIO_PAINEL, 14); mostrar(win);
}
static int (*trilhoLG)(u32, u8 *, u32, u32 *);
static int trilhoNosso(u32 win, u8 *st, u32 msg, u32 *d) {
    if (msg == MSG_PAINT && st && *(u16 *)(st + 784)) { struct timespec t; medir(0, &t); pintarTrilho(win, st); medir("ajustes barra", &t); return 0; }
    int r = trilhoLG(win, st, msg, d);
    if (msg == MSG_DESTROY) trilho = 0;
    return r;
}

/* ---- listas ---- */
typedef struct { const u16 *nome, *valor; int num, min, max, chave, desligado, seta; } Linha;     /* chave: -1 não é liga/desliga */
static void chave(int x, int cy, int ligada, int foco, int a) {
    Ret b = { x, cy - 13, x + 48, cy + 13 }; int cx = ligada ? b.x1 - 13 : b.x0 + 13;
    caixa(b, 13, ligada ? 0x6a5cff : foco ? 0x5b5f68 : 0xaeb3bb, ligada ? 0x5a4bee : foco ? 0x4b4f57 : 0xb9bec6, a);
    caixa((Ret){ cx - 10, cy - 10, cx + 10, cy + 10 }, 10, BRANCO, 0xf1f2f4, a);
}
static void medidor(int x, int w, int cy, int v, int min, int max, int foco, int a) {    /* barrinha; com mínimo negativo, parte do meio */
    int p = (v - min) * w / (max - min), z = min < 0 ? w / 2 : 0;
    caixa((Ret){ x, cy - 3, x + w, cy + 3 }, 3, foco ? 0x5b5f68 : 0xc3c7cd, foco ? 0x5b5f68 : 0xc3c7cd, a);
    if (p != z) caixa((Ret){ x + mn(p, z), cy - 3, x + mx(p, z), cy + 3 }, 3, 0x6a5cff, 0x6a5cff, a);
    caixa((Ret){ x + p - 8, cy - 8, x + p + 8, cy + 8 }, 8, foco ? BRANCO : TINTA, foco ? 0xe9ebee : 0x2b2e35, a);
}
static void linhaLista(Ret r, const Linha *l, int foco) {
    u32 tinta = foco ? BRANCO : l->desligado ? APAGADO : TINTA, fraca = foco ? 0xc9ccd3 : l->desligado ? APAGADO : CINZA;
    int a = l->desligado ? 110 : 255, x = r.x0 + 16, dir = r.x1 - 16, cy = (r.y0 + r.y1) / 2;
    if (foco) { sombra(r, 16, 16, 6, 90, 0); caixa(r, 16, 0x2c2e33, 0x0c0d0f, 255); }
    if (l->chave >= 0) { chave(dir - 48, cy, l->chave, foco, a); dir -= 62; }
    else if (l->max > l->min) {
        char b[12]; snprintf(b, sizeof b, "%d", l->num); medidor(dir - 190, 136, cy, l->num, l->min, l->max, foco, a);
        texto(F_MEDIA, utf8(b), dir, cy + 7, 46, 2, tinta, 255); dir -= 206;
    } else if (l->seta) { simbolo(&S_SETA, dir - 5, cy, fraca, foco ? 255 : 150); dir -= 24; }
    int dois = l->valor && *l->valor;
    texto(F_MEDIA, l->nome, x, cy + (dois ? -4 : 7), dir - x, 0, tinta, 255);
    if (dois) texto(F_PEQUENA, l->valor, x, cy + 17, dir - x, 0, fraca, 255);
}
static void paginas(int n, int atual) {
    for (int i = 1, x = (CARTAO.x0 + CARTAO.x1) / 2 - (n - 1) * 9; i <= n && n > 1; i++, x += 18) {
        int r = i == atual ? 5 : 4; u32 c = i == atual ? TINTA : 0xaeb3bb; caixa((Ret){ x - r, 674 - r, x + r, 674 + r }, r, c, c, 255);
    }
}

/* Lista de categoria (itens de 84 bytes) e lista do modo de imagem (72): mesmos campos no início. */
typedef struct Lista { u32 pai, filha; int (*categoria)(u32, struct Lista *, u32, u32 *); u32 _0; u8 n; signed char foco, ant; u8 prim, porPag, _1[3]; u32 _2; u8 *itens; Regiao *reg; u8 pag, pags, _3[10]; u32 tudo; } Lista;
_Static_assert(offsetof(Lista, itens) == 28 && offsetof(Lista, pag) == 36 && offsetof(Lista, tudo) == 48, "Lista");

static void lerItem(const u8 *it, int imagem, Linha *l) {
    int tipo = *(u32 *)it, v = *(signed char *)(it + 20); static u16 b[8][72]; static int ib; char n[24] = ""; const u16 *t = daLG((Texto *)(it + 12));
    static const u16 aps[] = u"APS"; if (t[0] == 0xa5 && (t[1] & 255) == 0xa5 && !t[2]) t = aps;      /* modo de imagem que a LG escreve só com um logotipo */
    *l = (Linha){ .nome = daLG((Texto *)(it + 4)), .valor = t, .num = v, .chave = *(u32 *)(it + (imagem ? 64 : 72)) ? v != 0 : -1, .seta = 1 };
    if (l->chave >= 0) { l->valor = 0; return; }
    int lados = 0;                                              /* valor com nome para cada lado, como R 10 / G 10 */
    if (imagem) switch (tipo) {
        case 1: if (!*t) snprintf(n, sizeof n, "%d", v); break;
        case 3: case 7: l->min = 0, l->max = 100; break;
        case 4: lados = 300; break;
        case 6: l->min = -50, l->max = 50; break;
    } else switch (tipo) {
        case 1: case 10: case 14: case 15: case 17: case 19: if (!*t) snprintf(n, sizeof n, "%d", v); break;
        case 6: l->max = 100; break;
        case 16: l->max = 50; break;
        case 7: lados = 300; break;
        case 8: case 11: case 13: l->min = -50, l->max = 50; break;
        case 9: snprintf(n, sizeof n, "%d", v - 12); break;
        case 12: snprintf(n, sizeof n, "%d", v); break;
    }
    if (lados) { l->min = -50; l->max = 50; }
    if (l->max > l->min) { l->valor = 0; if (v < l->min || v > l->max) l->max = l->min, snprintf(n, sizeof n, "%d", v); }
    if (*n) {
        u16 *d = b[ib = (ib + 1) & 7]; int k = 0; for (char *p = n; *p; p++) d[k++] = *p;
        if (*t) { d[k++] = ' '; while (*t && k < 71) d[k++] = *t++; }
        d[k] = 0; l->valor = d;
    }
}
static int focoVoltar(const Lista *l) { return l->foco >= l->n; }
static void pintarLista(u32 win, Lista *l, int imagem) {
    if (!comecar((Ret){ 112, 0, 640, ALT })) return;
    int passo = imagem ? 72 : 84, base = l->reg[l->prim].r[0].y - (imagem ? BarraImagemY() : BarraY()) - 10;
    static int cat; if (trilho) cat = *(int *)(trilho + 8);
    const u16 *t = imagem ? frase(daLG(GetString(9281))) : daLG(GetString(CAT(cat, 36)));
    painel(); titulo(t, imagem, imagem && focoVoltar(l));
    for (int i = l->prim; i < mn(l->n, l->prim + l->porPag); i++) {
        u8 *it = l->itens + i * passo; Regiao *g = &l->reg[i]; Area a = g->r[mn(g->estado, 4)]; Linha d; lerItem(it, imagem, &d);
        d.desligado = g->estado == DESLIGADO;
        int y = a.y - base, alt = d.valor && *d.valor ? 60 : 44, foco = g->estado == FOCO; Ret r = { 126, y - 6, 608, y - 6 + alt };
        linhaLista(r, &d, foco); *(u32 *)(it + 32) = 0;
    }
    paginas(l->pags, l->pag); l->tudo = 0;
    recortar(PAINEL, RAIO_PAINEL, 12); mostrar(win);
}
static int (*listaLG)(u32, Lista *, u32, u32 *), (*listaImagemLG)(u32, Lista *, u32, u32 *);
static int pintavel(const Lista *l) { return l && l->n && l->itens && l->reg; }
/* a LG só manda repintar a linha; o nosso foco tem sombra e cantos que passam dela */
static int inteira(int (*lg)(u32, Lista *, u32, u32 *), u32 win, Lista *l, u32 msg, u32 *d) {
    int r = lg(win, l, msg, d); if (msg == MSG_KEY && IsValidWindow(win)) InvalidateWindow(win, 0); return r;
}
/* a rotina da categoria roda antes de pintar: é ela que atualiza os valores das linhas; 0 = não pintar */
static int pular(u32 win, Lista *l, u32 *d) { return l->categoria && !l->categoria(win, l, MSG_PAINT, d); }
static int listaNossa(u32 win, Lista *l, u32 msg, u32 *d) {
    if (msg != MSG_PAINT || !pintavel(l)) return inteira(listaLG, win, l, msg, d);
    struct timespec t; medir(0, &t); if (pular(win, l, d) || !pintavel(l)) return 0; pintarLista(win, l, 0); medir("ajustes lista", &t); return 0;
}
static int listaImagemNossa(u32 win, Lista *l, u32 msg, u32 *d) {
    if (msg != MSG_PAINT || !pintavel(l)) return inteira(listaImagemLG, win, l, msg, d);
    struct timespec t; medir(0, &t); if (pular(win, l, d) || !pintavel(l)) return 0; pintarLista(win, l, 1); medir("ajustes imagem", &t); return 0;
}

/* ---- submenus: a LG desenha o conteúdo, nós damos o painel, as cores e o foco ---- */
enum { MAXPELE = 16 };
static struct { u32 win, tit; int x, y, cheia; u32 trat, eu; } pele[MAXPELE];      /* x, y: onde a janela fica na tela */
/* atual (casa.c):                                                 janela cujo tratador está rodando */
static int pintando, sobreFoco;
static Ret pilula;
static int temPele(u32 win) { for (int i = 0; win && i < MAXPELE; i++) if (pele[i].win == win) return i + 1; return 0; }
static int porPele(u32 win, u32 tit) {
    if (!temPele(win)) for (int i = 0; i < MAXPELE; i++) if (!pele[i].win) { pele[i].win = win; break; }
    int i = temPele(win); Area z = { 0 }, a = { 0 }; if (!i) return 0;
    ParaTela(win, &z, &a); pele[i - 1].tit = tit; pele[i - 1].x = a.x; pele[i - 1].y = a.y; pele[i - 1].cheia = 0; return i;
}
static void tirarPele(u32 win) { int i = temPele(win); if (i) pele[i - 1].win = 0; }
/* ---- telas cheias (Conexão de Rede, Programação Automática, Gerenciador de Canais): fundo da tela inicial e um cartão claro ---- */
enum { REDE_LISTA = 0x8047e4, REDE_TIPO = 0x809084, REDE_IP = 0x80f4b0, REDE_CONECTANDO = 0x800be4,
    REDE_ESTADO = 0x80c604, REDE_AJUDA = 0x813f6c };                /* _NET_: NetworkSelect, SelectType, NetworkConfig, NetworkConnect, NetworkConnectCheck, NetworkHelp _Handler */
enum { A_BUSCA = 0x5fdc78 };                                    /* _MENU_ATUNING_ProgressHandler: tem colunas perto do meio da tela */
enum { CHEIA = 1, CHEIA_CANAIS = 2, CHEIA_SHARE = 3, BORDA = 48, RODAPE = 670 };
enum { TERMOS_TEXTO = 0x866fac, MARCAR = 0x5592b0 };           /* UI_TERMS_TEXTAREA_FILEIO_Handler, _WIDGET_CheckBoxHandler */
static int termos(u32 trat) { return trat >= 0x864d90 && trat < 0x868df0; }      /* _LEGALNOTICE_*, _OSSLICENSE_*, _USERAGREEMENTS_* */
enum { GUIA = 0x7a1ec0, ENTRADAS = 0x7f4874, AVISO = 0x54f694, BOTAO = 0x54b938, SEM_SINAL = 0x7f2478, LISTA = 0x5a3a48 };      /* _GUIDE_WinHandler, _INPUTLIST_InputWinMsgHandler, _WIDGET_MsgBoxMsgHandler, _WIDGET_ButtonHandler, _HOTKEY_LIST_MsgHandler (metade direita da tela), _MENU_INPUTLIST_MSGBOX_IntroWinHandler */
static int programador(u32 trat) { return trat >= 0x7a4fe8 && trat < 0x7c6000; }      /* _RESERVATION_* */
static int deCasa(u32 trat) { return trat == GUIA || trat == ENTRADAS || trat == LISTA || programador(trat); }      /* abertas pela tela inicial */
static int telaCheia(u32 trat) {                                /* pelo tratador da janela */
    if (trat == 0x6034d0) return CHEIA_CANAIS;                  /* _MENU_CHMTX_MsgHandler */
    if (trat >= 0x81c428 && trat < 0x81f980) return CHEIA_SHARE;      /* _WiFiScreenShare_*: a ilustração da LG já é clara; só as letras mudam */
    return termos(trat) || deCasa(trat) || (trat >= 0x7fd870 && trat < 0x814800) || (trat >= 0x5fa800 && trat < 0x5ff674) ? CHEIA : 0;      /* _NET_*, _MENU_ATUNING_* e _MENU_EZSCAN_* */
}
static int cheia(u32 win) { int i = temPele(win); return i ? pele[i - 1].cheia : 0; }
static const Ret CARTAO_CHEIA = { 40, 112, 1240, 656 }, CARTAO_CANAIS = { 234, 148, 1268, 664 };
static void fundoCheio(u32 trat) {
    Ret c = telaCheia(trat) == CHEIA_CANAIS ? CARTAO_CANAIS : trat == ENTRADAS ? (Ret){ 20, 124, 512, 662 } : trat == LISTA ? (Ret){ 646, 160, 1274, 664 } : programador(trat) ? (Ret){ 40, 132, 1240, 656 } : CARTAO_CHEIA;
    fundo(); if (trat != GUIA) caixa(c, 30, BRANCO, BRANCO, 125), borda(c, 30, 1.5f, BRANCO, 215);
    if (R.y0 < 60 && !deCasa(trat) && !termos(trat)) texto(F_PEQUENA, nosso("Ajustes", "Settings"), BORDA, 48, 0, 0, CINZA, 255);
    /* as ilustrações da LG são claras, feitas para fundo preto */
    static const struct { u32 trat; Ret r; } quadros[] = { { REDE_AJUDA, { 170, 352, 590, 544 } }, { REDE_AJUDA, { 690, 352, 1110, 544 } }, { 0x5fecb4, { 350, 244, 930, 504 } }, { REDE_TIPO, { 280, 285, 692, 578 } } };
    for (int i = 0; i < 4; i++) if (quadros[i].trat == trat) caixa(quadros[i].r, 24, 0x343843, 0x17191f, 255);
    if (trat == REDE_LISTA) {
        Ret l = { 159, 265, 842, 582 }; caixa(l, 18, BRANCO, BRANCO, 170);
        for (int y = l.y0 + 53; y < l.y1 - 9; y += 53) caixa((Ret){ l.x0 + 16, y, l.x1 - 16, y + 1 }, 0, APAGADO, APAGADO, 110);
    }
}
/* "Conectando": a LG repinta a tela inteira a cada quadro; se os textos são os mesmos do quadro anterior, só a animação é refeita */
static u32 animada, botaoPronto, somaAntes, soma; static int soAnimacao;
/* redesenha o nosso fundo num pedaço da janela (coordenadas da janela) */
static void pedaco(u32 win, int x, int y, int w, int h, int voltar) {
    if (cheia(win)) {
        int i = temPele(win) - 1; if (comecar((Ret){ pele[i].x + x, pele[i].y + y, pele[i].x + x + w, pele[i].y + y + h })) fundoCheio(pele[i].trat); else R = (Ret){ 0 };
        return;
    }
    int i = temPele(win); if (!i || !comecar(cruzar((Ret){ pele[i - 1].x + x, pele[i - 1].y + y, pele[i - 1].x + x + w, pele[i - 1].y + y + h }, (Ret){ 112, 0, 640, ALT }))) { R = (Ret){ 0 }; return; }
    painel(); if (R.y0 < 130) titulo(frase(daLG(GetString(pele[i - 1].tit))), 1, voltar);
    recortar(PAINEL, RAIO_PAINEL, 12);
}
static void colar(u32 win) { int i = temPele(win) - 1; if (R.x1 > R.x0) CopyRegion(win, GetGC(), R.x0 - pele[i].x, R.y0 - pele[i].y, R.x1 - R.x0, R.y1 - R.y0, pixAjustes, R.x0, R.y0, 0); }
static int quadro(u32 win, u32 tit) {
    if (!porPele(win, tit)) return 0;
    pedaco(win, 0, 0, 528, ALT, 0); colar(win); return 0;
}
/* cores ABGR do texto e dos traços, do tema escuro da LG para o nosso claro */
static u32 corClara(u32 c) {
    u32 v = c & 0xffffff; if (cheia(atual) == CHEIA_SHARE) return c;
    if (cheia(atual) && v != 0xffffff && (v & 255) == (v >> 8 & 255) && (v & 255) == v >> 16) {
        v &= 255; return 0xff000000 | (v >= 0xa0 ? 0x1e1c1c : v >= 0x50 ? 0x5e5855 : 0xb0a8a3);
    } if (v == 0xffffff) return sobreFoco ? c : 0xff000000 | TINTA;
    if ((v & 255) != (v >> 8 & 255) || (v & 255) != v >> 16) return c;
    sobreFoco = 0; v &= 255;
    return 0xff000000 | (v >= 0xb0 ? 0x1e1c1c : v >= 0x70 ? 0x5e5855 : v >= 0x40 ? 0xb0a8a3 : v >= 0x28 ? 0xd4cfcb : v * 0x10101);
}
static void pintarPilula(u32 win) {
    int i = temPele(win) - 1; Ret p = pilula; p.x0 += pele[i].x; p.x1 += pele[i].x; p.y0 += pele[i].y; p.y1 += pele[i].y;
    caixa(p, mn((p.y1 - p.y0) / 2, 14), 0x2c2e33, 0x0c0d0f, 255);
}
/* corGC (casa.c): última cor pedida, sem conversão */
/* ---- janelas pequenas (avisos, PIN, listas soltas): o cinza da LG vira o cartão escuro da tela inicial ---- */
enum { MAXCARTAO = 6, RAIO_CARTAOZINHO = 24 };
static struct { u32 d; Ret r; } cartoes[MAXCARTAO];             /* onde há um cartão nosso, para poder refazer um pedaço dele */
static int pedacoCartao(u32 d, Ret r) {
    for (int i = 0; i < MAXCARTAO; i++) if (cartoes[i].d == d) {
        Ret b = cartoes[i].r, k = cruzar(r, b); if (!comecar(k)) return 0;      /* a LG às vezes preenche além da moldura */
        caixa(crescer(b, 1), 0, 0x343843, 0x17191f, 255); borda(b, RAIO_CARTAOZINHO, 1.5f, BRANCO, 46); recortar(b, RAIO_CARTAOZINHO, 1);
        int xs[4] = { b.x0, b.x0 + RAIO_CARTAOZINHO, b.x1 - RAIO_CARTAOZINHO, b.x1 }, ys[4] = { b.y0, b.y0 + RAIO_CARTAOZINHO, b.y1 - RAIO_CARTAOZINHO, b.y1 };
        for (int j = 0; j < 9; j++) {                           /* só os cantos precisam de mistura com o que está atrás; o resto é cópia rápida */
            int l = j / 3, c = j % 3; Ret q = cruzar(R, (Ret){ xs[c], ys[l], xs[c + 1], ys[l + 1] });
            if (q.x0 < q.x1 && q.y0 < q.y1) CopyRegion(d, GetGC(), q.x0, q.y0, q.x1 - q.x0, q.y1 - q.y0, pixAjustes, q.x0, q.y0, c != 1 && l != 1 ? 0x11000000 : 0);
        }
        return 1;
    }
    return 0;
}
static int novoCartao(u32 d, const Area *a) {
    static int prox; int i = 0;
    if (!a || a->x1 < 80 || a->y1 < 50 || a->x < 0 || a->y < 0) return 0;
    Ret r = { a->x, a->y, mn(a->x + a->x1, LARG), mn(a->y + a->y1, ALT) };
    while (i < MAXCARTAO && cartoes[i].d != d) i++;
    if (i == MAXCARTAO) i = prox = (prox + 1) % MAXCARTAO;
    cartoes[i].d = d; cartoes[i].r = r; return pedacoCartao(d, cartoes[i].r);
}
static int mudo;                                                /* a LG calcula a moldura, mas não desenha */
static int (*molduraLG)(u32, Area *, u32, void *, u32, Area *);
static int moldura(u32 d, Area *fora, u32 tipo, void *x, u32 alt, Area *dentro) {
    if (tipo == ~0u) return molduraLG(d, fora, tipo, x, alt, dentro);      /* aviso de canto: a LG não desenha moldura */
    mudo = fora && fora->x1 >= 80 && fora->y1 >= 50; int r = molduraLG(d, fora, tipo, x, alt, dentro); mudo = 0; novoCartao(d, fora); return r;
}
static int caixaImagens(u32 d, Area *r, void *imgs) { (void)imgs; return novoCartao(d, r); }

/* ---- o que a LG desenha dentro dos submenus ---- */
enum { DIREITA = 492 };                                         /* limite do conteúdo dentro do cartão (a LG vai até 514) */
static int raiz(u32 win) { int i = temPele(win); return i && pele[i - 1].x == 112 && !pele[i - 1].y; }
static int ajustarX(u32 win, int x, int w) { return raiz(win) && w < 300 && x < DIREITA && x + w > DIREITA ? DIREITA - w : x; }
static int (*textoLG)(u32, u32, int, int, void *, int, u32), (*riscoLG)(u32, u32, int, int, int, int);
/* tira do texto da LG os códigos do começo; 0 = tem letra que não temos */
static const u16 *limpo(const u16 *q, int n, int *icone) {
    static u16 b[256]; int k = 0; *icone = 0;
    for (; n > 0 && *q && (*q == 5 || *q == ' ' || *q >> 8 == 0xa5); q++, n--) if (*q >> 8 == 0xa5) *icone = *q & 255;     /* 5 = "tem acento"; a5xx = desenhos da letra da LG */
    for (; k < n && q[k]; k++) { if (k == 255) return 0;      /* longo demais: a LG desenha, sem cortar */
        b[k] = q[k]; if (b[k] > 0xff && b[k] != 0x2026 && b[k] != 0x2013 && b[k] != 0x2014 && b[k] != 0x2019 && b[k] != 0x2022) return 0; }
    b[k] = 0; return !k || (*icone && *icone != 0x49 && *icone != 0x09) ? 0 : b;
}
/* desenhado em branco no preto, e o brilho vira transparência; ox, oy: onde a janela fica na tela */
static int carimbar(u32 win, int ox, int oy, int f, const u16 *t, int X, int Y, int anc, u32 cor, int icone) {
    int lw = largura(f, t) + (icone ? 26 : 0), x0 = X - (anc ? lw / 2 : 0);
    if (!comecar((Ret){ x0 - 3, Y - 34, x0 + lw + 4, Y + 12 })) return 1;
    for (int v = R.y0; v < R.y1; v++) for (int u = R.x0; u < R.x1; u++) tela[v * LARG + u] = 0xff000000;
    if (icone == 0x49) simbolo(&S_VOLTAR, x0 + 8, Y - 5, BRANCO, 255);
    else if (icone) { Ret o = { x0, Y - 14, x0 + 18, Y + 4 }; borda(o, 9, 2, BRANCO, 255); caixa(crescer(o, -5), 4, BRANCO, BRANCO, 255); }
    texto(f, t, X + (icone ? 26 : 0), Y, 0, anc, BRANCO, 255);
    for (int v = R.y0; v < R.y1; v++) for (int u = R.x0; u < R.x1; u++) { u32 *p = tela + v * LARG + u; *p = (*p & 255) << 24 | cor; }
    CopyRegion(win, GetGC(), R.x0 - ox, R.y0 - oy, R.x1 - R.x0, R.y1 - R.y0, pixAjustes, R.x0, R.y0, 0x11000000); return 1;
}
static const u8 ordem[] = { F_GRANDE, F_SUB, F_MEDIA, F_PEQUENA };
static int ajustar(const u16 *t, int h, int w) { int f = F_PEQUENA; for (int j = h >= 36 ? 0 : h >= 29 ? 1 : h >= 22 ? 2 : 3; j < 4; j++) if (largura(f = ordem[j], t) <= w) break; return f; }
/* avisos da LG (faixa de baixo) e os botões deles */
static int textoAviso(u32 win, u32 gc, int x, int y, void *s, int n, u32 op) {
    u32 j[20] = { 0 }, m[20] = { 0 }; if (!(op & 0x2000000) || (InfoJanela(win, j), j[8] != AVISO && j[8] != SEM_SINAL && j[8] != BOTAO)) return 0;
    if (j[8] == BOTAO && (InfoJanela(j[1], m), m[8] != AVISO && m[8] != SEM_SINAL)) return 0;
    int icone, w = 0, h = 0, l; const u16 *t = limpo(s, n, &icone); if (!t || icone) return 0;
    TamanhoTexto(gc, s, n, op, &w, &h, &l); t = frase(t); u32 c = corGC, cor = (c & 255) << 16 | (c & 0xff00) | (c >> 16 & 255);
    if (j[8] == BOTAO) return carimbar(win, 0, 0, F_MEDIA, t, x + w / 2, y, 1, cor, 0);
    int cabe = j[8] == AVISO ? LARG - 24 - 2 * x : w * 21 / 20;      /* o aviso tem 12 px de folga de cada lado */
    if (j[8] == AVISO && largura(F_PEQUENA, t) > cabe) return 0;
    static u32 miuda; static int yMiuda; int f = ajustar(t, h, cabe);      /* uma linha encolheu: as de baixo acompanham */
    if (win == miuda && y > yMiuda && h < 29) f = F_PEQUENA; else if (j[8] == AVISO) miuda = f == F_PEQUENA && h >= 22 ? win : 0, yMiuda = y;
    return carimbar(win, 0, 0, f, t, x, y, 0, cor, 0);
}
/* nas telas cheias o texto sai com as nossas letras: desenhado em branco no preto, e o brilho vira transparência */
static int textoCheio(u32 win, u32 gc, int x, int y, void *s, int n, u32 op) {
    int w = 0, h = 0, l, i = temPele(win) - 1, icone, canais = pele[i].cheia == CHEIA_CANAIS, trat = pele[i].trat, filha = trat != LISTA && (pele[i].x || pele[i].y); const u16 *q = s;
    if (termos(trat) && !filha && y < 140) {                     /* título dos termos: a LG o põe sobre a borda do nosso cartão */
        TamanhoTexto(gc, s, n, op, &w, &h, &l); const u16 *t = h >= 36 ? limpo(q, n, &icone) : 0;
        if (t) return carimbar(win, 0, 0, F_GRANDE, frase(t), BORDA, 86, 0, TINTA, 0);
    }
    if (!(op & 0x2000000)) return 0;
    if (pele[i].trat == REDE_CONECTANDO) { for (int j = 0; !filha && j < n && q[j]; j++) soma = soma * 31 + q[j]; if (soAnimacao) return 1; }
    TamanhoTexto(gc, s, n, op, &w, &h, &l);
    const u16 *t = limpo(q, n, &icone); if (!t) return 0;
    t = frase(t); int X = pele[i].x + x, Y = pele[i].y + y, f = F_PEQUENA, anc = 0, foco = x >= pilula.x0 && x < pilula.x1 && y >= pilula.y0 && y <= pilula.y1;
    static const u16 share[] = u"Screen Share"; if (pele[i].cheia == CHEIA_SHARE && x == 14 && y < 90) t = share;
    u32 c = corGC & 0xffffff, cor = corClara(corGC) & 0xffffff; cor = (cor & 255) << 16 | (cor & 0xff00) | cor >> 16;
    if (c == 0xffffff) cor = foco || filha ? BRANCO : TINTA; else if (c == 0xcccccc && pele[i].trat == REDE_AJUDA) cor = BRANCO;      /* "ou", sobre a bolinha escura */
    if (c == 0xdcdcdc && pele[i].trat == REDE_TIPO) cor = BRANCO;      /* sobre o quadro escuro */
    if (pele[i].cheia == CHEIA_SHARE) cor = (c & 255) << 16 | (c & 0xff00) | c >> 16;
    if (trat == GUIA && (foco || (y > 236 && y < 272))) cor = BRANCO;      /* linha em foco; etiqueta escura com a hora */
    else if (foco && c != 0xffffff) cor = 0xa9aeb8;                   /* canal excluído, com o foco em cima */
    if (trat == LISTA && !foco && (c & 255) > (c >> 16) + 100) cor = 0x5a4bee;      /* canal no ar: amarelo da LG */
    if (filha && c != 0xffffff) cor = c == 0x4d4d4d ? APAGADO : TINTA;      /* botão desligado; botão sem foco */
    if (pele[i].eu == TERMOS_TEXTO) f = F_PEQUENA, cor = TINTA;
    else if (pele[i].eu == MARCAR) X += 8, f = largura(F_MEDIA, t) < 340 ? F_MEDIA : F_PEQUENA, cor = c == 0xffffff ? 0x5a4bee : TINTA;
    else if (filha) X += w / 2, anc = 1, f = F_MEDIA;                 /* botões */
    else if (x == 14 && y < 90) f = F_GRANDE, X = trat == LISTA ? pele[i].x + 28 : BORDA, Y = trat == GUIA ? 62 : 86, cor = TINTA;
    else if (y < RODAPE) {
        int meio = X + w / 2; anc = !canais && meio > 620 && meio < 660 && (w > 300 || pele[i].trat != A_BUSCA);
        f = ajustar(t, h, (anc ? w * 9 / 8 : w * 21 / 20) + 12 * canais);
        if (anc) X = meio; else if (x < 120 && trat != GUIA && trat != LISTA) X += BORDA - 14 + 14 * (programador(pele[i].trat) && y > 130);
        if (programador(pele[i].trat) && y > 130 && y < 200) f = F_PEQUENA;      /* nomes das colunas */
        if (trat == GUIA && f == F_PEQUENA && largura(f, t) > w + 2) f = F_MINI;      /* "TV Digital" e o número são textos vizinhos */
        if (trat == ENTRADAS) f = F_MEDIA, X = pele[i].x + x;
        if ((pele[i].trat == REDE_IP || pele[i].trat == REDE_ESTADO) && y > 240) f = F_PEQUENA, X = pele[i].x + x, anc = 0;      /* tabelas: tudo do mesmo tamanho e alinhado à esquerda */
    } else if (x < 120 && !deCasa(trat)) X += BORDA - 14;
    return carimbar(win, pele[i].x, pele[i].y, f, t, X, Y, anc, cor, icone);
}
static int textoNosso(u32 win, u32 gc, int x, int y, void *s, int n, u32 op) {
    if (cheia(win) ? textoCheio(win, gc, x, y, s, n, op) : !temPele(win) && textoAviso(win, gc, x, y, s, n, op)) return 1;
    if (temPele(win) && cheia(win) != CHEIA_SHARE) { int w = 0, h, b; TamanhoTexto(gc, s, n, op, &w, &h, &b); x = ajustarX(win, x, w);
        /* há telas que escolhem o branco antes de pintar o foco: quem decide é onde o texto cai */
        if ((corGC & 0xffffff) == 0xffffff) corLG(gc, x >= pilula.x0 && x < pilula.x1 && y >= pilula.y0 && y <= pilula.y1 ? corGC : 0xff000000 | TINTA);
    }
    return textoLG(win, gc, x, y, s, n, op);
}
static int risco(u32 win, u32 gc, int x, int y, int w, int h) {
    if (deCasa(cheia(win) ? pele[temPele(win) - 1].trat : 0) && y < 20 && h < 6) return 1;      /* risco acima do título */
    if (raiz(win)) { x = mx(x, 20); w = mn(w, DIREITA - x); if (w <= 0) return 1; }
    return riscoLG(win, gc, x, y, w, h);
}
static int (*preencherLG)(u32, u32, int, int, int, int);
static int preencher(u32 win, u32 gc, int x, int y, int w, int h) {
    u32 c = corGC & 0xffffff; int nossa = cheia(win) != CHEIA_SHARE && temPele(win);
    if (nossa && cheia(win)) {
        if (soAnimacao && !pele[temPele(win) - 1].x) return 1;
        if (pele[temPele(win) - 1].trat == GUIA) {                /* ABGR: fundo, ficha do programa, canais, grade */
            if (c == 0x080000) { pedaco(win, x, y, w, h, 0); colar(win); return 1; }
            u32 n = c == 0x121010 ? 0xfff5f2f0 : c == 0x352e2c ? 0xfffbf9f8 : c == 0x312a2a ? 0xffffffff : 0;
            if (n) { corLG(gc, n); int r = preencherLG(win, gc, x, y, w, h); corLG(gc, corGC); return r; }
        }
        if (c == 0x313131 && h < 6) return 1;                     /* riscos do título */
        if (c == 0 || c == 0x262626 || c == 0x1a1a1a) { pedaco(win, x, y, w, h, 0); colar(win); return 1; }
        if (c == 0x7d7d7d) { corLG(gc, 0xffd4cfcb); int r = preencherLG(win, gc, x, y, w, h); corLG(gc, corGC); return r; }      /* trilho da barra de progresso */
        if (c == (ROSA_B << 16 | ROSA_G << 8 | ROSA_R) && h > 20) {
            pilula = (Ret){ x, y, x + w, y + h }; pedaco(win, x, y, w, h, 0); if (x < 120 && pele[temPele(win) - 1].trat != LISTA) pilula.x0 = mx(x, BORDA - 14); else if (x >= 120) pilula = crescer(pilula, -4);
            pintarPilula(win); colar(win); sobreFoco = 1; return 1;
        }
    }
    if (nossa) {
        if (c == 0x1a1a1a || c == 0x101010) { pedaco(win, x, y, w, h, 0); colar(win); return 1; }
        if (c == 0xffffff) { corLG(gc, 0xffff5c6a); int r = preencherLG(win, gc, x, y, w, h); corLG(gc, corGC); return r; }   /* parte cheia das barras */
        if (c == (ROSA_B << 16 | ROSA_G << 8 | ROSA_R) && h > 20) {
            if (raiz(win) && x < 76 && y < 120) return 1;
            x = ajustarX(win, x, w); if (raiz(win)) w = mn(w, DIREITA - x);
            pedaco(win, x, y, w, h, 0); pilula = (Ret){ x, y, x + w, y + h };
            pintarPilula(win); colar(win); sobreFoco = 1; return 1;
        }
    }
    if ((c != 0x666666 && c != 0x686868 && c != 0x696969) || h < 20) return preencherLG(win, gc, x, y, w, h);      /* cinzas das janelas pequenas da LG */
    if (pedacoCartao(win, (Ret){ x, y, x + w, y + h })) return 1;
    if (w >= 400 && h >= 60 && novoCartao(win, w == LARG ? &(Area){ 12, y, LARG - 24, h - 12 } : &(Area){ x, y, w, h })) return 1;                                  /* faixa inteira: PIN, perguntas de sim ou não */
    corLG(gc, 0xff2f2925); int r = preencherLG(win, gc, x, y, w, h); corLG(gc, corGC); return r;
}
/* imagens claras da LG (setas, marcas) viram escuras no painel claro; as roxas ficam como estão */
static u32 escurecer(u32 p) {
    int a = p >> 24, r = p >> 16 & 255, g = p >> 8 & 255, b = p & 255; if (!a) return p;
    int v = mn(255, (r + g + b) / 3), n = 0xd4 - (0xd4 - 0x1c) * v / 255; return (u32)a << 24 | n << 16 | n << 8 | n;
}
/* telas de rede: os fundos escuros da LG (botões, tabelas) viram claros */
static u32 clarear(u32 p) {
    int a = p >> 24, r = p >> 16 & 255, g = p >> 8 & 255, b = p & 255; if (!a || mx(r, mx(g, b)) - mn(r, mn(g, b)) > 14) return p;
    u32 c = g < 0x0c ? 0xd6d8dd : g < 0x20 ? 0xf8f9fb : g < 0x30 ? 0xe9ebef : g < 0x40 ? 0xd9dce3 : g < 0x58 ? 0xffffff : g < 0x80 ? 0xf8f9fb : 0xe2e5ea; return (u32)a << 24 | c;
}
static u32 marcado(u32 p) { return p >> 24 > 128 && (p >> 8 & 255) > 0x90 ? (p & 0xff000000) | TINTA : clarear(p); }      /* o "aceito" precisa ser visto sem foco */
static u32 semPreto(u32 p) { return p >> 24 == 255 && !(p & 0xf0f0f0) ? 0 : p; }      /* ilustração com fundo preto */
static u32 semAmarelo(u32 p) { return (p & 0xff000000) | 0x5a4bee; }
static int (*desenharLG)(u32, u32, u32, int, int, int, int);
static int desenharImagem(u32 win, u32 gc, u32 img, int x, int y, int w, int h) {
    if (mudo) return 1;
    if (!temPele(win) || cheia(win) == CHEIA_SHARE) return desenharLG(win, gc, img, x, y, w, h);
    if (cheia(win) && (img == 0xe65b90 || img == 0xe65ba0)) { pedaco(win, x, y, 24, 24, 0); simbolo(&S_CERTO, pele[temPele(win) - 1].x + x + 11, pele[temPele(win) - 1].y + y + 11, img == 0xe65b90 ? 0x6a5cff : APAGADO, 255); colar(win); return 1; }
    if (cheia(win) == CHEIA_CANAIS && x < 120) x += x < 40 ? BORDA - 14 : BORDA - 4;      /* bolinha e setas da coluna da esquerda */
    u32 trat = cheia(win) ? pele[temPele(win) - 1].trat : 0; int rede = trat >= 0x7fd870 && trat != REDE_AJUDA, casa = deCasa(trat);
    if (trat == REDE_CONECTANDO && soAnimacao) { if (win != animada) return 1; u32 id = ImagemDe(img, 0, w, h), *im = id ? AcharImagem(id) : 0, *c = im ? (u32 *)im[3] : 0; if (c) { pedaco(win, x, y, c[0], c[1], 0); colar(win); } }
    if (cheia(win) && !rede && !casa && !(cheia(win) == CHEIA_CANAIS && y >= 160 && y < RODAPE)) return desenharLG(win, gc, img, x, y, w, h);      /* só os ícones claros da lista de canais escurecem */
    if (img == 0xe686e0 || img == 0xe686c0) return 1;            /* lista de redes e quadro do tipo de conexão: já estão no fundoCheio */
    u32 id = ImagemDe(img, 0, w, h), *im = id ? AcharImagem(id) : 0, *c = im ? (u32 *)im[3] : 0;
    if (c && c[0] == 50 && c[1] == 26 && c[3] == 32 && c[17]) {     /* liga/desliga: a posição da bolinha diz o estado */
        int lado[2] = { 0 }, claro = 0;
        for (int i = 8; i < 42; i++) { u32 q = ((u32 *)(c[17] + 13 * c[4]))[i]; int v = (q & 255) + (q >> 8 & 255) + (q >> 16 & 255); claro = mx(claro, v); lado[i > 24] += v; }
        int roxo = 0; for (int i = 28; i < 42; i++) { u32 q = ((u32 *)(c[17] + 13 * c[4]))[i]; roxo |= (q & 255) > (q >> 8 & 255) + 60; }
        x = ajustarX(win, x - 8, 66) + 8; int foco = x >= pilula.x0 - 4 && x < pilula.x1 && y >= pilula.y0 - 2 && y < pilula.y1;
        pedaco(win, x, y, 50, 26, 0);
        if (foco) pintarPilula(win);
        int i = temPele(win) - 1; chave(pele[i].x + 1 + x, pele[i].y + y + 13, roxo || lado[1] > lado[0], foco, claro > 0x180 ? 255 : 110); colar(win); return 1;
    }
    if (c) x = ajustarX(win, x, w > 0 ? w : (int)c[0]);
    if (raiz(win) && x < 76 && y < 120) { pedaco(win, 0, 0, 76, 130, img != IMG_VOLTAR); colar(win); return 1; }
    if (casa && c && c[1] < 6 && y < 20) return 1;
    if (!c || c[3] != 32 || !c[17] || (x >= pilula.x0 && x < pilula.x1 && y >= pilula.y0 - 2 && y < pilula.y1)) return desenharLG(win, gc, img, x, y, w, h);
    u32 cheios = 0; u32 (*troca)(u32) = escurecer;
    for (u32 i = 0; i < c[0] * c[1]; i++) {
        u32 q = ((u32 *)c[17])[i]; int r = q >> 16 & 255, g = q >> 8 & 255, b = q & 255; if (q >> 24 < 60) continue;
        if (q >> 24 > 200 && b > g + 60) {                        /* já é roxa */
            u32 m = ((u32 *)(c[17] + c[1] / 2 * c[4]))[c[0] / 2]; if (trat == REDE_IP && (m & 255) > (m >> 8 & 255) + 60) pilula = (Ret){ x, y, x + (int)c[0], y + (int)c[1] };      /* aba em foco: letras brancas */
            return desenharLG(win, gc, img, x, y, w, h);
        }
        if (trat == LISTA && g > 120 && r > b + 100) { troca = semAmarelo; continue; }
        if (casa && mx(r, mx(g, b)) - mn(r, mn(g, b)) > 60) return desenharLG(win, gc, img, x, y, w, h);      /* teclas coloridas */
        if (rede && mx(r, b) > g + 60) troca = semPreto;           /* ilustração colorida */
        cheios++;
    }
    if (rede && troca == escurecer && cheios * 10 > c[0] * c[1] * 6) troca = pele[temPele(win) - 1].eu == MARCAR ? marcado : clarear;
    u32 *copia = malloc(c[1] * c[4]), *px = (u32 *)c[17]; if (!copia) return 0;
    memcpy(copia, px, c[1] * c[4]); for (u32 i = 0; i < c[1] * c[4] / 4; i++) px[i] = troca(px[i]);
    DesenharImagemGr(win, gc, x, y, w, h, id); memcpy(px, copia, c[1] * c[4]); free(copia); return 1;
}

static int (*despacharLG)(u32, u32, void *);
static int despachar(u32 win, u32 msg, void *d) {
    u32 a = atual; int p = pintando; atual = win; pintando = msg == MSG_PAINT; if (pintando) sobreFoco = 0, pilula = (Ret){ 0 };
    if (pintando && !temPele(win)) {                             /* setas, listas e barras de volume são janelas filhas do submenu */
        u32 j[20] = { 0 }; InfoJanela(win, j); int p = temPele(j[1]); if (p && pele[p - 1].cheia == CHEIA_SHARE) p = 0; int q = p ? pele[p - 1].cheia : 0; Area z = { 0 }; if (!p && (q = telaCheia(j[8]))) GetWindowRect(win, &z);
        if (p ? 1 : q && (z.x1 == LARG || j[8] == ENTRADAS || j[8] == LISTA) && z.y1 == ALT) { int k = porPele(win, p ? pele[p - 1].tit : 0); if (k) pele[k - 1].cheia = q, pele[k - 1].trat = p ? pele[p - 1].trat : j[8], pele[k - 1].eu = j[8]; }
    }
    int k = pintando ? temPele(win) - 1 : -1, anima = k >= 0 && pele[k].trat == REDE_CONECTANDO;
    if (anima) { if (pele[k].x) soAnimacao = animada && botaoPronto == win; else { soAnimacao = animada == win; soma = 0; if (!soAnimacao) botaoPronto = 0; } } else if (pintando) animada = 0;
    int r = despacharLG(win, msg, d); atual = a; pintando = p;
    if (anima && !pele[k].x) animada = soma == somaAntes ? win : 0, somaAntes = soma; else if (anima && animada) botaoPronto = win;
    soAnimacao = 0;
    if (msg != MSG_DESTROY) return r;
    if (win == animada) animada = 0;
    tirarPele(win); for (int i = 0; i < MAXCARTAO; i++) if (cartoes[i].d == win) cartoes[i].d = 0;
    int usadas = 0; for (int i = 0; i < MAXPELE; i++) usadas |= pele[i].win;
    if (!trilho && !usadas && pixAjustes) DestroyPixMap(pixAjustes), pixAjustes = 0;      /* só fica na memória com os Ajustes abertos */
    return r;
}
/* ---- balão de ajuda ---- */
static int quebrar(int f, const u16 *t, int w, u16 linhas[][96], int max) {
    int n = 0;
    while (*t && n < max) {
        int i = 0, corte = 0, s = 0; while (*t == ' ') t++;
        for (; t[i] && t[i] != '\n' && i < 94; i++) { s += letra(f, t[i])->avanco; if (t[i] == ' ') corte = i; if (s >> 6 > w && corte) { i = corte; break; } }
        memcpy(linhas[n], t, i * 2); linhas[n++][i] = 0; t += i; if (*t == '\n') t++;
    }
    return n;
}
static const u16 *longo(const u8 *s, int l) {                   /* daLG para textos grandes */
    static u16 b[900]; int n = 0; if (!s) l = 0; limparLG(&s, &l);
    if (l > 1 && !s[1]) for (; n < mn(l / 2, 899); n++) b[n] = s[2 * n] | s[2 * n + 1] << 8; else for (; n < mn(l, 899) && s[n]; n++) b[n] = s[n];
    b[n] = 0; return b;
}
static int (*ajudaLG)(u32, u8 *, u32, u32 *);
static int ajudaNossa(u32 win, u8 *st, u32 msg, u32 *d) {
    if (msg != MSG_PAINT || !st) return ajudaLG(win, st, msg, d);
    static u16 l1[3][96], l2[14][96]; Area j; GetWindowRect(win, &j);
    int n1 = quebrar(F_MEDIA, longo(*(u8 **)(st + 40), *(int *)(st + 44)), 292, l1, 3), n2 = quebrar(F_PEQUENA, longo(*(u8 **)(st + 48), *(int *)(st + 52)), 292, l2, 14);
    int alt = 36 + n1 * 26 + n2 * 22, y = mx(14, mn(*(int *)(st + 28) - 8, ALT - 14 - alt)), x = mx(0, j.x);
    if (!comecar((Ret){ x, 0, x + j.x1, ALT }) || !n1 + !n2 == 2) return 0;
    Ret b = { x + 4, y, x + 340, y + alt };
    for (int i = R.y0; i < R.y1; i++) for (int k = R.x0; k < R.x1; k++) tela[i * LARG + k] = 0xfff4f5f7;
    for (int i = 0; i < n1; i++) texto(F_MEDIA, l1[i], b.x0 + 22, y + 33 + i * 26, 0, 0, TINTA, 255);
    for (int i = 0; i < n2; i++) texto(F_PEQUENA, l2[i], b.x0 + 22, y + 32 + n1 * 26 + i * 22, 0, 0, CINZA, 255);
    recortar(b, 22, 12); mostrar(win); return 0;
}
