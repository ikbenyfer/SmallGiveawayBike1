/* Xbox 360-versie (gemodde console, RGH/JTAG). Twee varianten uit dit ene bestand:
 * - libxenon (Free60): een .elf die XeLL start (zonder Xbox-kernel).
 * - xsdk (SGB_XSDK, github.com/xenosworks/xsdk, MIT): een default.xex die onder de Xbox-kernel draait en die je
 *   vanuit het dashboard, Aurora of XeXMenu start. Geen Microsoft-code of -SDK.
 * - Beeld: de game tekent met SWGL (software-OpenGL op de processor) en dit bestand kopieert het
 *   beeld naar het framebuffer van de Xenos-chip.
 * - Bestanden en saves: USB-stick (uda:/SmallGiveawayBike1/...).
 * - Controller: de eerste Xbox 360-controller. Geluid: eigen mixer (WAV + MP3 via minimp3) naar xenon_sound.
 * - Geen internet en geen online spelen. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <stdint.h>
#include <math.h>
#include <sys/stat.h>
#ifdef SGB_XSDK
#include <time.h>
#include <pthread.h>
#include "xsdk/kernel.h"
#include "xsdk/gpu.h"
#include "xsdk/present.h"
#include "xsdk/texture.h"
#include "xsdk/audio.h"
#include "xsdk/log.h"
#else
#include <xenos/xenos.h>
#include <console/console.h>
#include <usb/usbmain.h>
#include <input/input.h>
#include <xenon_sound/sound.h>
#include <xenon_soc/xenon_power.h>
#include <ppc/timebase.h>
#include <ppc/cache.h>
#include <diskio/ata.h>
#include <libfat/fat.h>
#endif
#include "../Render/platform.h"
#include "../Render/frontend.h"
#include "../Render/swgl.h"

#if defined(__has_include)
#if __has_include("minimp3.h")
#define MINIMP3_IMPLEMENTATION
#define MINIMP3_ONLY_MP3
#include "minimp3.h"
#define SGB_HAVE_MP3 1
#endif
#endif

#ifdef SGB_XSDK
/* game: = de map waar default.xex staat */
static char BASE[256] = "game:/save";
static char DATA[256] = "game:/data";
static pthread_mutex_t g_audioLock = PTHREAD_MUTEX_INITIALIZER;
#define ALOCK() pthread_mutex_lock(&g_audioLock)
#define AUNLOCK() pthread_mutex_unlock(&g_audioLock)
#else
static char BASE[256] = "uda:/SmallGiveawayBike1/save";
static char DATA[256] = "uda:/SmallGiveawayBike1/data";
#define ALOCK() ((void)0)
#define AUNLOCK() ((void)0)
#endif
static int RW = 640, RH = 360;   /* interne resolutie (wordt opgeschaald naar het tv-beeld) */

/* ------------------------------------------------------------------ hulpjes */

static uint32_t rd32le(const unsigned char *p) { return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24); }
static uint16_t rd16le(const unsigned char *p) { return (uint16_t)(p[0] | (p[1] << 8)); }

static int read_all(const char *path, char **data, long *len) {
    FILE *f = fopen(path, "rb");
    long n;
    if (!f) return 0;
    fseek(f, 0, SEEK_END);
    n = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (n < 0) { fclose(f); return 0; }
    *data = (char *)malloc((size_t)n + 1);
    if (!*data) { fclose(f); return 0; }
    if (n > 0 && fread(*data, 1, (size_t)n, f) != (size_t)n) { free(*data); *data = NULL; fclose(f); return 0; }
    (*data)[n] = 0;
    *len = n;
    fclose(f);
    return 1;
}

static void mkdirs(const char *path) {
    char tmp[256];
    size_t i;
    snprintf(tmp, sizeof(tmp), "%s", path);
    for (i = 5; tmp[i]; i++)
        if (tmp[i] == '/') { tmp[i] = 0; mkdir(tmp, 0777); tmp[i] = '/'; }
}

/* ------------------------------------------------------------------ logboek en tijd */

static FILE *g_logf;
void plat_log(const char *fmt, ...) {
    char b[1024];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(b, sizeof(b), fmt, ap);
    va_end(ap);
    printf("%s\n", b);
    if (!g_logf) { char p[300]; snprintf(p, sizeof(p), "%s/log.txt", BASE); g_logf = fopen(p, "w"); }
    if (g_logf) { fprintf(g_logf, "%s\n", b); fflush(g_logf); }
}

