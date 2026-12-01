/* =====================================================================
 *  desenho.h - Primitivas 2D em OpenGL (retangulos, circulos, aneis)
 * ===================================================================== */
#ifndef DESENHO_H
#define DESENHO_H

#include "texturas.h"

typedef struct {
    float r, g, b, a;
} Cor;

Cor  cor_rgb(unsigned int rgb, float a);
Cor  cor_rgba(int r, int g, int b, float a);

void desenho_modo_normal(void);
void desenho_modo_aditivo(void);

void desenho_ret(float x, float y, float w, float h, Cor c);
void desenho_ret_grad(float x, float y, float w, float h, Cor topo, Cor base);
void desenho_ret_tex(const Textura *t, float x, float y, float w, float h,
                     float u0, float v0, float u1, float v1, Cor tint);
void desenho_ret_tex_rot(const Textura *t, float cx, float cy, float w, float h,
                         float angulo, Cor tint);
void desenho_ret_tex_tile(const Textura *t, float x, float y, float w, float h,
                          float u_rep, float v_rep, Cor tint);

void desenho_circulo(float cx, float cy, float r, Cor c, int segmentos);
void desenho_elipse(float cx, float cy, float rx, float ry, Cor c, int segmentos);
void desenho_anel(float cx, float cy, float r_int, float r_ext, Cor c, int segmentos);

#endif /* DESENHO_H */
