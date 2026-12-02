/* SWGL: software-OpenGL ES 2.0 (zie swgl.h). Alleen gecompileerd met -DSGB_SWGL. */
#ifdef SGB_SWGL
#include "swgl.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>

/* ------------------------------------------------------------------ toestand */

#define MAXOBJ 4096
enum { P_NONE = 0, P_WORLD, P_UI };
enum { U_VP = 0, U_MODEL, U_SUN, U_SUNCOL, U_AMB, U_CAM, U_FOG, U_FOGCOL, U_TINT, U_EMIS, U_ALPHA, U_UNLIT, U_PROJ, U_TEX, U_COUNT };
static const char *UNAMES[U_COUNT] = {"uVP", "uModel", "uSun", "uSunCol", "uAmb", "uCam", "uFog", "uFogCol", "uTint", "uEmis", "uAlpha", "uUnlit", "uProj", "uTex"};

typedef struct { uint8_t *data; long size; } Buf;
typedef struct { int w, h, linear, repeat; uint8_t *px; } TexO;
typedef struct { int type; char *src; } ShO;
typedef struct { int vs, fs, kind, linked; float u[U_COUNT][16]; } ProgO;
typedef struct { int on, size, type, norm, stride; long off; const uint8_t *ptr; int buf; } Attr;

static Buf bufs[MAXOBJ];
static TexO texs[MAXOBJ];
static ShO shs[MAXOBJ];
static ProgO progs[256];
static int nbuf = 1, ntex = 1, nsh = 1, nprog = 1, nfbo = 1, nrb = 1;
static int curBuf, curProg, curUnit, bound[4];
static Attr attr[4];
static int vpX, vpY, vpW = 1, vpH = 1, scX, scY, scW, scH;
static int capBlend, capDepth, capCull, capScissor, depthWrite = 1, cullBack = 1, frontCCW = 1, depthFunc = GL_LESS;
static int blendS = GL_ONE, blendD = GL_ZERO, curFbo;
static float clearC[4];
static int FW, FH;
static uint8_t *col;       /* RGBA, rij 0 = onder */
static float *dep;
static long tris;

void swgl_init(int w, int h) {
    if (w < 1) w = 1;
    if (h < 1) h = 1;
    if (w == FW && h == FH && col) return;
    free(col); free(dep);
    FW = w; FH = h;
    col = (uint8_t *)calloc((size_t)w * h, 4);
    dep = (float *)malloc((size_t)w * h * sizeof(float));
    { long i; for (i = 0; i < (long)w * h; i++) dep[i] = 1.0f; }
    vpX = vpY = 0; vpW = w; vpH = h;
    scX = scY = 0; scW = w; scH = h;
}

const uint8_t *swgl_pixels(int *w, int *h) { *w = FW; *h = FH; return col; }
long swgl_triangles(void) { long t = tris; tris = 0; return t; }

/* ------------------------------------------------------------------ eenvoudige functies */

GLenum glGetError(void) { return GL_NO_ERROR; }
const GLubyte *glGetString(GLenum name) {
    switch (name) {
    case GL_VENDOR: return (const GLubyte *)"Small Giveaway Bike";
    case GL_RENDERER: return (const GLubyte *)"SWGL (software, CPU)";
    case GL_VERSION: return (const GLubyte *)"OpenGL ES 2.0 SWGL";
    default: return (const GLubyte *)"";
    }
}
void glPixelStorei(GLenum p, GLint v) { (void)p; (void)v; }
void glActiveTexture(GLenum t) { curUnit = (int)(t - GL_TEXTURE0) & 3; }
void glBindTexture(GLenum t, GLuint id) { (void)t; bound[curUnit] = (int)id < MAXOBJ ? (int)id : 0; }
void glGenTextures(GLsizei n, GLuint *ids) { int i; for (i = 0; i < n; i++) ids[i] = ntex < MAXOBJ ? (GLuint)ntex++ : 0; }
void glDeleteTextures(GLsizei n, const GLuint *ids) {
    int i;
    for (i = 0; i < n; i++) if (ids[i] && ids[i] < MAXOBJ) { free(texs[ids[i]].px); memset(&texs[ids[i]], 0, sizeof(TexO)); }
}
void glTexParameteri(GLenum t, GLenum p, GLint v) {
    TexO *o = &texs[bound[curUnit]];
    (void)t;
    if (p == GL_TEXTURE_MAG_FILTER) o->linear = v == GL_LINEAR;
    if (p == GL_TEXTURE_WRAP_S) o->repeat = v == GL_REPEAT;
}
void glTexImage2D(GLenum t, GLint lv, GLint ifmt, GLsizei w, GLsizei h, GLint b, GLenum fmt, GLenum ty, const void *px) {
    TexO *o = &texs[bound[curUnit]];
    (void)t; (void)ifmt; (void)b; (void)ty;
    if (lv != 0 || !bound[curUnit] || w <= 0 || h <= 0) return;
    free(o->px);
    o->w = w; o->h = h;
    o->px = (uint8_t *)malloc((size_t)w * h * 4);
    if (!o->px) { o->w = o->h = 0; return; }
    if (!px) memset(o->px, 0, (size_t)w * h * 4);
    else if (fmt == GL_RGB) {
        long i;
        for (i = 0; i < (long)w * h; i++) {
            o->px[i * 4] = ((const uint8_t *)px)[i * 3]; o->px[i * 4 + 1] = ((const uint8_t *)px)[i * 3 + 1];
            o->px[i * 4 + 2] = ((const uint8_t *)px)[i * 3 + 2]; o->px[i * 4 + 3] = 255;
        }
    } else memcpy(o->px, px, (size_t)w * h * 4);
}

