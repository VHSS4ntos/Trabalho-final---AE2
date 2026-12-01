#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include "texturas.h"
#include "util.h"

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

/* ------------------------------------------------------------------ */
/*  Utilidades de pixel                                                */
/* ------------------------------------------------------------------ */

typedef struct {
    unsigned char *px;
    int w, h;
} Imagem;

static unsigned int hash2(int x, int y, int semente) {
    unsigned int h = (unsigned int)x * 374761393u
                   + (unsigned int)y * 668265263u
                   + (unsigned int)semente * 2147483647u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}

static float ruido(int x, int y, int semente) {
    return (float)(hash2(x, y, semente) & 0xFFFF) / 65535.0f;
}

/* Ruido suave por interpolacao bilinear (value noise). */
static float ruido_suave(float x, float y, int semente) {
    int xi = (int)floorf(x), yi = (int)floorf(y);
    float fx = x - xi, fy = y - yi;
    float a = ruido(xi, yi, semente), b = ruido(xi + 1, yi, semente);
    float c = ruido(xi, yi + 1, semente), d = ruido(xi + 1, yi + 1, semente);
    float u = fx * fx * (3.0f - 2.0f * fx);
    float v = fy * fy * (3.0f - 2.0f * fy);
    return (a * (1 - u) + b * u) * (1 - v) + (c * (1 - u) + d * u) * v;
}

static Imagem imagem_criar(int w, int h) {
    Imagem im;
    im.w = w;
    im.h = h;
    im.px = (unsigned char *)calloc((size_t)w * h * 4, 1);
    return im;
}

static void imagem_liberar(Imagem *im) {
    free(im->px);
    im->px = NULL;
}

static void misturar(Imagem *im, int x, int y, int r, int g, int b, int a) {
    unsigned char *p;
    if (x < 0 || y < 0 || x >= im->w || y >= im->h || a <= 0) return;
    p = im->px + ((size_t)y * im->w + x) * 4;
    if (a >= 255) {
        p[0] = (unsigned char)r; p[1] = (unsigned char)g;
        p[2] = (unsigned char)b; p[3] = 255;
        return;
    }
    {
        int ia = 255 - a;
        p[0] = (unsigned char)((r * a + p[0] * ia) / 255);
        p[1] = (unsigned char)((g * a + p[1] * ia) / 255);
        p[2] = (unsigned char)((b * a + p[2] * ia) / 255);
        p[3] = (unsigned char)((a * 255 + p[3] * ia) / 255);
    }
}

static void retangulo(Imagem *im, int x, int y, int w, int h, int r, int g, int b, int a) {
    int i, j;
    for (j = y; j < y + h; j++)
        for (i = x; i < x + w; i++)
            misturar(im, i, j, r, g, b, a);
}

static void circulo(Imagem *im, float cx, float cy, float raio, int r, int g, int b, int a) {
    int x0 = (int)floorf(cx - raio), x1 = (int)ceilf(cx + raio);
    int y0 = (int)floorf(cy - raio), y1 = (int)ceilf(cy + raio);
    int x, y;
    for (y = y0; y <= y1; y++) {
        for (x = x0; x <= x1; x++) {
            float dx = (float)x + 0.5f - cx, dy = (float)y + 0.5f - cy;
            float d = sqrtf(dx * dx + dy * dy);
            if (d <= raio) misturar(im, x, y, r, g, b, a);
        }
    }
}

static void circulo_suave(Imagem *im, float cx, float cy, float raio, int r, int g, int b, int a) {
    int x0 = (int)floorf(cx - raio), x1 = (int)ceilf(cx + raio);
    int y0 = (int)floorf(cy - raio), y1 = (int)ceilf(cy + raio);
    int x, y;
    for (y = y0; y <= y1; y++) {
        for (x = x0; x <= x1; x++) {
            float dx = (float)x + 0.5f - cx, dy = (float)y + 0.5f - cy;
            float d = sqrtf(dx * dx + dy * dy) / raio;
            if (d < 1.0f) {
                float f = 1.0f - d;
                misturar(im, x, y, r, g, b, (int)(a * f * f));
            }
        }
    }
}