#ifdef SGB_XSDK
double plat_time(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (double)t.tv_sec + (double)t.tv_nsec * 1e-9;
}
#else
double plat_time(void) { return (double)mftb() / (double)PPC_TIMEBASE_FREQ; }
#endif
long plat_memory_kb(void) { return -1; }

/* ------------------------------------------------------------------ bestanden */

int plat_read_resource(const char *name, char **data, long *len) {
    char p[400];
    snprintf(p, sizeof(p), "%s/%s", DATA, name);
    return read_all(p, data, len);
}
int plat_read_file(const char *name, char **data, long *len) {
    char p[400];
    snprintf(p, sizeof(p), "%s/%s", BASE, name);
    return read_all(p, data, len);
}
int plat_write_file(const char *name, const char *data, long len) {
    char p[400];
    FILE *f;
    snprintf(p, sizeof(p), "%s/%s", BASE, name);
    mkdirs(p);
    f = fopen(p, "wb");
    if (!f) return 0;
    fwrite(data, 1, (size_t)len, f);
    fclose(f);
    return 1;
}
void plat_delete_file(const char *name) { char p[400]; snprintf(p, sizeof(p), "%s/%s", BASE, name); remove(p); }

/* .raw-plaatjes: int32 breedte, int32 hoogte (little endian, gemaakt op een pc) + RGBA */
int plat_load_image(const char *name, PlatImage *out) {
    char *d = NULL, n2[260];
    long len = 0, w, h;
    snprintf(n2, sizeof(n2), "%s.raw", name);
    if (!plat_read_resource(n2, &d, &len) || len < 8) return 0;
    w = (long)rd32le((unsigned char *)d); h = (long)rd32le((unsigned char *)d + 4);
    if (w <= 0 || h <= 0 || w * h * 4 + 8 > len) { free(d); return 0; }
    out->w = (int)w; out->h = (int)h;
    out->rgba = (uint8_t *)malloc((size_t)w * h * 4);
    if (!out->rgba) { free(d); return 0; }
    memcpy(out->rgba, d + 8, (size_t)w * h * 4);
    free(d);
    return 1;
}
void plat_free_image(PlatImage *img) { free(img->rgba); img->rgba = NULL; }

int plat_make_font(FontData *out, float size) {
    char *d = NULL, *p;
    long len = 0;
    int i;
    (void)size;
    if (!plat_load_image("font", &out->img)) return 0;
    if (!plat_read_resource("font.txt", &d, &len)) return 0;
    p = d;
    out->size = (float)strtod(p, &p); out->lineh = (float)strtod(p, &p);
    for (i = 0; i < 96; i++) {
        Glyph *g = &out->g[i];
        g->u0 = (float)strtod(p, &p); g->v0 = (float)strtod(p, &p); g->u1 = (float)strtod(p, &p); g->v1 = (float)strtod(p, &p);
        g->w = (float)strtod(p, &p); g->h = (float)strtod(p, &p); g->xoff = (float)strtod(p, &p); g->yoff = (float)strtod(p, &p);
        g->adv = (float)strtod(p, &p);
    }
    free(d);
    return 1;
}

/* ------------------------------------------------------------------ instellingen (settings.txt, zelfde als op de pc) */

#define MAXKEYS 256
static char keys[MAXKEYS][40];
static int vals[MAXKEYS], nkeys;

static void settings_load(void) {
    char *d = NULL, *line, *save = NULL;
    long len = 0;
    if (!plat_read_file("settings.txt", &d, &len)) return;
    for (line = strtok_r(d, "\r\n", &save); line && nkeys < MAXKEYS; line = strtok_r(NULL, "\r\n", &save)) {
        char *eq = strchr(line, '=');
        if (!eq) continue;
        *eq = 0;
        snprintf(keys[nkeys], sizeof(keys[0]), "%s", line);
        vals[nkeys++] = atoi(eq + 1);
    }
    free(d);
}
int plat_load_int(const char *key, int def) {
    int i;
    for (i = 0; i < nkeys; i++) if (strcmp(keys[i], key) == 0) return vals[i];
    if (strcmp(key, "quality") == 0) return 0;   /* standaard LOW: de 360 tekent op de processor */
    return def;
}
void plat_save_int(const char *key, int val) {
    int i;
    for (i = 0; i < nkeys; i++) if (strcmp(keys[i], key) == 0) { vals[i] = val; return; }
    if (nkeys < MAXKEYS) { snprintf(keys[nkeys], sizeof(keys[0]), "%s", key); vals[nkeys++] = val; }
}
void plat_save_flush(void) {
    static char buf[MAXKEYS * 48];
    int i, n = 0;
    for (i = 0; i < nkeys; i++) n += snprintf(buf + n, sizeof(buf) - (size_t)n, "%s=%d\n", keys[i], vals[i]);
    plat_write_file("settings.txt", buf, n);
}