void glGenBuffers(GLsizei n, GLuint *ids) { int i; for (i = 0; i < n; i++) ids[i] = nbuf < MAXOBJ ? (GLuint)nbuf++ : 0; }
void glDeleteBuffers(GLsizei n, const GLuint *ids) {
    int i;
    for (i = 0; i < n; i++) if (ids[i] && ids[i] < MAXOBJ) { free(bufs[ids[i]].data); bufs[ids[i]].data = NULL; bufs[ids[i]].size = 0; }
}
void glBindBuffer(GLenum t, GLuint id) { if (t == GL_ARRAY_BUFFER) curBuf = (int)id < MAXOBJ ? (int)id : 0; }
void glBufferData(GLenum t, GLsizeiptr size, const void *data, GLenum usage) {
    Buf *b = &bufs[curBuf];
    (void)t; (void)usage;
    if (!curBuf) return;
    if (size > b->size) { free(b->data); b->data = (uint8_t *)malloc((size_t)size); b->size = b->data ? (long)size : 0; }
    else b->size = (long)size;
    if (b->data && data) memcpy(b->data, data, (size_t)size);
}

void glEnableVertexAttribArray(GLuint i) { if (i < 4) attr[i].on = 1; }
void glDisableVertexAttribArray(GLuint i) { if (i < 4) attr[i].on = 0; }
void glVertexAttribPointer(GLuint i, GLint size, GLenum type, GLboolean norm, GLsizei stride, const void *p) {
    Attr *a;
    if (i >= 4) return;
    a = &attr[i];
    a->size = size; a->type = (int)type; a->norm = norm; a->buf = curBuf;
    a->stride = stride ? stride : size * (type == GL_FLOAT ? 4 : 1);
    if (curBuf) { a->off = (long)(size_t)p; a->ptr = NULL; } else { a->off = 0; a->ptr = (const uint8_t *)p; }
}

