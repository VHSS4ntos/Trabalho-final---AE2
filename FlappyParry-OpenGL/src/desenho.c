#include <math.h>

#include "desenho.h"

Cor cor_rgb(unsigned int rgb, float a) {
    Cor c;
    c.r = (float)((rgb >> 16) & 0xFF) / 255.0f;
    c.g = (float)((rgb >> 8) & 0xFF) / 255.0f;
    c.b = (float)(rgb & 0xFF) / 255.0f;
    c.a = a;
    return c;
}

Cor cor_rgba(int r, int g, int b, float a) {
    Cor c;
    c.r = (float)r / 255.0f;
    c.g = (float)g / 255.0f;
    c.b = (float)b / 255.0f;
    c.a = a;
    return c;
}

void desenho_modo_normal(void) {
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

void desenho_modo_aditivo(void) {
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
}

void desenho_ret(float x, float y, float w, float h, Cor c) {
    glDisable(GL_TEXTURE_2D);
    glColor4f(c.r, c.g, c.b, c.a);
    glBegin(GL_QUADS);
    glVertex2f(x, y);
    glVertex2f(x + w, y);
    glVertex2f(x + w, y + h);
    glVertex2f(x, y + h);
    glEnd();
}

void desenho_ret_grad(float x, float y, float w, float h, Cor topo, Cor base) {
    glDisable(GL_TEXTURE_2D);
    glBegin(GL_QUADS);
    glColor4f(topo.r, topo.g, topo.b, topo.a);
    glVertex2f(x, y);
    glVertex2f(x + w, y);
    glColor4f(base.r, base.g, base.b, base.a);
    glVertex2f(x + w, y + h);
    glVertex2f(x, y + h);
    glEnd();
}

void desenho_ret_tex(const Textura *t, float x, float y, float w, float h,
                     float u0, float v0, float u1, float v1, Cor tint) {
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, t->id);
    glColor4f(tint.r, tint.g, tint.b, tint.a);
    glBegin(GL_QUADS);
    glTexCoord2f(u0, v0); glVertex2f(x, y);
    glTexCoord2f(u1, v0); glVertex2f(x + w, y);
    glTexCoord2f(u1, v1); glVertex2f(x + w, y + h);
    glTexCoord2f(u0, v1); glVertex2f(x, y + h);
    glEnd();
}

void desenho_ret_tex_tile(const Textura *t, float x, float y, float w, float h,
                          float u_rep, float v_rep, Cor tint) {
    desenho_ret_tex(t, x, y, w, h, 0.0f, 0.0f, u_rep, v_rep, tint);
}

void desenho_ret_tex_rot(const Textura *t, float cx, float cy, float w, float h,
                         float angulo, Cor tint) {
    float meia = angulo * 3.14159265f / 180.0f;
    float c = cosf(meia), s = sinf(meia);
    float hw = w * 0.5f, hh = h * 0.5f;
    float xs[4] = { -hw, hw, hw, -hw };
    float ys[4] = { -hh, -hh, hh, hh };
    float u[4] = { 0, 1, 1, 0 };
    float v[4] = { 0, 0, 1, 1 };
    int i;

    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, t->id);
    glColor4f(tint.r, tint.g, tint.b, tint.a);
    glBegin(GL_QUADS);
    for (i = 0; i < 4; i++) {
        float rx = xs[i] * c - ys[i] * s;
        float ry = xs[i] * s + ys[i] * c;
        glTexCoord2f(u[i], v[i]);
        glVertex2f(cx + rx, cy + ry);
    }
    glEnd();
}

void desenho_circulo(float cx, float cy, float r, Cor c, int segmentos) {
    int i;
    if (segmentos < 3) segmentos = 3;
    glDisable(GL_TEXTURE_2D);
    glColor4f(c.r, c.g, c.b, c.a);
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(cx, cy);
    for (i = 0; i <= segmentos; i++) {
        float a = (float)i * 6.2831853f / (float)segmentos;
        glVertex2f(cx + cosf(a) * r, cy + sinf(a) * r);
    }
    glEnd();
}

void desenho_elipse(float cx, float cy, float rx, float ry, Cor c, int segmentos) {
    int i;
    if (segmentos < 3) segmentos = 3;
    glDisable(GL_TEXTURE_2D);
    glColor4f(c.r, c.g, c.b, c.a);
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(cx, cy);
    for (i = 0; i <= segmentos; i++) {
        float a = (float)i * 6.2831853f / (float)segmentos;
        glVertex2f(cx + cosf(a) * rx, cy + sinf(a) * ry);
    }
    glEnd();
}

/* Anel com brilho no meio: alpha 0 nas bordas e c.a no centro da faixa. */
void desenho_anel(float cx, float cy, float r_int, float r_ext, Cor c, int segmentos) {
    float rm = (r_int + r_ext) * 0.5f;
    int i;
    if (segmentos < 3) segmentos = 3;
    glDisable(GL_TEXTURE_2D);

    /* faixa interna -> meio */
    glBegin(GL_TRIANGLE_STRIP);
    for (i = 0; i <= segmentos; i++) {
        float a = (float)i * 6.2831853f / (float)segmentos;
        float ca = cosf(a), sa = sinf(a);
        glColor4f(c.r, c.g, c.b, 0.0f);
        glVertex2f(cx + ca * r_int, cy + sa * r_int);
        glColor4f(c.r, c.g, c.b, c.a);
        glVertex2f(cx + ca * rm, cy + sa * rm);
    }
    glEnd();

    /* meio -> borda externa */
    glBegin(GL_TRIANGLE_STRIP);
    for (i = 0; i <= segmentos; i++) {
        float a = (float)i * 6.2831853f / (float)segmentos;
        float ca = cosf(a), sa = sinf(a);
        glColor4f(c.r, c.g, c.b, c.a);
        glVertex2f(cx + ca * rm, cy + sa * rm);
        glColor4f(c.r, c.g, c.b, 0.0f);
        glVertex2f(cx + ca * r_ext, cy + sa * r_ext);
    }
    glEnd();
}