/* ------------------------------------------------------------------ test, toetsen, netwerk (niet op de 360) */

int plat_autotest_requested(void) { return 0; }
void plat_autotest_done(void) {}
void plat_write_text(const char *name, const char *text) { plat_write_file(name, text, (long)strlen(text)); }
const char *plat_key_name(int code) { (void)code; return ""; }
int plat_http_start(const char *url) { (void)url; return -1; }
int plat_http_poll(int id, char **data, long *len) { (void)id; (void)data; (void)len; return -1; }

void plat_screenshot(const char *name, int w, int h) {
    int fw, fh, y;
    const uint8_t *px = swgl_pixels(&fw, &fh);
    char p[300], hdr[64];
    FILE *f;
    (void)w; (void)h;
    snprintf(p, sizeof(p), "%s/shots/%s.ppm", BASE, name);
    mkdirs(p);
    f = fopen(p, "wb");
    if (!f) return;
    snprintf(hdr, sizeof(hdr), "P6\n%d %d\n255\n", fw, fh);
    fputs(hdr, f);
    for (y = fh - 1; y >= 0; y--) {
        int x;
        for (x = 0; x < fw; x++) fwrite(px + ((size_t)y * fw + x) * 4, 1, 3, f);
    }
    fclose(f);
}

/* ------------------------------------------------------------------ geluid: eigen mixer, 48 kHz stereo */

typedef struct { int16_t *pcm; int frames, chans, rate; } Snd;
typedef struct { const Snd *s; double pos, step; float vol; int loop, on; } Chan;

#define NSFX 64
#define NLOOP 8
#define NCH 24
static Snd sfx[NSFX], loops[NLOOP], music, voice;
static Chan ch[NCH], loopch[NLOOP], musch, voich;
static int nsfx, nloops, audioOk, musicLoaded, musicOn;

static int load_wav(const char *name, Snd *s) {
    char *d = NULL;
    long len = 0, i = 12;
    int fmt = 0, bits = 0;
    memset(s, 0, sizeof(*s));
    if (!plat_read_resource(name, &d, &len) || len < 44 || memcmp(d, "RIFF", 4) || memcmp(d + 8, "WAVE", 4)) { free(d); return 0; }
    while (i + 8 <= len) {
        const unsigned char *c = (const unsigned char *)d + i;
        long sz = (long)rd32le(c + 4);
        if (!memcmp(c, "fmt ", 4) && sz >= 16) {
            fmt = rd16le(c + 8); s->chans = rd16le(c + 10); s->rate = (int)rd32le(c + 12); bits = rd16le(c + 22);
        } else if (!memcmp(c, "data", 4) && fmt == 1 && bits == 16 && s->chans >= 1) {
            long n = sz / 2, k;
            if (i + 8 + sz > len) n = (len - i - 8) / 2;
            s->pcm = (int16_t *)malloc((size_t)n * 2);
            if (!s->pcm) break;
            for (k = 0; k < n; k++) s->pcm[k] = (int16_t)rd16le(c + 8 + k * 2);   /* little endian -> big endian */
            s->frames = (int)(n / s->chans);
            break;
        }
        i += 8 + sz + (sz & 1);
    }
    free(d);
    return s->pcm != NULL;
}