GLuint glCreateShader(GLenum type) { if (nsh >= MAXOBJ) return 0; shs[nsh].type = (int)type; return (GLuint)nsh++; }
void glShaderSource(GLuint s, GLsizei n, const GLchar *const *str, const GLint *len) {
    size_t tot = 0;
    int i;
    if (!s || s >= MAXOBJ) return;
    for (i = 0; i < n; i++) tot += len && len[i] >= 0 ? (size_t)len[i] : strlen(str[i]);
    free(shs[s].src);
    shs[s].src = (char *)malloc(tot + 1);
    if (!shs[s].src) return;
    shs[s].src[0] = 0;
    for (i = 0; i < n; i++) strncat(shs[s].src, str[i], len && len[i] >= 0 ? (size_t)len[i] : strlen(str[i]));
}
void glCompileShader(GLuint s) { (void)s; }
void glGetShaderiv(GLuint s, GLenum p, GLint *v) { (void)s; if (p == GL_COMPILE_STATUS) *v = 1; else *v = 0; }
void glGetShaderInfoLog(GLuint s, GLsizei n, GLsizei *len, GLchar *log) { (void)s; if (len) *len = 0; if (n > 0) log[0] = 0; }
GLuint glCreateProgram(void) { if (nprog >= 256) return 0; memset(&progs[nprog], 0, sizeof(ProgO)); return (GLuint)nprog++; }
void glAttachShader(GLuint p, GLuint s) {
    if (!p || p >= 256 || !s || s >= MAXOBJ) return;
    if (shs[s].type == GL_VERTEX_SHADER) progs[p].vs = (int)s; else progs[p].fs = (int)s;
}
void glBindAttribLocation(GLuint p, GLuint i, const GLchar *n) { (void)p; (void)i; (void)n; }
void glLinkProgram(GLuint p) {
    ProgO *o;
    const char *vs;
    if (!p || p >= 256) return;
    o = &progs[p];
    vs = o->vs ? shs[o->vs].src : NULL;
    o->kind = P_NONE;
    if (vs && strstr(vs, "aUV") && strstr(vs, "uProj")) o->kind = P_UI;   /* UI: tekst, plaatjes, knoppen */
    else if (vs && strstr(vs, "uniform vec3 uSun;") && strstr(vs, "varying float vFog;") && !strstr(vs, "vW") && !strstr(vs, "vSh"))
        o->kind = P_WORLD;   /* de gewone wereld-shader (LOW/MEDIUM) */
    o->linked = o->kind != P_NONE;
    o->u[U_TINT][0] = o->u[U_TINT][1] = o->u[U_TINT][2] = o->u[U_TINT][3] = 1.0f;
    o->u[U_ALPHA][0] = 1.0f;
}
void glGetProgramiv(GLuint p, GLenum pn, GLint *v) { *v = (pn == GL_LINK_STATUS && p && p < 256) ? progs[p].linked : 0; }
void glGetProgramInfoLog(GLuint p, GLsizei n, GLsizei *len, GLchar *log) {
    const char *m = "SWGL: dit programma wordt niet ondersteund (alleen de gewone wereld- en UI-shader)";
    (void)p;
    if (len) *len = (GLsizei)strlen(m);
    if (n > 0) { strncpy(log, m, (size_t)n - 1); log[n - 1] = 0; }
}
void glUseProgram(GLuint p) { curProg = p < 256 ? (int)p : 0; }
GLint glGetUniformLocation(GLuint p, const GLchar *name) {
    int i;
    if (!p || p >= 256 || !progs[p].linked) return -1;
    for (i = 0; i < U_COUNT; i++) if (strcmp(name, UNAMES[i]) == 0) return (GLint)(p << 8 | (unsigned)i);
    return -1;
}
static float *uslot(GLint loc) {
    int p = loc >> 8, i = loc & 255;
    if (loc < 0 || p <= 0 || p >= 256 || i >= U_COUNT) return NULL;
    return progs[p].u[i];
}
void glUniform1f(GLint l, GLfloat a) { float *u = uslot(l); if (u) u[0] = a; }
void glUniform1i(GLint l, GLint a) { float *u = uslot(l); if (u) u[0] = (float)a; }
void glUniform2f(GLint l, GLfloat a, GLfloat b) { float *u = uslot(l); if (u) { u[0] = a; u[1] = b; } }
void glUniform3f(GLint l, GLfloat a, GLfloat b, GLfloat c) { float *u = uslot(l); if (u) { u[0] = a; u[1] = b; u[2] = c; } }
void glUniform4f(GLint l, GLfloat a, GLfloat b, GLfloat c, GLfloat d) { float *u = uslot(l); if (u) { u[0] = a; u[1] = b; u[2] = c; u[3] = d; } }
void glUniformMatrix4fv(GLint l, GLsizei n, GLboolean tr, const GLfloat *v) { float *u = uslot(l); (void)n; (void)tr; if (u) memcpy(u, v, 16 * sizeof(float)); }