static void triangulo(Imagem *im, float ax, float ay, float bx, float by,
                      float cx, float cy, int r, int g, int b, int a) {
    int x0 = (int)floorf(fminf(ax, fminf(bx, cx)));
    int x1 = (int)ceilf(fmaxf(ax, fmaxf(bx, cx)));
    int y0 = (int)floorf(fminf(ay, fminf(by, cy)));
    int y1 = (int)ceilf(fmaxf(ay, fmaxf(by, cy)));
    int x, y;
    float d = (by - cy) * (ax - cx) + (cx - bx) * (ay - cy);
    if (fabsf(d) < 0.0001f) return;
    for (y = y0; y <= y1; y++) {
        for (x = x0; x <= x1; x++) {
            float px = (float)x + 0.5f, py = (float)y + 0.5f;
            float w1 = ((by - cy) * (px - cx) + (cx - bx) * (py - cy)) / d;
            float w2 = ((cy - ay) * (px - cx) + (ax - cx) * (py - cy)) / d;
            float w3 = 1.0f - w1 - w2;
            if (w1 >= -0.02f && w2 >= -0.02f && w3 >= -0.02f)
                misturar(im, x, y, r, g, b, a);
        }
    }
}

/* ------------------------------------------------------------------ */
/*  Upload para OpenGL                                                 */
/* ------------------------------------------------------------------ */

static GLuint subir_textura(const Imagem *im, int repetir, int suave) {
    GLuint id = 0;
    GLint filtro = suave ? GL_LINEAR : GL_NEAREST;
    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_2D, id);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, im->w, im->h, 0,
                 GL_RGBA, GL_UNSIGNED_BYTE, im->px);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filtro);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filtro);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, repetir ? GL_REPEAT : GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, repetir ? GL_REPEAT : GL_CLAMP_TO_EDGE);
    return id;
}

/* ------------------------------------------------------------------ */
/*  Arte procedural                                                    */
/* ------------------------------------------------------------------ */

/* Tijolos de pedra do castelo: 64x64, repete nas duas direcoes. */
static Imagem gerar_pedra(void) {
    Imagem im = imagem_criar(64, 64);
    int x, y;
    for (y = 0; y < 64; y++) {
        for (x = 0; x < 64; x++) {
            int linha = y / 16;
            int off = (linha & 1) ? 16 : 0;
            int tijolo = (x + off) / 32;
            unsigned int h = hash2(tijolo, linha, 77);
            int base = 104 + (int)(h % 22);
            int morta = (y % 16 == 0) || ((x + off) % 32 == 0);
            int r = base, g = base + 2, b = (int)(base * 0.86f);
            float n = ruido(x, y, 3);
            int speck = (int)((n - 0.5f) * 14.0f);
            if (morta) { r = 62; g = 60; b = 58; }
            r += speck; g += speck; b += speck;
            /* musgo discreto nas quinas e na base dos tijolos */
            if (n > 0.80f && (y > 46 || (x + y) % 29 == 0)) {
                int m = (int)((n - 0.80f) * 420.0f);
                if (m > 40) m = 40;
                r = (r * (100 - m) + 62 * m) / 100;
                g = (g * (100 - m) + 86 * m) / 100;
                b = (b * (100 - m) + 52 * m) / 100;
            }
            misturar(&im, x, y, r, g, b, 255);
        }
    }
    /* brilho superior de cada tijolo */
    for (y = 0; y < 64; y++)
        for (x = 0; x < 64; x++)
            if (y % 16 == 1 && ((x + ((y / 16) & 1) * 16) % 32) != 0)
                misturar(&im, x, y, 170, 166, 150, 34);
    return im;
}