static int load_mp3(const char *name, Snd *s) {
#ifdef SGB_HAVE_MP3
    static mp3dec_t dec;
    char *d = NULL;
    long len = 0, pos = 0, cap = 0, n = 0;
    mp3dec_frame_info_t info;
    mp3d_sample_t tmp[MINIMP3_MAX_SAMPLES_PER_FRAME];
    memset(s, 0, sizeof(*s));
    if (!plat_read_resource(name, &d, &len)) return 0;
    mp3dec_init(&dec);
    while (pos < len) {
        int got = mp3dec_decode_frame(&dec, (const uint8_t *)d + pos, (int)(len - pos), tmp, &info);
        if (info.frame_bytes <= 0) break;
        pos += info.frame_bytes;
        if (got > 0) {
            long need = (n + (long)got * info.channels);
            if (need > cap) {
                int16_t *np;
                cap = need * 2 + 65536;
                np = (int16_t *)realloc(s->pcm, (size_t)cap * 2);
                if (!np) break;
                s->pcm = np;
            }
            memcpy(s->pcm + n, tmp, (size_t)got * info.channels * 2);
            n += (long)got * info.channels;
            s->chans = info.channels; s->rate = info.hz;
        }
    }
    free(d);
    if (s->chans > 0) s->frames = (int)(n / s->chans);
    return s->frames > 0;
#else
    (void)name; memset(s, 0, sizeof(*s));
    return 0;
#endif
}

static void chan_start(Chan *c, const Snd *s, float vol, int loop, float rate) {
    c->s = s; c->pos = 0; c->vol = vol; c->loop = loop; c->on = s && s->pcm && s->frames > 0;
    c->step = c->on ? (double)s->rate / 48000.0 * (rate > 0 ? rate : 1.0f) : 1.0;
}

static void mix_chan(Chan *c, int32_t *acc, int frames) {
    int i;
    const Snd *s = c->s;
    if (!c->on || !s || c->vol <= 0.001f) return;
    for (i = 0; i < frames; i++) {
        long f = (long)c->pos;
        int32_t l, r;
        if (f >= s->frames) { if (c->loop) { c->pos -= s->frames; f = (long)c->pos; if (f >= s->frames) f = 0; } else { c->on = 0; return; } }
        if (s->chans == 2) { l = s->pcm[f * 2]; r = s->pcm[f * 2 + 1]; } else l = r = s->pcm[f];
        acc[i * 2] += (int32_t)(l * c->vol);
        acc[i * 2 + 1] += (int32_t)(r * c->vol);
        c->pos += c->step;
    }
}

#ifdef SGB_XSDK
/* xsdk: een eigen thread vult blokken van 256 samples, 6 kanalen float (big endian), 48 kHz */
static void *audio_feeder(void *arg) {
    static int32_t acc[XSDK_AUDIO_FRAME_SAMPLES * 2];
    (void)arg;
    for (;;) {
        float *fr = NULL;
        int i, c;
        NTSTATUS st = xsdk_audio_next_frame(1000, &fr);
        if (st == (NTSTATUS)0xC0000008) break;   /* STATUS_INVALID_HANDLE: gesloten */
        if (!NT_SUCCESS(st) || !fr) continue;
        memset(acc, 0, sizeof(acc));
        ALOCK();
        for (i = 0; i < NCH; i++) mix_chan(&ch[i], acc, XSDK_AUDIO_FRAME_SAMPLES);
        for (i = 0; i < nloops; i++) mix_chan(&loopch[i], acc, XSDK_AUDIO_FRAME_SAMPLES);
        if (musicOn) mix_chan(&musch, acc, XSDK_AUDIO_FRAME_SAMPLES);
        mix_chan(&voich, acc, XSDK_AUDIO_FRAME_SAMPLES);
        AUNLOCK();
        for (i = 0; i < XSDK_AUDIO_FRAME_SAMPLES; i++) {
            float l = (float)acc[i * 2] * (1.0f / 32768.0f), r = (float)acc[i * 2 + 1] * (1.0f / 32768.0f);
            if (l > 1.0f) l = 1.0f;
            if (l < -1.0f) l = -1.0f;
            if (r > 1.0f) r = 1.0f;
            if (r < -1.0f) r = -1.0f;
            fr[XSDK_AUDIO_FRONT_LEFT * XSDK_AUDIO_FRAME_SAMPLES + i] = l;
            fr[XSDK_AUDIO_FRONT_RIGHT * XSDK_AUDIO_FRAME_SAMPLES + i] = r;
        }
        for (c = 2; c < XSDK_AUDIO_CHANNELS; c++)
            for (i = 0; i < XSDK_AUDIO_FRAME_SAMPLES; i++) fr[c * XSDK_AUDIO_FRAME_SAMPLES + i] = 0.0f;
        xsdk_audio_queue_frame();
    }
    return NULL;
}
static void audio_pump(void) {}
static void audio_start(void) {
    pthread_t th;
    NTSTATUS st = xsdk_audio_open(0);
    if (!NT_SUCCESS(st)) { plat_log("xsdk_audio_open mislukt: 0x%08X", (unsigned)st); return; }
    if (pthread_create(&th, NULL, audio_feeder, NULL) != 0) { plat_log("geluidsthread mislukt"); return; }
    pthread_detach(th);
    audioOk = 1;
}
#else
static void audio_start(void) { xenon_sound_init(); audioOk = 1; }
static void audio_pump(void) {
    static int32_t acc[1024 * 2];
    static uint16_t out[1024 * 2];
    int guard = 0;
    if (!audioOk) return;
    while (xenon_sound_get_unplayed() < 48000 * 4 / 5 && guard++ < 16) {   /* ~200 ms vooruit */
        int i;
        memset(acc, 0, sizeof(acc));
        for (i = 0; i < NCH; i++) mix_chan(&ch[i], acc, 1024);
        for (i = 0; i < nloops; i++) mix_chan(&loopch[i], acc, 1024);
        if (musicOn) mix_chan(&musch, acc, 1024);
        mix_chan(&voich, acc, 1024);
        for (i = 0; i < 2048; i++) {
            int32_t v = acc[i];
            uint16_t u;
            if (v > 32767) v = 32767;
            if (v < -32768) v = -32768;
            u = (uint16_t)(int16_t)v;
            out[i] = (uint16_t)((u >> 8) | (u << 8));   /* xenon_sound wil little endian */
        }
        xenon_sound_submit(out, (int)sizeof(out));
    }
}
#endif