void glEnable(GLenum c) { if (c == GL_BLEND) capBlend = 1; if (c == GL_DEPTH_TEST) capDepth = 1; if (c == GL_CULL_FACE) capCull = 1; if (c == GL_SCISSOR_TEST) capScissor = 1; }
void glDisable(GLenum c) { if (c == GL_BLEND) capBlend = 0; if (c == GL_DEPTH_TEST) capDepth = 0; if (c == GL_CULL_FACE) capCull = 0; if (c == GL_SCISSOR_TEST) capScissor = 0; }
void glBlendFunc(GLenum s, GLenum d) { blendS = (int)s; blendD = (int)d; }
void glDepthMask(GLboolean f) { depthWrite = f; }
void glDepthFunc(GLenum f) { depthFunc = (int)f; }
void glCullFace(GLenum m) { cullBack = m == GL_BACK; }
void glFrontFace(GLenum m) { frontCCW = m == GL_CCW; }
void glViewport(GLint x, GLint y, GLsizei w, GLsizei h) { vpX = x; vpY = y; vpW = w > 0 ? w : 1; vpH = h > 0 ? h : 1; }
void glScissor(GLint x, GLint y, GLsizei w, GLsizei h) { scX = x; scY = y; scW = w; scH = h; }
void glClearColor(GLfloat r, GLfloat g, GLfloat b, GLfloat a) { clearC[0] = r; clearC[1] = g; clearC[2] = b; clearC[3] = a; }
void glClear(GLbitfield m) {
    long i, n = (long)FW * FH;
    if (!col || curFbo) return;
    if (m & GL_COLOR_BUFFER_BIT) {
        uint8_t c[4];
        uint32_t v;
        c[0] = (uint8_t)(clearC[0] * 255.0f + 0.5f); c[1] = (uint8_t)(clearC[1] * 255.0f + 0.5f);
        c[2] = (uint8_t)(clearC[2] * 255.0f + 0.5f); c[3] = (uint8_t)(clearC[3] * 255.0f + 0.5f);
        memcpy(&v, c, 4);
        for (i = 0; i < n; i++) ((uint32_t *)col)[i] = v;
    }
    if (m & GL_DEPTH_BUFFER_BIT) for (i = 0; i < n; i++) dep[i] = 1.0f;
}
void glGetIntegerv(GLenum p, GLint *v) {
    if (p == GL_VIEWPORT) { v[0] = vpX; v[1] = vpY; v[2] = vpW; v[3] = vpH; }
    else if (p == GL_FRAMEBUFFER_BINDING) v[0] = curFbo;
    else if (p == GL_MAX_TEXTURE_SIZE) v[0] = 2048;
    else v[0] = 0;
}
void glReadPixels(GLint x, GLint y, GLsizei w, GLsizei h, GLenum f, GLenum t, void *px) {
    int r;
    (void)f; (void)t;
    for (r = 0; r < h; r++) {
        int sy = y + r;
        if (sy < 0 || sy >= FH) { memset((uint8_t *)px + (size_t)r * w * 4, 0, (size_t)w * 4); continue; }
        if (x == 0 && w <= FW) memcpy((uint8_t *)px + (size_t)r * w * 4, col + (size_t)sy * FW * 4, (size_t)w * 4);
    }
}
/* framebuffers: niet ondersteund (geen schaduwen/nabewerking); de renderer valt dan terug */
void glGenFramebuffers(GLsizei n, GLuint *ids) { int i; for (i = 0; i < n; i++) ids[i] = (GLuint)nfbo++; }
void glGenRenderbuffers(GLsizei n, GLuint *ids) { int i; for (i = 0; i < n; i++) ids[i] = (GLuint)nrb++; }
void glDeleteFramebuffers(GLsizei n, const GLuint *ids) { (void)n; (void)ids; }
void glDeleteRenderbuffers(GLsizei n, const GLuint *ids) { (void)n; (void)ids; }
void glBindFramebuffer(GLenum t, GLuint f) { (void)t; curFbo = (int)f; }
void glBindRenderbuffer(GLenum t, GLuint r) { (void)t; (void)r; }
void glRenderbufferStorage(GLenum t, GLenum f, GLsizei w, GLsizei h) { (void)t; (void)f; (void)w; (void)h; }
void glFramebufferTexture2D(GLenum t, GLenum a, GLenum tt, GLuint tex, GLint lv) { (void)t; (void)a; (void)tt; (void)tex; (void)lv; }
void glFramebufferRenderbuffer(GLenum t, GLenum a, GLenum rt, GLuint rb) { (void)t; (void)a; (void)rt; (void)rb; }
GLenum glCheckFramebufferStatus(GLenum t) { (void)t; return GL_FRAMEBUFFER_UNSUPPORTED; }

/* ------------------------------------------------------------------ hoekpunten */

/* x,y,z,w (clip) + tot 6 kenmerken: wereld = r,g,b,mist ; UI = r,g,b,a,u,v */
typedef struct { float p[4]; float a[6]; } V;

static const uint8_t *attr_ptr(const Attr *a, int i) {
    if (a->buf) {
        const Buf *b = &bufs[a->buf];
        long o = a->off + (long)i * a->stride;
        if (!b->data || o < 0 || o + 4 > b->size) return NULL;
        return b->data + o;
    }
    return a->ptr ? a->ptr + (long)i * a->stride : NULL;
}

static void read_vec(const Attr *a, int i, float *out, int n, float def3) {
    const uint8_t *s = attr_ptr(a, i);
    int k;
    for (k = 0; k < n; k++) out[k] = k == 3 ? 1.0f : def3;
    if (!s || !a->on) return;
    for (k = 0; k < a->size && k < n; k++) {
        if (a->type == GL_FLOAT) { float f; memcpy(&f, s + k * 4, 4); out[k] = f; }
        else if (a->type == GL_UNSIGNED_BYTE) out[k] = a->norm ? s[k] / 255.0f : (float)s[k];
        else if (a->type == GL_BYTE) { float b = (float)(signed char)s[k]; out[k] = a->norm ? (b < -127.0f ? -1.0f : b / 127.0f) : b; }
    }
}

static void mat_vec(const float *m, float x, float y, float z, float w, float *o) {   /* kolom-volgorde */
    o[0] = m[0] * x + m[4] * y + m[8] * z + m[12] * w;
    o[1] = m[1] * x + m[5] * y + m[9] * z + m[13] * w;
    o[2] = m[2] * x + m[6] * y + m[10] * z + m[14] * w;
    o[3] = m[3] * x + m[7] * y + m[11] * z + m[15] * w;
}

