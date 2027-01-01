/* Páginas da LG (loja) no navegador da TV, o lb6wk: só um estilo e traduções por cima, nas páginas da própria LG.
 * YouTube e outros aplicativos ficam intactos. As funções são do WebKit do firmware; nos outros programas não existem (weak). */
#define PUB __attribute__((visibility("default")))
#define FRACA __attribute__((weak)) extern
FRACA unsigned long webkit_web_view_get_type(void);
FRACA void *g_object_new(unsigned long, const char *, ...);
FRACA void g_object_set(void *, const char *, ...);
FRACA unsigned long g_signal_connect_data(void *, const char *, void *, void *, void *, int);
FRACA const char *webkit_web_view_get_uri(void *);
FRACA void *webkit_web_view_get_settings(void *);
FRACA int webkit_web_view_get_load_status(void *);
FRACA void webkit_web_view_execute_script(void *, const char *);
FRACA const char *webkit_network_request_get_uri(void *);
FRACA void webkit_network_request_set_uri(void *, const char *);
static int paginaLG(const char *u) {
    if (!u) return 0;
    const char *h = strstr(u, "://"); if (!h) return 0;
    h += 3; int n = strcspn(h, "/:?#");
    static const char *const d[] = { ".lgappstv.com", ".lgtvsdp.com", ".lgsmarttv.com" };
    for (int i = 0; i < 3; i++) { int k = strlen(d[i]); if (n > k && !strncmp(h + n - k, d[i], k)) return 1; }
    return 0;
}
static int emPortugues;
static void carregou(void *v, void *p, void *x) {
    (void)p; (void)x; int s = webkit_web_view_get_load_status(v), lg = paginaLG(webkit_web_view_get_uri(v));
    if (s == 1) g_object_set(webkit_web_view_get_settings(v), "user-stylesheet-uri", lg ? "file:///usr/share/moderna/loja.css" : 0, (void *)0);      /* 1 = começou a receber a página */
    if (s == 2 && lg && emPortugues) webkit_web_view_execute_script(v, "document.documentElement.lang='pt-BR'");
}
/* a TV pede a tradução "PT_US7", que a LG não tem (a loja cai no inglês); o português do Brasil está no mesmo servidor */
static void pedindo(void *v, void *quadro, void *rec, void *pedido, void *resp, void *x) {
    (void)v; (void)quadro; (void)rec; (void)resp; (void)x;
    static const char de[] = "/i18n/commonLang_PT_US7.js"; const char *u = webkit_network_request_get_uri(pedido), *p = paginaLG(u) ? strstr(u, de) : 0; char n[512];
    if (paginaLG(u) && strstr(u, "/i18n/commonLang_")) emPortugues = strstr(u, "/commonLang_PT_BR") || p;
    if (p && snprintf(n, sizeof n, "%.*s/i18n/commonLang_PT_BR.js%s", (int)(p - u), u, p + sizeof de - 1) < (int)sizeof n) webkit_network_request_set_uri(pedido, n);
}
PUB void *webkit_web_view_new(void);
PUB void *webkit_web_view_new(void) {                           /* igual à do WebKit, mais o aviso de página carregada */
    void *v = g_object_new(webkit_web_view_get_type(), 0);
    if (v) g_signal_connect_data(v, "notify::load-status", carregou, 0, 0, 0), g_signal_connect_data(v, "resource-request-starting", pedindo, 0, 0, 0);
    return v;
}