void plat_audio_init(const char *const *names, int n, const char *const *ln, int nl) {
    int i;
    char nm[96];
    for (i = 0; i < n && i < NSFX; i++) { snprintf(nm, sizeof(nm), "sfx_%s.wav", names[i]); load_wav(nm, &sfx[i]); }
    for (i = 0; i < nl && i < NLOOP; i++) { snprintf(nm, sizeof(nm), "sfx_%s.wav", ln[i]); load_wav(nm, &loops[i]); }
    nsfx = n < NSFX ? n : NSFX; nloops = nl < NLOOP ? nl : NLOOP;
    audio_start();
}

void plat_sfx(int id, float vol) {
    int i, best = 0;
    if (!audioOk || id < 0 || id >= nsfx || !sfx[id].pcm || vol <= 0.01f) return;
    ALOCK();
    for (i = 0; i < NCH; i++) { if (!ch[i].on) { best = i; break; } if (ch[i].pos > ch[best].pos) best = i; }
    chan_start(&ch[best], &sfx[id], vol * 0.8f, 0, 1.0f);
    AUNLOCK();
}

void plat_loop(int id, float vol, float rate) {
    Chan *c;
    if (!audioOk || id < 0 || id >= nloops || !loops[id].pcm) return;
    c = &loopch[id];
    ALOCK();
    if (vol <= 0.01f) { c->on = 0; AUNLOCK(); return; }
    if (!c->on) chan_start(c, &loops[id], vol, 1, rate);
    c->vol = vol;
    c->step = (double)loops[id].rate / 48000.0 * (rate > 0.05f ? rate : 1.0f);
    AUNLOCK();
}

void plat_music(int on) {
    if (!audioOk) return;
    if (on && !musicLoaded) {
        Snd m;
        musicLoaded = 1;
        if (load_mp3("music.mp3", &m)) { ALOCK(); music = m; chan_start(&musch, &music, 0.55f, 1, 1.0f); AUNLOCK(); }
    }
    ALOCK();
    musicOn = on;
    musch.vol = voich.on ? 0.22f : 0.55f;   /* zachter tijdens een stem */
    AUNLOCK();
}

void plat_voice(const char *key, float vol) {
    char nm[96];
    Snd v;
    ALOCK();
    voich.on = 0;
    free(voice.pcm);
    memset(&voice, 0, sizeof(voice));
    AUNLOCK();
    if (!audioOk || !key || vol <= 0.01f) return;
    snprintf(nm, sizeof(nm), "vo_%s.mp3", key);
    if (load_mp3(nm, &v)) { ALOCK(); voice = v; chan_start(&voich, &voice, vol > 1.0f ? 1.0f : vol, 0, 1.0f); AUNLOCK(); }
    else plat_log("stem niet geladen: %s", nm);
}

#ifdef SGB_XSDK
/* ------------------------------------------------------------------ beeld (xsdk) */

static int g_fbW, g_fbH, g_presentOk;
static uint32_t *g_rows;   /* het tv-beeld, lineair; xsdk zet het in tegels in de frontbuffer */
static XsdkTexture g_frameTex;

