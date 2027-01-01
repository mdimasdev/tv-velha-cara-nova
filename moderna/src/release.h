/* Endereços fixos do RELEASE 05.00.06 (ARM, sem PIE), tirados do RELEASE.sym do próprio firmware. */
#include <stdint.h>
#include <stddef.h>
typedef uint32_t u32; typedef int32_t i32; typedef uint8_t u8; typedef uint16_t u16; typedef uint64_t u64;

#define FN(addr, ret, ...) ((ret (*)(__VA_ARGS__))(addr))

#define A_CREATE_ALTURA   0x5e8854            /* movw r6,#307 em UI_HOTKEY_CreateHomemenuWin */
#define A_CREATE_PAI      0x5e8874            /* mov r0,#0x30000004: janela-mãe que ocupa só a faixa de baixo */
#define A_WINHANDLER      0x5ea33c            /* _HOTKEY_HOMEMENU_WinHandler */
#define A_MENULANG_US_KOR 0xc59f2c            /* {'kor', texto 0x277} em STRMAP_MENULANG_US */

#define HOME_WIN          (*(u32 *)0x01057c50)
#define HOME_PIXMAP       (*(u32 *)0x01057c5c)

#define CreateHomemenuWin FN(0x5e87e8, u32, void)
#define HomeWinOnEnter    FN(0x5e9e10, int, u32, void *)
#define DestroyWindow     FN(0x548618, int, u32)
#define InvalidateWindow  FN(0x549314, int, u32, int)
#define SetRefreshTimer   FN(0x546068, int, u32, u32, int, int, u32)
#define GetGC             FN(0x53ad14, u32, void)
#define GetPixmapAddr     FN(0x563664, void *, u32)
#define CopyRegion        FN(0x564880, int, u32, u32, int, int, int, int, u32, int, int, u32)
#define DestroyAllWindows FN(0x5488b8, int, void)
#define SetPeriodicTimer  FN(0x546044, int, u32, u32, int, int, u32)
#define SetGCMode         FN(0x53acb4, void, u32, int)
#define DrawDecodedImage  FN(0x539f2c, int, u32, u32, u32, int, int, int, int)
#define GetString         FN(0x574518, Texto *, u32)
#define GetLanguage       FN(0x35f074, u32, void)
#define NumEntradas       FN(0x4e3b20, u8, void)
#define InfoEntrada       FN(0x4e4144, int, u8, u32 *)
#define NomeEntrada       FN(0x6300c0, Texto *, u32)
#define EntradaAtual      FN(0x4e40b4, u8, u32)
#define TrocarEntrada     FN(0x7ee9d8, int, u32)
#define AppAberto         FN(0x201100, int, void)
#define A_REQUESTMSGBOX   0x54f294            /* UI_SVC_WIDGET_RequestMsgBox */
#define A_TEXTO_COREANO   0x53b720            /* daqui em diante, fora do coreano: dois acentos seguidos ("çõ") viravam um ideograma */
#define A_LOADIMAGE       0x498b58            /* GrLoadImageFromBuffer */
#define AcharImagem       FN(0x49f764, u32 *, u32)
#define A_SETFOREGROUND   0x497ab4            /* GrSetGCForeground */
#define PidDoServico      FN(0x1e4640, int, const char *, int *)
#define IniciarServico    FN(0x1e47c0, int, const char *)
#define TemInternet       FN(0x7fb248, u8, void)
#define CriarThread       FN(0x1e3350, int, unsigned long *, void *, void *(*)(void *), void *)   /* pthread_create do próprio RELEASE: a do compilador é nova demais para a TV */
#define SoltarThread      FN(0x1e5de0, int, unsigned long)
#define GetCurrentTime    FN(0x6a1478, int, void *)

/* Ajustes */
#define CreatePixMap      FN(0x564890, u32, int, int, int, int, int)
#define DestroyPixMap     FN(0x564ad4, int, u32)
#define GetRegionState    FN(0x563e8c, u32, void *, int)
#define BarraY            FN(0x631740, int, void)
#define BarraImagemY      FN(0x631860, int, void)
#define A_TRILHO          0x633d28            /* _MENU_SETUP_WinHandler */
#define A_LISTA           0x638e98            /* _MENU_SUBSETUP_WinHandler */
#define GetWindowRect     FN(0x549ae0, int, u32, void *)
#define IsValidWindow     FN(0x546bfc, int, u32)
#define ImagemDe          FN(0x5740a4, u32, u32, int, int, int)     /* UI_RESOURCES_GetGrImageID */
#define IMG_VOLTAR        0xe67030
#define A_DESPACHAR       0x547180            /* UI_SVC_WINDOW_WinHandler */
#define A_QUADRO_1        0x637724            /* _3RD_SUBSETUP_DrawBGFrame */
#define A_QUADRO_2        0x6314c4            /* UI_MENU_DrawThirdSetupMenuBackgroundNew */
#define A_PREENCHER       0x498424            /* GrFillRect */
#define InfoJanela        FN(0x546d20, int, u32, void *)            /* UI_SVC_WINDOW_GetWindowInfo: 80 bytes */
#define A_MOLDURA         0x5391a4            /* UI_SVC_DRAWUTIL_DrawPopupFrame */
#define A_CAIXA_IMAGENS   0x538ed0            /* UI_SVC_DRAWUTIL_DrawImageBox */
#define ParaTela          FN(0x549b40, void, u32, void *, void *)   /* UI_SVC_WINDOW_WindowToScreenRect */
#define DesenharImagemGr  FN(0x498c70, void, u32, u32, int, int, int, int, u32)   /* GrDrawImageToFit */
#define A_GRRECT          0x4983ac            /* GrRect */
#define A_GRTEXT          0x4995f8            /* GrText */
#define TamanhoTexto      FN(0x495740, int, u32, void *, int, u32, int *, int *, int *)   /* GrGetGCTextSize */
#define A_DRAWIMAGE       0x5382dc            /* UI_SVC_DRAWUTIL_DrawImage */
#define A_AJUDA           0x690ec8            /* _MENU_HELP_WinHandler */
#define A_LISTA_IMAGEM    0x63e2bc            /* _MENU_3RD_PICTURE_SUBSETUP_WinHandler */

enum { MSG_DESTROY = 2, MSG_PAINT = 3, MSG_FOCO = 4, MSG_DESFOCO = 5, MSG_KEY = 16, MSG_TIMER = 32, MSG_APPS = 499 };
enum { K_MENU = 139, K_OK = 28, K_UP = 103, K_LEFT = 105, K_RIGHT = 106, K_DOWN = 108, K_BACK = 412 };

typedef struct { void *p; i32 n; } Texto;

typedef struct {
    Texto nome; u32 estado; u8 _1[92 - 12]; char icone[256]; char titulo[68]; u64 app;
    u32 imagem; u8 _2[1004 - 428]; u32 sistema; void *abrir; u32 textoId; u32 r, g, b; u32 _3;
} Item;
_Static_assert(offsetof(Item, icone) == 92 && offsetof(Item, titulo) == 348 && offsetof(Item, app) == 416 &&
               offsetof(Item, sistema) == 1004 && offsetof(Item, r) == 1016 && sizeof(Item) == 1032, "Item");

typedef struct {
    u32 _0[2]; u32 napps, foco, focoAnt, primeiro, _1, paginas, _2, visiveis, n, mover, excluir, _3[2]; Item *itens;
} Estado;
_Static_assert(offsetof(Estado, n) == 40 && sizeof(Estado) == 64, "Estado");