/* Piso: lajes irregulares com rachaduras. 64x64 repetindo. */
static Imagem gerar_chao(void) {
    Imagem im = imagem_criar(64, 64);
    int x, y;
    for (y = 0; y < 64; y++) {
        for (x = 0; x < 64; x++) {
            int lx = x % 32, ly = y % 32;
            unsigned int h = hash2(x / 32, y / 32, 991);
            int base = 54 + (int)(h % 18);
            int r = base, g = base, b = base + 6;
            if (lx == 0 || ly == 0) { r = 30; g = 29; b = 34; }
            if (ruido(x, y, 7) > 0.78f) { r += 18; g += 16; b += 12; }
            /* veio de musgo */
            if (ruido_suave((float)x / 9.0f, (float)y / 9.0f, 41) > 0.72f) {
                r = (r + 46) / 2; g = (g + 70) / 2; b = (b + 40) / 2;
            }
            misturar(&im, x, y, r, g, b, 255);
        }
    }
    return im;
}

/* Silhueta de castelo com ameias, torres, telhados e janelas acesas. */
static Imagem gerar_castelo(int largura, int altura, int cor_r, int cor_g, int cor_b,
                            int janela_r, int janela_g, int janela_b, unsigned int semente) {
    Imagem im = imagem_criar(largura, altura);
    int base = altura - 4;
    int x, y, i;
    int torres[4] = { 46, 172, 296, 420 };

    /* muralha continua */
    retangulo(&im, 0, base - 34, largura, 38, cor_r, cor_g, cor_b, 255);
    for (x = 0; x < largura; x += 26)
        retangulo(&im, x, base - 44, 14, 10, cor_r, cor_g, cor_b, 255);

    /* torres */
    for (i = 0; i < 4; i++) {
        int tx = torres[i];
        int tw = 58;
        int th = 88 + (int)(hash2(i, 3, (int)semente) % 46);
        int topo = base - th;
        retangulo(&im, tx, topo, tw, th + 4, cor_r, cor_g, cor_b, 255);
        /* ameias */
        for (x = tx; x < tx + tw - 6; x += 16)
            retangulo(&im, x, topo - 10, 9, 12, cor_r, cor_g, cor_b, 255);
        /* telhado de duas aguas */
        triangulo(&im, (float)tx - 6, (float)topo - 10,
                  (float)tx + tw / 2.0f, (float)topo - 48,
                  (float)tx + tw + 6, (float)topo - 10,
                  cor_r - 8, cor_g - 8, cor_b + 8, 255);
        /* mastro + bandeira */
        retangulo(&im, tx + tw / 2, topo - 62, 2, 18, 52, 44, 40, 255);
        triangulo(&im, (float)tx + tw / 2 + 2, (float)topo - 62,
                  (float)tx + tw / 2 + 24, (float)topo - 55,
                  (float)tx + tw / 2 + 2, (float)topo - 47,
                  142, 32, 36, 255);
        /* janelas */
        {
            int jx = tx + tw / 2 - 3;
            int jy = topo + 26;
            retangulo(&im, jx, jy, 6, 10, janela_r, janela_g, janela_b, 255);
            retangulo(&im, jx + 14, jy, 6, 10, janela_r, janela_g, janela_b, 255);
            retangulo(&im, jx + 14, jy + 24, 6, 10, janela_r, janela_g, janela_b, 220);
        }
        /* tijolos discretos */
        for (y = topo + 8; y < base; y += 12)
            for (x = tx + 4; x < tx + tw - 4; x += 18)
                if (ruido(x, y, (int)semente) > 0.68f)
                    misturar(&im, x, y, cor_r + 16, cor_g + 14, cor_b + 20, 90);
    }

    /* portao em arco */
    retangulo(&im, largura / 2 - 20, base - 40, 40, 44, 8, 7, 14, 255);
    circulo(&im, (float)largura / 2, (float)base - 40, 20, 8, 7, 14, 255);
    return im;
}

static Imagem gerar_nuvem(void) {
    Imagem im = imagem_criar(160, 80);
    circulo_suave(&im, 52, 46, 34, 205, 195, 220, 150);
    circulo_suave(&im, 84, 36, 40, 220, 210, 235, 170);
    circulo_suave(&im, 118, 48, 30, 200, 190, 218, 130);
    circulo_suave(&im, 78, 56, 44, 190, 180, 210, 90);
    return im;
}