static void vertex_world(const ProgO *P, int i, V *v) {
    float pos[4], nrm[4], c[4], wp[4], n[3], d, l, lr, lg, lb, cr, cg, cb, dist, dx, dy, dz;
    const float *M = P->u[U_MODEL], *sun = P->u[U_SUN], *sc = P->u[U_SUNCOL], *amb = P->u[U_AMB], *t = P->u[U_TINT];
    float emis = P->u[U_EMIS][0], unlit = P->u[U_UNLIT][0], fs = P->u[U_FOG][0], fe = P->u[U_FOG][1];
    read_vec(&attr[0], i, pos, 3, 0.0f);
    read_vec(&attr[1], i, nrm, 3, 0.0f);
    read_vec(&attr[2], i, c, 4, 1.0f);
    mat_vec(M, pos[0], pos[1], pos[2], 1.0f, wp);
    n[0] = M[0] * nrm[0] + M[4] * nrm[1] + M[8] * nrm[2];
    n[1] = M[1] * nrm[0] + M[5] * nrm[1] + M[9] * nrm[2];
    n[2] = M[2] * nrm[0] + M[6] * nrm[1] + M[10] * nrm[2];
    l = sqrtf(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
    if (l > 1e-8f) { n[0] /= l; n[1] /= l; n[2] /= l; }
    d = n[0] * sun[0] + n[1] * sun[1] + n[2] * sun[2];
    if (d < 0) d = 0;
    lr = amb[0] * (0.75f + 0.25f * n[1]) + sc[0] * d;
    lg = amb[1] * (0.75f + 0.25f * n[1]) + sc[1] * d;
    lb = amb[2] * (0.75f + 0.25f * n[1]) + sc[2] * d;
    cr = c[0] * t[0]; cg = c[1] * t[1]; cb = c[2] * t[2];
    v->a[0] = (cr * lr + cr * c[3] * emis) * (1.0f - unlit) + cr * unlit;
    v->a[1] = (cg * lg + cg * c[3] * emis) * (1.0f - unlit) + cg * unlit;
    v->a[2] = (cb * lb + cb * c[3] * emis) * (1.0f - unlit) + cb * unlit;
    dx = wp[0] - P->u[U_CAM][0]; dy = wp[1] - P->u[U_CAM][1]; dz = wp[2] - P->u[U_CAM][2];
    dist = sqrtf(dx * dx + dy * dy + dz * dz);
    v->a[3] = fe > fs ? (dist - fs) / (fe - fs) : 0.0f;
    if (v->a[3] < 0) v->a[3] = 0;
    if (v->a[3] > 1) v->a[3] = 1;
    v->a[4] = v->a[5] = 0;
    mat_vec(P->u[U_VP], wp[0], wp[1], wp[2], 1.0f, v->p);
}

static void vertex_ui(const ProgO *P, int i, V *v) {
    float pos[4], uv[4], c[4];
    read_vec(&attr[0], i, pos, 2, 0.0f);
    read_vec(&attr[1], i, uv, 2, 0.0f);
    read_vec(&attr[2], i, c, 4, 1.0f);
    mat_vec(P->u[U_PROJ], pos[0], pos[1], 0.0f, 1.0f, v->p);
    v->a[0] = c[0]; v->a[1] = c[1]; v->a[2] = c[2]; v->a[3] = c[3]; v->a[4] = uv[0]; v->a[5] = uv[1];
}

/* ------------------------------------------------------------------ rasteriseren */

static void blend_px(uint8_t *d, float r, float g, float b, float a) {
    float sf[4], df[4], dr = d[0] / 255.0f, dg = d[1] / 255.0f, db = d[2] / 255.0f, da = d[3] / 255.0f, o;
    int k;
    for (k = 0; k < 2; k++) {
        int f = k ? blendD : blendS;
        float *x = k ? df : sf;
        switch (f) {
        case GL_ZERO: x[0] = x[1] = x[2] = x[3] = 0; break;
        case GL_SRC_ALPHA: x[0] = x[1] = x[2] = x[3] = a; break;
        case GL_ONE_MINUS_SRC_ALPHA: x[0] = x[1] = x[2] = x[3] = 1.0f - a; break;
        case GL_DST_COLOR: x[0] = dr; x[1] = dg; x[2] = db; x[3] = da; break;
        case GL_ONE_MINUS_DST_ALPHA: x[0] = x[1] = x[2] = x[3] = 1.0f - da; break;
        default: x[0] = x[1] = x[2] = x[3] = 1; break;
        }
    }
    o = r * sf[0] + dr * df[0]; d[0] = (uint8_t)(o >= 1.0f ? 255 : (o <= 0 ? 0 : o * 255.0f + 0.5f));
    o = g * sf[1] + dg * df[1]; d[1] = (uint8_t)(o >= 1.0f ? 255 : (o <= 0 ? 0 : o * 255.0f + 0.5f));
    o = b * sf[2] + db * df[2]; d[2] = (uint8_t)(o >= 1.0f ? 255 : (o <= 0 ? 0 : o * 255.0f + 0.5f));
    o = a * sf[3] + da * df[3]; d[3] = (uint8_t)(o >= 1.0f ? 255 : (o <= 0 ? 0 : o * 255.0f + 0.5f));
}

static void tex_sample(const TexO *t, float u, float v, float *o) {
    int x, y;
    if (!t || !t->px) { o[0] = o[1] = o[2] = o[3] = 1.0f; return; }
    if (t->repeat) { u -= floorf(u); v -= floorf(v); }
    if (t->linear) {
        float fx = u * t->w - 0.5f, fy = v * t->h - 0.5f, ax, ay;
        int x0, y0, x1, y1, k;
        const uint8_t *p00, *p10, *p01, *p11;
        x0 = (int)floorf(fx); y0 = (int)floorf(fy); ax = fx - x0; ay = fy - y0;
        x1 = x0 + 1; y1 = y0 + 1;
        if (x0 < 0) x0 = 0; if (y0 < 0) y0 = 0; if (x1 < 0) x1 = 0; if (y1 < 0) y1 = 0;
        if (x0 >= t->w) x0 = t->w - 1; if (x1 >= t->w) x1 = t->w - 1;
        if (y0 >= t->h) y0 = t->h - 1; if (y1 >= t->h) y1 = t->h - 1;
        p00 = t->px + ((size_t)y0 * t->w + x0) * 4; p10 = t->px + ((size_t)y0 * t->w + x1) * 4;
        p01 = t->px + ((size_t)y1 * t->w + x0) * 4; p11 = t->px + ((size_t)y1 * t->w + x1) * 4;
        for (k = 0; k < 4; k++) {
            float a = p00[k] + (p10[k] - p00[k]) * ax, b = p01[k] + (p11[k] - p01[k]) * ax;
            o[k] = (a + (b - a) * ay) / 255.0f;
        }
        return;
    }
    x = (int)(u * t->w); y = (int)(v * t->h);
    if (x < 0) x = 0; if (y < 0) y = 0; if (x >= t->w) x = t->w - 1; if (y >= t->h) y = t->h - 1;
    {
        const uint8_t *p = t->px + ((size_t)y * t->w + x) * 4;
        o[0] = p[0] / 255.0f; o[1] = p[1] / 255.0f; o[2] = p[2] / 255.0f; o[3] = p[3] / 255.0f;
    }
}

static int depth_ok(float z, float d) {
    switch (depthFunc) {
    case GL_LEQUAL: return z <= d;
    case GL_LESS: return z < d;
    case GL_ALWAYS: return 1;
    case GL_GREATER: return z > d;
    case GL_GEQUAL: return z >= d;
    case GL_EQUAL: return z == d;
    case GL_NEVER: return 0;
    default: return z != d;
    }
}

/* driehoek in schermcoordinaten (x,y in pixels, y omhoog; z = diepte 0..1) */
static void raster(const ProgO *P, const V *v0, const V *v1, const V *v2) {
    float x0 = v0->p[0], y0 = v0->p[1], x1 = v1->p[0], y1 = v1->p[1], x2 = v2->p[0], y2 = v2->p[1];
    float area = (x1 - x0) * (y2 - y0) - (x2 - x0) * (y1 - y0), ia;
    int minx, maxx, miny, maxy, X, Y, nA = P->kind == P_UI ? 6 : 4, k, ui = P->kind == P_UI;
    int cx0 = 0, cy0 = 0, cx1 = FW, cy1 = FH;
    float dzdx, dzdy, dadx[6], dady[6], fog[3];
    const TexO *tex = ui ? &texs[bound[0]] : NULL;
    if (area == 0.0f) return;
    if (capCull) {
        int front = frontCCW ? area > 0 : area < 0;
        if (cullBack ? !front : front) return;
    }
    if (area < 0) { const V *t = v1; v1 = v2; v2 = t; x1 = v1->p[0]; y1 = v1->p[1]; x2 = v2->p[0]; y2 = v2->p[1]; area = -area; }
    ia = 1.0f / area;
    if (vpX > cx0) cx0 = vpX; if (vpY > cy0) cy0 = vpY;
    if (vpX + vpW < cx1) cx1 = vpX + vpW; if (vpY + vpH < cy1) cy1 = vpY + vpH;
    if (capScissor) { if (scX > cx0) cx0 = scX; if (scY > cy0) cy0 = scY; if (scX + scW < cx1) cx1 = scX + scW; if (scY + scH < cy1) cy1 = scY + scH; }
    minx = (int)floorf(fminf(x0, fminf(x1, x2))); maxx = (int)ceilf(fmaxf(x0, fmaxf(x1, x2)));
    miny = (int)floorf(fminf(y0, fminf(y1, y2))); maxy = (int)ceilf(fmaxf(y0, fmaxf(y1, y2)));
    if (minx < cx0) minx = cx0; if (miny < cy0) miny = cy0;
    if (maxx > cx1 - 1) maxx = cx1 - 1; if (maxy > cy1 - 1) maxy = cy1 - 1;
    if (minx > maxx || miny > maxy) return;
    /* vlakke gradienten (lineair over het scherm) */
    {
        float e1x = x1 - x0, e1y = y1 - y0, e2x = x2 - x0, e2y = y2 - y0;
        float dz1 = v1->p[2] - v0->p[2], dz2 = v2->p[2] - v0->p[2];
        dzdx = (dz1 * e2y - dz2 * e1y) * ia; dzdy = (dz2 * e1x - dz1 * e2x) * ia;
        for (k = 0; k < nA; k++) {
            float d1 = v1->a[k] - v0->a[k], d2 = v2->a[k] - v0->a[k];
            dadx[k] = (d1 * e2y - d2 * e1y) * ia; dady[k] = (d2 * e1x - d1 * e2x) * ia;
        }
    }
    if (!ui) { fog[0] = P->u[U_FOGCOL][0]; fog[1] = P->u[U_FOGCOL][1]; fog[2] = P->u[U_FOGCOL][2]; }
    tris++;
    for (Y = miny; Y <= maxy; Y++) {
        float py = Y + 0.5f, px0 = minx + 0.5f;
        /* randfuncties (positief = binnen); per rij meteen het begin en eind van de spanne uitrekenen,
         * dan hoeft er per pixel niets meer getest te worden (veel sneller op de 360). Boven/links-regel:
         * een rand die precies door een pixelmidden gaat telt voor maar een van de twee driehoeken. */
        float w[3], s[3];
        int bt[3], e, xs = minx, xe = maxx, skip = 0, off;
        float z, a[6];
        uint8_t *cp;
        float *dp;
        w[0] = (x2 - x1) * (py - y1) - (y2 - y1) * (px0 - x1);
        w[1] = (x0 - x2) * (py - y2) - (y0 - y2) * (px0 - x2);
        w[2] = (x1 - x0) * (py - y0) - (y1 - y0) * (px0 - x0);
        s[0] = -(y2 - y1); s[1] = -(y0 - y2); s[2] = -(y1 - y0);
        bt[0] = (y2 - y1) > 0 || ((y2 - y1) == 0 && (x2 - x1) < 0);
        bt[1] = (y0 - y2) > 0 || ((y0 - y2) == 0 && (x0 - x2) < 0);
        bt[2] = (y1 - y0) > 0 || ((y1 - y0) == 0 && (x1 - x0) < 0);
        for (e = 0; e < 3; e++) {
            if (s[e] > 0) {          /* w groeit met x: ondergrens */
                float xz = minx - w[e] / s[e];
                int lo = (int)ceilf(xz);
                if (!bt[e] && (float)lo == xz) lo++;
                if (lo > xs) xs = lo;
            } else if (s[e] < 0) {   /* w krimpt met x: bovengrens */
                float xz = minx - w[e] / s[e];
                int hi = (int)floorf(xz);
                if (!bt[e] && (float)hi == xz) hi--;
                if (hi < xe) xe = hi;
            } else if (w[e] < 0 || (w[e] == 0 && !bt[e])) skip = 1;
        }
        if (skip || xs > xe) continue;
        off = xs - minx;
        z = v0->p[2] + dzdx * (px0 + off - x0) + dzdy * (py - y0);
        for (k = 0; k < nA; k++) a[k] = v0->a[k] + dadx[k] * (px0 + off - x0) + dady[k] * (py - y0);
        cp = col + ((size_t)Y * FW + xs) * 4;
        dp = dep + (size_t)Y * FW + xs;
        for (X = xs; X <= xe; X++, cp += 4, dp++) {
            if (!capDepth || depth_ok(z, *dp)) {
                float r, g, bl, al;
                if (ui) {
                    float t[4];
                    tex_sample(tex, a[4], a[5], t);
                    r = t[0] * a[0]; g = t[1] * a[1]; bl = t[2] * a[2]; al = t[3] * a[3];
                } else {
                    float f = a[3];
                    r = a[0] + (fog[0] - a[0]) * f; g = a[1] + (fog[1] - a[1]) * f; bl = a[2] + (fog[2] - a[2]) * f;
                    al = P->u[U_ALPHA][0];
                }
                if (capBlend) blend_px(cp, r, g, bl, al);
                else {
                    cp[0] = (uint8_t)(r >= 1.0f ? 255 : (r <= 0 ? 0 : r * 255.0f + 0.5f));
                    cp[1] = (uint8_t)(g >= 1.0f ? 255 : (g <= 0 ? 0 : g * 255.0f + 0.5f));
                    cp[2] = (uint8_t)(bl >= 1.0f ? 255 : (bl <= 0 ? 0 : bl * 255.0f + 0.5f));
                    cp[3] = (uint8_t)(al >= 1.0f ? 255 : (al <= 0 ? 0 : al * 255.0f + 0.5f));
                }
                if (capDepth && depthWrite) *dp = z;
            }
            z += dzdx;
            for (k = 0; k < nA; k++) a[k] += dadx[k];
        }
    }
}

/* knippen tegen de vlakken van de kijkruimte (clip-ruimte), daarna naar het scherm */
static int clip_plane(V *in, int n, V *out, int pl) {
    int i, m = 0;
    for (i = 0; i < n; i++) {
        V *a = &in[i], *b = &in[(i + 1) % n];
        float da, db;
        switch (pl) {
        case 0: da = a->p[2] + a->p[3]; db = b->p[2] + b->p[3]; break;   /* dichtbij */
        case 1: da = a->p[3] - a->p[0]; db = b->p[3] - b->p[0]; break;
        case 2: da = a->p[3] + a->p[0]; db = b->p[3] + b->p[0]; break;
        case 3: da = a->p[3] - a->p[1]; db = b->p[3] - b->p[1]; break;
        default: da = a->p[3] + a->p[1]; db = b->p[3] + b->p[1]; break;
        }
        if (da >= 0) out[m++] = *a;
        if ((da >= 0) != (db >= 0)) {
            float t = da / (da - db);
            int k;
            V *o = &out[m++];
            for (k = 0; k < 4; k++) o->p[k] = a->p[k] + (b->p[k] - a->p[k]) * t;
            for (k = 0; k < 6; k++) o->a[k] = a->a[k] + (b->a[k] - a->a[k]) * t;
        }
    }
    return m;
}

static void tri_clip(const ProgO *P, const V *a, const V *b, const V *c) {
    V buf0[12], buf1[12], *in = buf0, *out = buf1, *t;
    int n = 3, pl, i, oc = 0x3f, all = 0;
    const V *vs[3] = {a, b, c};
    for (i = 0; i < 3; i++) {   /* helemaal buiten een vlak: weg */
        const float *p = vs[i]->p;
        int o = 0;
        if (p[0] > p[3]) o |= 1; if (p[0] < -p[3]) o |= 2; if (p[1] > p[3]) o |= 4; if (p[1] < -p[3]) o |= 8; if (p[2] < -p[3]) o |= 16;
        oc &= o;
        if (i == 0) all = o; else all |= o;
    }
    if (oc) return;
    buf0[0] = *a; buf0[1] = *b; buf0[2] = *c;
    if (all) {
        for (pl = 0; pl < 5 && n >= 3; pl++) {
            int bit = pl == 0 ? 16 : (pl == 1 ? 1 : (pl == 2 ? 2 : (pl == 3 ? 4 : 8)));
            if (!(all & bit)) continue;
            n = clip_plane(in, n, out, pl);
            t = in; in = out; out = t;
        }
        if (n < 3) return;
    }
    for (i = 0; i < n; i++) {   /* naar het scherm */
        float iw = 1.0f / in[i].p[3];
        in[i].p[0] = vpX + (in[i].p[0] * iw * 0.5f + 0.5f) * vpW;
        in[i].p[1] = vpY + (in[i].p[1] * iw * 0.5f + 0.5f) * vpH;
        in[i].p[2] = in[i].p[2] * iw * 0.5f + 0.5f;
    }
    for (i = 1; i + 1 < n; i++) raster(P, &in[0], &in[i], &in[i + 1]);
}

void glDrawArrays(GLenum mode, GLint first, GLsizei count) {
    const ProgO *P;
    V v[3];
    int i;
    if (!col || curFbo || !curProg) return;
    P = &progs[curProg];
    if (!P->linked || (mode != GL_TRIANGLES && mode != GL_TRIANGLE_STRIP)) return;
    for (i = 0; i + 2 < count; i += (mode == GL_TRIANGLES ? 3 : 1)) {
        int k;
        for (k = 0; k < 3; k++) {
            int idx = first + i + k;
            if (P->kind == P_UI) vertex_ui(P, idx, &v[k]); else vertex_world(P, idx, &v[k]);
        }
        if (mode == GL_TRIANGLE_STRIP && (i & 1)) tri_clip(P, &v[1], &v[0], &v[2]);
        else tri_clip(P, &v[0], &v[1], &v[2]);
    }
}

#else
typedef int sgb_swgl_unused;
#endif