static void fb_init(void) {
    uint32_t w = 0, h = 0;
    NTSTATUS st = xsdk_gpu_open();
    if (!NT_SUCCESS(st)) { plat_log("xsdk_gpu_open mislukt: 0x%08X", (unsigned)st); return; }
    st = xsdk_present_open(XSDK_DISPLAY_720P, 2, 1, &w, &h);
    if (!NT_SUCCESS(st)) { plat_log("xsdk_present_open mislukt: 0x%08X", (unsigned)st); return; }
    g_fbW = (int)w; g_fbH = (int)h;
    st = xsdk_texture_init(&g_frameTex, XSDK_FORMAT_A8R8G8B8, w, h, 1, true);
    if (!NT_SUCCESS(st)) { plat_log("xsdk_texture_init mislukt: 0x%08X", (unsigned)st); return; }
    g_rows = (uint32_t *)malloc((size_t)w * h * 4);
    g_presentOk = g_rows != NULL;
}

static void present(void) {
    int sw, sh, x, y;
    uint32_t address;
    NTSTATUS st;
    const uint8_t *src = swgl_pixels(&sw, &sh);
    static int *xmap;
    static int xmapW;
    if (!g_presentOk || !src) return;
    if (xmapW != g_fbW) { free(xmap); xmap = (int *)malloc(sizeof(int) * (size_t)g_fbW); xmapW = g_fbW; for (x = 0; x < g_fbW; x++) xmap[x] = x * sw / g_fbW; }
    for (y = 0; y < g_fbH; y++) {
        const uint8_t *row = src + (size_t)(sh - 1 - y * sh / g_fbH) * sw * 4;   /* SWGL: rij 0 = onder */
        uint32_t *o = g_rows + (size_t)y * g_fbW;
        for (x = 0; x < g_fbW; x++) {
            const uint8_t *p = row + xmap[x] * 4;
            /* 0xAARRGGBB, little endian opgeslagen: vanuit de big-endian processor B,G,R,A */
            o[x] = ((uint32_t)p[2] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[0] << 8) | 0xFFu;
        }
    }
    st = xsdk_present_begin(&address, 5000);
    if (!NT_SUCCESS(st)) { plat_log("xsdk_present_begin mislukt: 0x%08X", (unsigned)st); return; }
    xsdk_texture_attach(&g_frameTex, xsdk_present_pixels(address));
    xsdk_texture_upload_rows(&g_frameTex, 0, 0, (uint32_t)g_fbH, g_rows, (uint32_t)g_fbW * 4);
    xsdk_present_end();
}

/* ------------------------------------------------------------------ controller (xsdk) */

static void pad_poll(void) {
    INPUT_STATE st;
    const INPUT_GAMEPAD *g;
    float ax[6];
    unsigned b = 0, k;
    memset(&st, 0, sizeof(st));
    if (XamInputGetState(0, 0, &st) != ERROR_SUCCESS) { fe_pad_input(0, NULL, 0, ""); return; }
    g = &st.gamepad;
    k = g->buttons;
    ax[0] = g->thumb_lx / 32767.0f; ax[1] = -g->thumb_ly / 32767.0f;   /* 360: omhoog = +, de game: omlaag = + */
    ax[2] = g->thumb_rx / 32767.0f; ax[3] = -g->thumb_ry / 32767.0f;
    ax[4] = g->left_trigger / 255.0f; ax[5] = g->right_trigger / 255.0f;
    if (k & INPUT_GAMEPAD_A) b |= 1u << PB_A;
    if (k & INPUT_GAMEPAD_B) b |= 1u << PB_B;
    if (k & INPUT_GAMEPAD_X) b |= 1u << PB_X;
    if (k & INPUT_GAMEPAD_Y) b |= 1u << PB_Y;
    if (k & INPUT_GAMEPAD_LEFT_SHOULDER) b |= 1u << PB_LB;
    if (k & INPUT_GAMEPAD_RIGHT_SHOULDER) b |= 1u << PB_RB;
    if (g->left_trigger > 100) b |= 1u << PB_LT;
    if (g->right_trigger > 100) b |= 1u << PB_RT;
    if (k & INPUT_GAMEPAD_BACK) b |= 1u << PB_BACK;
    if (k & INPUT_GAMEPAD_START) b |= 1u << PB_START;
    if (k & INPUT_GAMEPAD_LEFT_THUMB) b |= 1u << PB_L3;
    if (k & INPUT_GAMEPAD_RIGHT_THUMB) b |= 1u << PB_R3;
    if (k & INPUT_GAMEPAD_DPAD_UP) b |= 1u << PB_UP;
    if (k & INPUT_GAMEPAD_DPAD_DOWN) b |= 1u << PB_DOWN;
    if (k & INPUT_GAMEPAD_DPAD_LEFT) b |= 1u << PB_LEFT;
    if (k & INPUT_GAMEPAD_DPAD_RIGHT) b |= 1u << PB_RIGHT;
    fe_pad_input(1, ax, b, "Xbox 360 Controller");
}