static Imagem gerar_lua(void) {
    Imagem im = imagem_criar(128, 128);
    int i;
    circulo_suave(&im, 64, 64, 62, 235, 220, 170, 70);
    circulo_suave(&im, 64, 64, 44, 245, 232, 190, 120);
    circulo(&im, 64, 64, 31, 246, 236, 204, 255);
    circulo(&im, 64, 64, 31, 252, 244, 220, 120);
    for (i = 0; i < 7; i++) {
        float ang = ruido(i, 1, 5) * 6.28318f;
        float d = 6.0f + ruido(i, 2, 6) * 18.0f;
        circulo(&im, 64 + cosf(ang) * d, 64 + sinf(ang) * d,
                2.0f + ruido(i, 3, 7) * 4.0f, 216, 202, 168, 150);
    }
    return im;
}

static Imagem gerar_rocha(void) {
    Imagem im = imagem_criar(64, 64);
    int x, y;
    for (y = 0; y < 64; y++) {
        for (x = 0; x < 64; x++) {
            float dx = (float)x + 0.5f - 32.0f;
            float dy = (float)y + 0.5f - 32.0f;
            float ang = atan2f(dy, dx);
            float d = sqrtf(dx * dx + dy * dy);
            float raio = 25.0f + 4.5f * ruido_suave(ang * 2.0f + 6.0f, 3.0f, 123)
                       + 2.0f * ruido((int)(ang * 10), y, 5);
            if (d > raio) continue;
            {
                float luz = limitar_f(0.30f + (-dx - dy) / 82.0f, 0.0f, 1.0f);
                int base = 86 + (int)(luz * 58.0f) + (int)((ruido(x, y, 9) - 0.5f) * 24.0f);
                int r = base + 18, g = base + 5, b = base - 12;
                /* rachaduras */
                if (ruido_suave((float)x / 7.0f, (float)y / 7.0f, 71) > 0.78f) {
                    r = 52; g = 46; b = 42;
                }
                misturar(&im, x, y, r, g, b, 255);
            }
        }
    }
    /* contorno escuro */
    for (y = 1; y < 63; y++)
        for (x = 1; x < 63; x++)
            if (im.px[((size_t)y * 64 + x) * 4 + 3] == 255 &&
                im.px[((size_t)y * 64 + x + 1) * 4 + 3] == 0)
                misturar(&im, x, y, 26, 24, 28, 235);
    return im;
}

static Imagem gerar_faisca(void) {
    Imagem im = imagem_criar(32, 32);
    circulo_suave(&im, 16, 16, 16, 255, 240, 190, 255);
    circulo_suave(&im, 16, 16, 9, 255, 255, 245, 255);
    circulo(&im, 16, 16, 3.5f, 255, 255, 255, 255);
    return im;
}

static Imagem gerar_papel(void) {
    Imagem im = imagem_criar(256, 256);
    int x, y;
    for (y = 0; y < 256; y++) {
        for (x = 0; x < 256; x++) {
            float n = ruido_suave((float)x / 18.0f, (float)y / 18.0f, 3);
            float fibra = ruido(x * 3, y * 7, 11) * 0.06f;
            int r = (int)(203 + n * 22 + fibra * 40);
            int g = (int)(184 + n * 20 + fibra * 40);
            int b = (int)(144 + n * 18 + fibra * 40);
            float dx = (x - 128) / 128.0f, dy = (y - 128) / 128.0f;
            float vin = limitar_f(1.0f - 0.30f * (dx * dx + dy * dy), 0.0f, 1.0f);
            r = (int)(r * vin); g = (int)(g * vin); b = (int)(b * vin);
            misturar(&im, x, y, r, g, b, 255);
        }
    }
    return im;
}

/* ------------------------------------------------------------------ */
/*  Sprite do passaro                                                  */
/* ------------------------------------------------------------------ */

static const char *buscar_sprite(void) {
    static const char *caminhos[] = {
        "assets/sprite_sheet.png",
        "../assets/sprite_sheet.png",
        "../Passaro/sprite_sheet.png",
        "Passaro/sprite_sheet.png",
        "sprite_sheet.png",
        NULL
    };
    int i;
    FILE *f;
    for (i = 0; caminhos[i]; i++) {
        f = fopen(caminhos[i], "rb");
        if (f) { fclose(f); return caminhos[i]; }
    }
    return NULL;
}

