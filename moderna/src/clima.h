/* Tempo na tela inicial. Open-Meteo (open-meteo.com, dados CC BY 4.0): sem cadastro e por HTTP simples, que a TV antiga entende.
 * Só sai da TV a posição escrita aqui. Para outra cidade, troque as quatro linhas. */
#include <netdb.h>
#include <sys/socket.h>
#include <sys/time.h>
#define CIDADE "Cabo Frio"
#define LATITUDE "-22.88"
#define LONGITUDE "-42.02"
#define FUSO "America%2FSao_Paulo"

typedef struct { u16 ano; u8 mes, dia, hora, min, seg, _; } Hora;
static volatile int climaPronto, graus, codigo, maxima, minima, acerto;      /* acerto: segundos entre o relógio da TV e a hora da cidade */

static time_t segundos(const Hora *h) { struct tm t = { .tm_year = h->ano - 1900, .tm_mon = h->mes - 1, .tm_mday = h->dia, .tm_hour = h->hora, .tm_min = h->min, .tm_sec = h->seg }; return timegm(&t); }
static int horaDaTV(Hora *h) { memset(h, 0, sizeof *h); return !GetCurrentTime(h) && h->ano >= 2017 && h->mes >= 1 && h->mes <= 12; }
/* hora da cidade: a da TV, corrigida se o fuso dela estiver errado */
static int horaLocal(Hora *h) {
    if (!horaDaTV(h)) return 0;
    time_t s = segundos(h) + acerto; struct tm t; if (!gmtime_r(&s, &t)) return 0;
    *h = (Hora){ t.tm_year + 1900, t.tm_mon + 1, t.tm_mday, t.tm_hour, t.tm_min, t.tm_sec, 0 }; return 1;
}
static int numero(const char *bloco, const char *nome, int *v) {      /* "nome":27.2 ou "nome":[27.2] */
    const char *p = strstr(bloco, nome); if (!p) return 0;
    p += strlen(nome); if (*p == '[') p++;
    char *f; double d = strtod(p, &f); if (f == p || !(d > -90 && d < 100)) return 0;
    *v = lround(d); return 1;
}
static int lerClima(const char *b) {
    const char *a = strstr(b, "\"current\":{"), *d = strstr(b, "\"daily\":{"); int g, c, x, n; if (!a || !d) return 0;
    if (!numero(a, "\"temperature_2m\":", &g) || !numero(a, "\"weather_code\":", &c) || !numero(d, "\"temperature_2m_max\":", &x) || !numero(d, "\"temperature_2m_min\":", &n)) return 0;
    Hora tv, l = { 0 }; int q[5]; const char *t = strstr(a, "\"time\":\"");
    if (t && sscanf(t + 8, "%4d-%2d-%2dT%2d:%2d", q, q + 1, q + 2, q + 3, q + 4) == 5 && horaDaTV(&tv)) {
        l.ano = q[0]; l.mes = q[1]; l.dia = q[2]; l.hora = q[3]; l.min = q[4];
        acerto = lround((segundos(&l) + 450 - segundos(&tv)) / 1800.) * 1800;      /* o serviço dá a hora de 15 em 15 min; fusos andam de 30 em 30 */
    }
    graus = g; codigo = c; maxima = x; minima = n; climaPronto = 1; return 1;
}
static int buscarClima(void) {
    static const char pedido[] = "GET /v1/forecast?latitude=" LATITUDE "&longitude=" LONGITUDE "&current=temperature_2m,weather_code&daily=temperature_2m_max,temperature_2m_min&forecast_days=1&timezone=" FUSO
        " HTTP/1.0\r\nHost: api.open-meteo.com\r\nConnection: close\r\n\r\n";
    struct addrinfo q = { .ai_family = AF_INET, .ai_socktype = SOCK_STREAM }, *e = 0; char b[4096]; int n = 0, k, ok = 0;
    if (getaddrinfo("api.open-meteo.com", "80", &q, &e)) return 0;
    int s = socket(AF_INET, SOCK_STREAM | SOCK_CLOEXEC, 0); struct timeval t = { 10, 0 };
    if (s >= 0) {
        setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &t, sizeof t); setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, &t, sizeof t);
        if (!connect(s, e->ai_addr, e->ai_addrlen) && send(s, pedido, sizeof pedido - 1, MSG_NOSIGNAL) == sizeof pedido - 1) {
            while (n < (int)sizeof b - 1 && (k = recv(s, b + n, sizeof b - 1 - n, 0)) > 0) n += k;
            b[n] = 0; ok = !strncmp(b, "HTTP/1.", 7) && !strncmp(b + 8, " 200", 4) && lerClima(b);
        }
        close(s);
    }
    freeaddrinfo(e); return ok;
}
static const char *ceu(int en) {                                /* códigos WMO */
    static const struct { u8 ate; const char *p, *e; } c[] = { { 0, "c\351u limpo", "clear" }, { 1, "poucas nuvens", "mostly clear" }, { 2, "parcialmente nublado", "partly cloudy" }, { 3, "nublado", "cloudy" },
        { 48, "neblina", "fog" }, { 57, "garoa", "drizzle" }, { 67, "chuva", "rain" }, { 77, "neve", "snow" }, { 82, "pancadas de chuva", "showers" }, { 86, "neve", "snow" }, { 99, "trovoada", "thunderstorm" } };
    for (u32 i = 0; i < sizeof c / sizeof *c; i++) if (codigo <= c[i].ate) return en ? c[i].e : c[i].p;
    return "";
}