/* ------------------------------------------------------------------ start (xsdk) */

static int find_data(void) {
    static const char *roots[] = {"game:", "game:/SmallGiveawayBike1", "usb:/SmallGiveawayBike1", "hdd:/SmallGiveawayBike1", "usb1:/SmallGiveawayBike1"};
    int i;
    for (i = 0; i < (int)(sizeof(roots) / sizeof(roots[0])); i++) {
        char p[300];
        FILE *f;
        snprintf(p, sizeof(p), "%s/data/font.raw", roots[i]);
        f = fopen(p, "rb");
        if (f) {
            fclose(f);
            snprintf(DATA, sizeof(DATA), "%s/data", roots[i]);
            snprintf(BASE, sizeof(BASE), "%s/save", roots[i]);
            return 1;
        }
    }
    return 0;
}

int main(void) {
    xsdk_log_write("Small Giveaway Bike 1 - Xbox 360 (xsdk, .xex)");
    if (!find_data()) {
        xsdk_log_write("Kan de map data niet vinden naast default.xex. Zet de map data in dezelfde map als default.xex.");
        return 1;
    }
    mkdir(BASE, 0777);
    settings_load();
    if (plat_load_int("xres", 0) == 1) { RW = 853; RH = 480; }   /* scherper maar trager */
    plat_log("SGB Xbox 360 (xsdk): data %s, saves %s, beeld %dx%d", DATA, BASE, RW, RH);
    fb_init();
    swgl_init(RW, RH);
    plat_log("GL: %s / %s, tv %dx%d", glGetString(GL_RENDERER), glGetString(GL_VERSION), g_fbW, g_fbH);
    fe_set_desktop(0);
    fe_init(1024, 768);
    for (;;) {
        pad_poll();
        fe_resize_viewport(RW, RH);
        fe_frame(plat_time());
        present();
        audio_pump();
    }
    return 0;
}

#else /* libxenon */
/* ------------------------------------------------------------------ beeld */

struct ati_info {
    uint32_t unknown1[4];
    uint32_t base;
    uint32_t unknown2[8];
    uint32_t width;
    uint32_t height;
} __attribute__((__packed__));

static uint32_t *g_fb;
static int g_fbW, g_fbH, g_fbStride;   /* stride = breedte afgerond op 32 (tegels van 32x32) */

static void fb_init(void) {
    struct ati_info *ai = (struct ati_info *)0xec806100ULL;
    g_fb = (uint32_t *)(long)(ai->base | 0x80000000);
    g_fbW = (int)ai->width; g_fbH = (int)ai->height;
    g_fbStride = ((g_fbW + 31) >> 5) << 5;
}

/* het framebuffer is in tegels van 32x32 opgeslagen (zelfde formule als libxenon console.c) */
static inline uint32_t fb_index(int x, int y) {
    return (uint32_t)((((y >> 5) * 32 * g_fbStride + ((x >> 5) << 10) + (x & 3) + ((y & 1) << 2) + (((x & 31) >> 2) << 3) + (((y & 31) >> 1) << 6)) ^ ((y & 8) << 2)));
}

static void present(void) {
    int sw, sh, x, y;
    const uint8_t *src = swgl_pixels(&sw, &sh);
    static int *xmap;
    static int xmapW;
    if (!g_fb || !src) return;
    if (xmapW != g_fbW) { free(xmap); xmap = (int *)malloc(sizeof(int) * (size_t)g_fbW); xmapW = g_fbW; for (x = 0; x < g_fbW; x++) xmap[x] = x * sw / g_fbW; }
    for (y = 0; y < g_fbH; y++) {
        const uint8_t *row = src + (size_t)(sh - 1 - y * sh / g_fbH) * sw * 4;   /* SWGL: rij 0 = onder */
        for (x = 0; x < g_fbW; x++) {
            const uint8_t *p = row + xmap[x] * 4;
            g_fb[fb_index(x, y)] = ((uint32_t)p[2] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[0] << 8);
        }
    }
    memdcbst(g_fb, (unsigned)(g_fbStride * ((g_fbH + 31) & ~31) * 4));
}