const char *texturas_caminho_sprite(void) {
    return buscar_sprite();
}

/* ------------------------------------------------------------------ */
/*  API                                                                */
/* ------------------------------------------------------------------ */

int texturas_carregar(Texturas *t) {
    const char *caminho;
    Imagem im;
    int w = 0, h = 0, canais = 0;
    unsigned char *pixels;

    memset(t, 0, sizeof *t);

    caminho = buscar_sprite();
    if (!caminho) {
        fprintf(stderr, "Erro: sprite_sheet.png nao encontrado.\n");
        fprintf(stderr, "Coloque em assets/sprite_sheet.png ou rode da raiz do projeto.\n");
        return 0;
    }
    pixels = stbi_load(caminho, &w, &h, &canais, 4);
    if (!pixels) {
        fprintf(stderr, "Erro ao carregar %s: %s\n", caminho, stbi_failure_reason());
        return 0;
    }
    im.px = pixels; im.w = w; im.h = h;
    t->sprite.id = subir_textura(&im, 0, 0);
    t->sprite.w = w; t->sprite.h = h;
    stbi_image_free(pixels);

    im = gerar_pedra();     t->pedra.id = subir_textura(&im, 1, 0);          t->pedra.w = 64;  t->pedra.h = 64;  imagem_liberar(&im);
    im = gerar_chao();      t->chao.id = subir_textura(&im, 1, 0);           t->chao.w = 64;   t->chao.h = 64;   imagem_liberar(&im);
    im = gerar_nuvem();     t->nuvem.id = subir_textura(&im, 0, 1);          t->nuvem.w = 160; t->nuvem.h = 80;  imagem_liberar(&im);
    im = gerar_lua();       t->lua.id = subir_textura(&im, 0, 1);            t->lua.w = 128;   t->lua.h = 128;   imagem_liberar(&im);
    im = gerar_rocha();     t->rocha.id = subir_textura(&im, 0, 0);          t->rocha.w = 64;  t->rocha.h = 64;  imagem_liberar(&im);
    im = gerar_faisca();    t->faisca.id = subir_textura(&im, 0, 1);         t->faisca.w = 32; t->faisca.h = 32; imagem_liberar(&im);
    im = gerar_papel();     t->papel.id = subir_textura(&im, 1, 1);          t->papel.w = 256; t->papel.h = 256; imagem_liberar(&im);
    im = gerar_castelo(512, 190, 24, 20, 48, 244, 172, 92, 1);
    t->castelo_longe.id = subir_textura(&im, 1, 1); t->castelo_longe.w = 512; t->castelo_longe.h = 190; imagem_liberar(&im);
    im = gerar_castelo(512, 190, 15, 12, 34, 255, 196, 112, 9);
    t->castelo_perto.id = subir_textura(&im, 1, 1); t->castelo_perto.w = 512; t->castelo_perto.h = 190; imagem_liberar(&im);

    return 1;
}

void texturas_liberar(Texturas *t) {
    if (t->sprite.id)          glDeleteTextures(1, &t->sprite.id);
    if (t->pedra.id)           glDeleteTextures(1, &t->pedra.id);
    if (t->chao.id)            glDeleteTextures(1, &t->chao.id);
    if (t->castelo_longe.id)   glDeleteTextures(1, &t->castelo_longe.id);
    if (t->castelo_perto.id)   glDeleteTextures(1, &t->castelo_perto.id);
    if (t->nuvem.id)           glDeleteTextures(1, &t->nuvem.id);
    if (t->lua.id)             glDeleteTextures(1, &t->lua.id);
    if (t->rocha.id)           glDeleteTextures(1, &t->rocha.id);
    if (t->faisca.id)          glDeleteTextures(1, &t->faisca.id);
    if (t->papel.id)           glDeleteTextures(1, &t->papel.id);
    memset(t, 0, sizeof *t);
}
