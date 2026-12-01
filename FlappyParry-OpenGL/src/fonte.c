#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "fonte.h"
#include "fonte8x8.h"

#define FONTE_ATLAS_W 1024
#define FONTE_ATLAS_H 8
#define FONTE_PASSO   9      /* 8 px do glifo + 1 px de respiro */

static GLuint atlas_id = 0;

int fonte_iniciar(void) {
    unsigned char *px;
    int i, x, y;
    int total = FONTE_QTD * FONTE_PASSO;

    if (total > FONTE_ATLAS_W) return 0;
    px = (unsigned char *)calloc((size_t)FONTE_ATLAS_W * FONTE_ATLAS_H * 4, 1);
    if (!px) return 0;

    for (i = 0; i < FONTE_QTD; i++) {
        int cx = i * FONTE_PASSO;
        for (y = 0; y < 8; y++) {
            unsigned char linha = fonte8x8[i][y];
            for (x = 0; x < 8; x++) {
                if (linha & (1u << x)) {
                    unsigned char *p = px + ((size_t)y * FONTE_ATLAS_W + cx + x) * 4;
                    p[0] = 255; p[1] = 255; p[2] = 255; p[3] = 255;
                }
            }
        }
    }

    glGenTextures(1, &atlas_id);
    glBindTexture(GL_TEXTURE_2D, atlas_id);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, FONTE_ATLAS_W, FONTE_ATLAS_H, 0,
                 GL_RGBA, GL_UNSIGNED_BYTE, px);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    free(px);
    return 1;
}

void fonte_encerrar(void) {
    if (atlas_id) glDeleteTextures(1, &atlas_id);
    atlas_id = 0;
}

int fonte_altura(int escala) {
    if (escala < 1) escala = 1;
    return 8 * escala;
}

int fonte_largura(const char *txt, int escala) {
    int largura = 0, melhor = 0;
    if (escala < 1) escala = 1;
    if (!txt) return 0;
    for (; *txt; txt++) {
        if (*txt == '\n') {
            if (largura > melhor) melhor = largura;
            largura = 0;
        } else {
            largura += FONTE_PASSO * escala;
        }
    }
    if (largura > melhor) melhor = largura;
    return melhor;
}

void fonte_texto(float x, float y, int escala, Cor c, const char *txt) {
    float px = floorf(x), py = floorf(y);
    float inicio = px;
    int w, h;
    if (!atlas_id || !txt) return;
    if (escala < 1) escala = 1;
    w = 8 * escala;
    h = 8 * escala;

    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, atlas_id);
    glColor4f(c.r, c.g, c.b, c.a);
    glBegin(GL_QUADS);
    for (; *txt; txt++) {
        unsigned char ch = (unsigned char)*txt;
        int idx;
        float u0, u1, v0 = 0.0f, v1 = 1.0f;
        if (ch == '\n') {
            px = inicio;
            py += (FONTE_ATLAS_H + 3) * escala;
            continue;
        }
        if (ch < FONTE_PRIMEIRO || ch > FONTE_ULTIMO) ch = '?';
        idx = ch - FONTE_PRIMEIRO;
        u0 = (float)(idx * FONTE_PASSO) / (float)FONTE_ATLAS_W;
        u1 = (float)(idx * FONTE_PASSO + 8) / (float)FONTE_ATLAS_W;
        glTexCoord2f(u0, v0); glVertex2f(px, py);
        glTexCoord2f(u1, v0); glVertex2f(px + w, py);
        glTexCoord2f(u1, v1); glVertex2f(px + w, py + h);
        glTexCoord2f(u0, v1); glVertex2f(px, py + h);
        px += FONTE_PASSO * escala;
    }
    glEnd();
}

void fonte_texto_contorno(float x, float y, int escala, Cor c, Cor contorno,
                          const char *txt) {
    static const int dx[8] = { -1, 0, 1, -1, 1, -1, 0, 1 };
    static const int dy[8] = { -1, -1, -1, 0, 0, 1, 1, 1 };
    int i;
    float e = (float)escala;
    for (i = 0; i < 8; i++)
        fonte_texto(x + dx[i] * e, y + dy[i] * e, escala, contorno, txt);
    fonte_texto(x, y, escala, c, txt);
}

void fonte_centro(float cx, float y, int escala, Cor c, const char *txt) {
    float largura = (float)fonte_largura(txt, escala);
    fonte_texto(floorf(cx - largura * 0.5f), y, escala, c, txt);
}