/* ------------------------------------------------------------------ controller */

static void pad_poll(void) {
    struct controller_data_s c;
    float ax[6];
    unsigned b = 0;
    memset(&c, 0, sizeof(c));
    if (!get_controller_data(&c, 0)) { fe_pad_input(0, NULL, 0, ""); return; }
    ax[0] = c.s1_x / 32767.0f; ax[1] = -c.s1_y / 32767.0f;   /* 360: omhoog = +, de game: omlaag = + */
    ax[2] = c.s2_x / 32767.0f; ax[3] = -c.s2_y / 32767.0f;
    ax[4] = c.lt / 255.0f; ax[5] = c.rt / 255.0f;
    if (c.a) b |= 1u << PB_A; if (c.b) b |= 1u << PB_B; if (c.x) b |= 1u << PB_X; if (c.y) b |= 1u << PB_Y;
    if (c.lb) b |= 1u << PB_LB; if (c.rb) b |= 1u << PB_RB;
    if (c.lt > 100) b |= 1u << PB_LT; if (c.rt > 100) b |= 1u << PB_RT;
    if (c.back || c.logo) b |= 1u << PB_BACK; if (c.start) b |= 1u << PB_START;
    if (c.s1_z) b |= 1u << PB_L3; if (c.s2_z) b |= 1u << PB_R3;
    if (c.up) b |= 1u << PB_UP; if (c.down) b |= 1u << PB_DOWN; if (c.left) b |= 1u << PB_LEFT; if (c.right) b |= 1u << PB_RIGHT;
    fe_pad_input(1, ax, b, "Xbox 360 Controller");
}

/* ------------------------------------------------------------------ start */

static int find_data(void) {
    static const char *roots[] = {"uda:/SmallGiveawayBike1", "uda0:/SmallGiveawayBike1", "udb:/SmallGiveawayBike1", "udc:/SmallGiveawayBike1", "sda:/SmallGiveawayBike1", "uda:", "udb:", "sda:"};
    int i;
    for (i = 0; i < (int)(sizeof(roots) / sizeof(roots[0])); i++) {
        char p[300];
        FILE *f;
        snprintf(p, sizeof(p), "%s/data/font.raw", roots[i]);
        f = fopen(p, "rb");
        if (f) {
            fclose(f);
            snprintf(DATA, sizeof(DATA), "%s/data", roots[i]);
            snprintf(BASE, sizeof(BASE), "%s/save", roots[i]);
            return 1;
        }
    }
    return 0;
}

int main(void) {
    xenon_make_it_faster(XENON_SPEED_FULL);
    xenos_init(VIDEO_MODE_AUTO);
    console_init();
    printf("Small Giveaway Bike 1 - Xbox 360 (libxenon)\n");
    usb_init();
    usb_do_poll();
    xenon_ata_init();
    fatInitDefault();
    if (!find_data()) {
        printf("\nKan de map SmallGiveawayBike1/data niet vinden op de USB-stick.\n");
        printf("Zet SmallGiveawayBike1 (met de map data erin) in de hoofdmap van een FAT32-USB-stick.\n");
        for (;;) usb_do_poll();
    }
    {
        char p[300];
        snprintf(p, sizeof(p), "%s/x", BASE);
        mkdirs(p);
    }
    settings_load();
    if (plat_load_int("xres", 0) == 1) { RW = 853; RH = 480; }   /* scherper maar trager */
    plat_log("SGB Xbox 360: data %s, saves %s, beeld %dx%d", DATA, BASE, RW, RH);
    fb_init();
    swgl_init(RW, RH);
    plat_log("GL: %s / %s, tv %dx%d", glGetString(GL_RENDERER), glGetString(GL_VERSION), g_fbW, g_fbH);
    fe_set_desktop(0);
    fe_init(1024, 768);
    for (;;) {
        usb_do_poll();
        pad_poll();
        fe_resize_viewport(RW, RH);
        fe_frame(plat_time());
        present();
        audio_pump();
    }
    return 0;
}
#endif /* libxenon */
