#include "release.h"
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/mman.h>
#include <stdarg.h>
static void logar(const char *f, ...) { FILE *o = fopen("/tmp/moderna.log", "a"); if (!o) return; va_list a; va_start(a, f); vfprintf(o, f, a); va_end(a); fclose(o); }
static int (*original)(u32, Estado *, u32, u32 *);
static int tratador(u32 w, Estado *e, u32 msg, u32 *d) {
    if (msg != MSG_PAINT) { logar("msg %u d0=%u\n", msg, d ? d[0] : 0); return original(w, e, msg, d); }
    u32 *p = GetPixmapAddr(HOME_PIXMAP);
    logar("paint pix=%x addr=%p n=%u\n", HOME_PIXMAP, p, e->n);
    for (u32 i = 0; i < e->n; i++) { Item *t = &e->itens[i]; logar("%2u app=%llu sis=%u txt=%u abrir=%p cor=%u,%u,%u '%s' %s\n", i, t->app, t->sistema, t->textoId, t->abrir, t->r, t->g, t->b, t->titulo, t->icone); }
    if (p) for (int y = 0; y < 720; y++) for (int x = 0; x < 1280; x++) p[y * 1280 + x] = 0xff000000u | (x / 5) << 16 | (y / 3) << 8 | (x < 640 ? 0xff : 0);
    if (p) for (int y = 100; y < 300; y++) for (int x = 100; x < 300; x++) p[y * 1280 + x] = 0x80ffffff;
    CopyRegion(w, GetGC(), 0, 0, 1280, 720, HOME_PIXMAP, 0, 0, 0x11000000);
    return 0;
}
static void gravar(u32 end, const u32 *v, int n) {
    u32 pg = end & ~4095u;
    mprotect((void *)pg, 8192, PROT_READ | PROT_WRITE | PROT_EXEC);
    memcpy((void *)end, v, n * 4);
    __builtin___clear_cache((char *)end, (char *)end + n * 4);
}
__attribute__((constructor)) static void iniciar(void) {
    char exe[64] = ""; if (readlink("/proc/self/exe", exe, 63) < 0 || strcmp(exe, "/mnt/lg/lgapp/RELEASE")) return;
    u32 *h = (u32 *)A_WINHANDLER;
    logar("carregada em RELEASE: %08x %08x altura=%08x\n", h[0], h[1], *(u32 *)A_CREATE_ALTURA);
    u32 *t = mmap(0, 4096, PROT_READ | PROT_WRITE | PROT_EXEC, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    t[0] = h[0]; t[1] = h[1]; t[2] = 0xe51ff004; t[3] = A_WINHANDLER + 8;
    __builtin___clear_cache((char *)t, (char *)(t + 4));
    original = (void *)t;
    u32 salto[2] = { 0xe51ff004, (u32)tratador }; gravar(A_WINHANDLER, salto, 2);
    u32 alt = 0xe3006000 | 720; gravar(A_CREATE_ALTURA, &alt, 1);   /* movw r6,#720 */
}
