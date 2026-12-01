#include <math.h>
#include <stdio.h>
#include <string.h>

#include "render.h"
#include "audio.h"
#include "desenho.h"
#include "fonte.h"
#include "texturas.h"
#include "util.h"

static Texturas tex;

/* Largura logica atual: VW no formato original e maior quando a tela e
 * panoramica (tela cheia), preservando a escala vertical dos elementos. */
static float largura_tela = (float)VW;

/* Paleta medieval ---------------------------------------------------- */
#define COR_OURO      0xD8B24A
#define COR_OURO_CLARO 0xF6DE9C
#define COR_MARROM    0x3A2418
#define COR_MARROM_ESC 0x24150D
#define COR_PERGA     0xE9D8AC
#define COR_VERMELHO  0x8E2F2A
#define COR_VERDE     0x5C7A3E
#define COR_ESCURO    0x120E1A

static Cor ouro(float a)      { return cor_rgb(COR_OURO, a); }
static Cor ouro_claro(float a){ return cor_rgb(COR_OURO_CLARO, a); }
static Cor marrom(float a)    { return cor_rgb(COR_MARROM, a); }
static Cor perga(float a)     { return cor_rgb(COR_PERGA, a); }

/* ------------------------------------------------------------------ */
/*  Inicializacao                                                      */
/* ------------------------------------------------------------------ */

int render_iniciar(void) {
    if (!texturas_carregar(&tex)) return 0;
    if (!fonte_iniciar()) { texturas_liberar(&tex); return 0; }
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    desenho_modo_normal();
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    return 1;
}

void render_encerrar(void) {
    fonte_encerrar();
    texturas_liberar(&tex);
}

float render_largura_logica(int dw, int dh) {
    float escala, largura;
    if (dw <= 0 || dh <= 0) return (float)VW;
    escala = (float)dh / (float)VH;
    if (escala <= 0.0f) return (float)VW;
    largura = (float)dw / escala;
    if (largura < (float)VW - 1.0f) return (float)VW;
    return largura;
}

void render_iniciar_quadro(int dw, int dh) {
    float escala, largura;
    int w, h, x, y;

    if (dw <= 0) dw = 1;
    if (dh <= 0) dh = 1;

    /* Tela mais larga que 768:852 (tela cheia panoramica): ocupa tudo e
     * alarga o mundo, sem barras. Tela mais estreita: letterbox normal. */
    escala = (float)dh / (float)VH;
    largura = (float)dw / escala;
    if (largura >= (float)VW - 1.0f) {
        glViewport(0, 0, dw, dh);
        largura_tela = largura;
    } else {
        escala = fminf((float)dw / (float)VW, (float)dh / (float)VH);
        w = (int)((float)VW * escala);
        h = (int)((float)VH * escala);
        x = (dw - w) / 2;
        y = (dh - h) / 2;
        glViewport(x, y, w, h);
        largura_tela = (float)VW;
    }

    glClearColor(0.018f, 0.014f, 0.028f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0.0, (double)largura_tela, (double)VH, 0.0, -1.0, 1.0);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    desenho_modo_normal();
}

/* ------------------------------------------------------------------ */
/*  Texto auxiliar                                                     */
/* ------------------------------------------------------------------ */

static void texto_direita(float xdir, float y, int esc, Cor c, const char *txt) {
    fonte_texto(xdir - (float)fonte_largura(txt, esc), y, esc, c, txt);
}

static float texto_quebrado(float cx, float y, int esc, Cor c, float maxw, const char *txt) {
    char linha[1024] = "";
    char palavra[160];
    const char *p = txt;
    while (*p) {
        int n = 0;
        char teste[1024];
        size_t lp;
        while (*p == ' ') p++;
        while (p[n] && p[n] != ' ' && n < (int)sizeof palavra - 1) {
            palavra[n] = p[n];
            n++;
        }
        palavra[n] = '\0';
        if (n == 0) break;
        lp = strlen(palavra);
        if (linha[0]) {
            size_t l = strlen(linha);
            if (l + 1 + lp >= sizeof teste) l = sizeof teste - lp - 2;
            memcpy(teste, linha, l);
            teste[l] = ' ';
            memcpy(teste + l + 1, palavra, lp + 1);
        } else {
            memcpy(teste, palavra, lp + 1);
        }
        if (linha[0] && fonte_largura(teste, esc) > (int)maxw) {
            fonte_centro(cx, y, esc, c, linha);
            y += 9.0f * (float)esc;
            memcpy(linha, palavra, lp + 1);
        } else {
            memcpy(linha, teste, strlen(teste) + 1);
        }
        p += n;
    }
    if (linha[0]) {
        fonte_centro(cx, y, esc, c, linha);
        y += 9.0f * (float)esc;
    }
    return y;
}

static void titulo_ornamento(float cx, float y, float largura, Cor c) {
    float metade = largura * 0.5f;
    desenho_ret(cx - metade, y, metade - 18, 2, c);
    desenho_ret(cx + 18, y, metade - 18, 2, c);
    glPushMatrix();
    glTranslatef(cx, y + 1, 0);
    glRotatef(45.0f, 0, 0, 1);
    desenho_ret(-4, -4, 8, 8, c);
    glPopMatrix();
}

/* ------------------------------------------------------------------ */
/*  Paineis de pergaminho                                              */
/* ------------------------------------------------------------------ */

static void painel(float x, float y, float w, float h) {
    Cor linha = marrom(0.9f);
    desenho_ret(x + 7, y + 9, w, h, cor_rgba(0, 0, 0, 0.38f));
    desenho_ret_tex(&tex.papel, x, y, w, h, 0, 0, w / 256.0f, h / 256.0f,
                    cor_rgba(255, 250, 232, 1.0f));

    /* moldura: madeira escura + filete dourado */
    desenho_ret(x - 5, y - 5, w + 10, 5, linha);
    desenho_ret(x - 5, y + h, w + 10, 5, linha);
    desenho_ret(x - 5, y, 5, h, linha);
    desenho_ret(x + w, y, 5, h, linha);

    desenho_ret(x - 2, y - 2, w + 4, 2, ouro(0.95f));
    desenho_ret(x - 2, y + h, w + 4, 2, ouro(0.95f));
    desenho_ret(x - 2, y, 2, h, ouro(0.95f));
    desenho_ret(x + w, y, 2, h, ouro(0.95f));

    /* cantos com rebites */
    desenho_circulo(x + 2, y + 2, 4.0f, ouro(1.0f), 12);
    desenho_circulo(x + w - 2, y + 2, 4.0f, ouro(1.0f), 12);
    desenho_circulo(x + 2, y + h - 2, 4.0f, ouro(1.0f), 12);
    desenho_circulo(x + w - 2, y + h - 2, 4.0f, ouro(1.0f), 12);

    /* vinheta suave nas bordas */
    desenho_ret_grad(x, y, w, 12, cor_rgba(70, 40, 15, 0.16f), cor_rgba(70, 40, 15, 0));
    desenho_ret_grad(x, y + h - 12, w, 12, cor_rgba(70, 40, 15, 0), cor_rgba(70, 40, 15, 0.16f));
}

static void titulo_painel(float cx, float y, int esc, const char *txt) {
    fonte_centro(cx, y + 2, esc, cor_rgba(90, 60, 25, 0.35f), txt);
    fonte_centro(cx, y, esc, marrom(1.0f), txt);
    titulo_ornamento(cx, y + (float)fonte_altura(esc) + 12.0f, 300.0f, ouro(0.75f));
}

/* ------------------------------------------------------------------ */
/*  Fundo: ceu, lua, nuvens, castelos, chao                            */
/* ------------------------------------------------------------------ */

static void desenhar_ceu(void) {
    float gy = (float)HUD_H + CHAO_Y * (float)TILE;
    desenho_ret_grad(0, 0, largura_tela, gy * 0.38f,
                     cor_rgb(0x2A4A80, 1), cor_rgb(0x4E5AA0, 1));
    desenho_ret_grad(0, gy * 0.38f, largura_tela, gy * 0.27f,
                     cor_rgb(0x4E5AA0, 1), cor_rgb(0x9A6B9E, 1));
    desenho_ret_grad(0, gy * 0.65f, largura_tela, gy * 0.35f,
                     cor_rgb(0x9A6B9E, 1), cor_rgb(0xE8A878, 1));
}

static void desenhar_estrelas(float tempo) {
    int i, total = (int)(largura_tela * 0.12f);
    if (total < 90) total = 90;
    for (i = 0; i < total; i++) {
        unsigned int h = (unsigned int)i * 2654435761u + 12345u;
        float x = (float)(h % (unsigned int)largura_tela);
        float y = 8.0f + (float)((h >> 12) % (unsigned int)((CHAO_Y * TILE) * 0.55f));
        float brilho = 0.35f + 0.55f * (0.5f + 0.5f * sinf(tempo * 1.6f + (float)i));
        float tam = (h & 3) == 0 ? 3.0f : 2.0f;
        desenho_ret(x, y, tam, tam, cor_rgba(255, 246, 214, brilho * 0.85f));
    }
}

static void desenhar_lua(float tempo) {
    float x = largura_tela - 152.0f;
    float y = 26.0f;
    float pulso = 0.88f + 0.04f * sinf(tempo * 0.7f);
    float cx = x + 48.0f, cy = y + 48.0f;
    desenho_modo_aditivo();
    desenho_ret_tex(&tex.lua, cx - 100 * pulso, cy - 100 * pulso, 200 * pulso, 200 * pulso,
                    0, 0, 1, 1, cor_rgba(255, 232, 170, 0.55f));
    desenho_modo_normal();
    desenho_ret_tex(&tex.lua, x, y, 96, 96, 0, 0, 1, 1, cor_rgba(255, 250, 230, 1.0f));
}

static void desenhar_nuvens(float scroll, float tempo) {
    int i, total = (int)(largura_tela / 270.0f) + 2;
    for (i = 0; i < total; i++) {
        float basex = 70.0f + (float)i * 270.0f;
        float larg = 240.0f + (float)(i % 3) * 50.0f;
        float x = fmodf(basex - scroll * (float)TILE * 0.10f, largura_tela + 420.0f) - 210.0f;
        float y = 40.0f + (float)((i * 53) % 120) + sinf(tempo * 0.25f + (float)i) * 4.0f;
        desenho_ret_tex(&tex.nuvem, x, y, larg, larg * 0.5f, 0, 0, 1, 1,
                        cor_rgba(226, 216, 240, 0.55f));
    }
}

static void desenhar_castelo(float scroll, float tempo) {
    float gy = (float)HUD_H + CHAO_Y * (float)TILE;
    const float larg_far = 674.0f, alt_far = 250.0f;
    const float larg_perto = 539.0f, alt_perto = 200.0f;
    float off_far = fmodf(scroll * (float)TILE * 0.10f, larg_far);
    float off_perto = fmodf(scroll * (float)TILE * 0.22f, larg_perto);
    float x;

    for (x = -off_far; x < largura_tela; x += larg_far)
        desenho_ret_tex(&tex.castelo_longe, x, gy - alt_far + 6, larg_far, alt_far,
                        0, 0, 1, 1, cor_rgba(150, 140, 205, 0.85f));
    for (x = -off_perto; x < largura_tela; x += larg_perto)
        desenho_ret_tex(&tex.castelo_perto, x, gy - alt_perto + 10, larg_perto, alt_perto,
                        0, 0, 1, 1, cor_rgba(205, 195, 245, 0.95f));

    /* nevoa na base das torres */
    desenho_ret_grad(0, gy - 70, largura_tela, 70,
                     cor_rgba(120, 95, 140, 0), cor_rgba(120, 95, 140, 0.16f));
    (void)tempo;
}

static void desenhar_tocha(float x, float gy, float tempo, float fase) {
    float fl = 0.82f + 0.18f * sinf(tempo * 11.0f + fase)
             + 0.08f * sinf(tempo * 23.0f + fase * 1.7f);
    float topo = gy - 52.0f;

    desenho_modo_aditivo();
    desenho_circulo(x, topo + 2, 34.0f * fl, cor_rgba(255, 150, 50, 0.10f), 24);
    desenho_circulo(x, topo + 2, 18.0f * fl, cor_rgba(255, 190, 80, 0.13f), 24);
    desenho_modo_normal();

    desenho_ret(x - 3, topo + 18, 6, gy - topo - 18, cor_rgba(62, 40, 24, 1));
    desenho_ret(x - 5, topo + 14, 10, 6, cor_rgba(88, 56, 32, 1));
    desenho_ret(x - 8, topo + 8, 16, 7, cor_rgba(58, 54, 62, 1));
    desenho_ret(x - 8, topo + 8, 16, 2, cor_rgba(110, 100, 105, 1));

    desenho_modo_aditivo();
    desenho_elipse(x, topo + 2, 8.0f * fl, 14.0f * fl, cor_rgba(255, 150, 40, 0.55f), 18);
    desenho_elipse(x - 1, topo, 5.0f * fl, 9.0f * fl, cor_rgba(255, 210, 90, 0.8f), 18);
    desenho_elipse(x + 1, topo - 2, 2.5f * fl, 5.0f * fl, cor_rgba(255, 248, 210, 0.9f), 14);
    desenho_modo_normal();
}

static void desenhar_tochas(const Jogo *j) {
    float gy = (float)HUD_H + CHAO_Y * (float)TILE;
    int inicio = (int)floorf(j->camera_x / 12.0f);
    int total = (int)(largura_tela / (12.0f * (float)TILE)) + 2;
    int k;
    for (k = -1; k <= total; k++) {
        float wx = (float)((inicio + k) * 12) + 6.0f;
        float x = (wx - j->camera_x) * (float)TILE;
        if (x > -50 && x < largura_tela + 50)
            desenhar_tocha(x, gy, j->tempo_total, wx);
    }
}

static void desenhar_chao(float scroll) {
    float gy = (float)HUD_H + CHAO_Y * (float)TILE;
    float altura = (float)VH - gy;
    float off = fmodf(scroll * (float)TILE, 64.0f);
    float x;
    if (altura < 4) altura = 4;

    desenho_ret(0, gy, largura_tela, altura, cor_rgba(20, 18, 24, 1));
    for (x = -off; x < largura_tela; x += 64.0f)
        desenho_ret_tex_tile(&tex.chao, x, gy, 64, altura, 1, altura / 64.0f,
                             cor_rgba(235, 235, 245, 1));

    desenho_ret(0, gy, largura_tela, 3, cor_rgba(150, 128, 88, 0.75f));
    desenho_ret(0, gy + 3, largura_tela, 3, cor_rgba(0, 0, 0, 0.30f));
    desenho_ret(0, (float)VH - 4, largura_tela, 4, cor_rgba(0, 0, 0, 0.35f));
}

static void desenhar_fundo(float scroll, float tempo) {
    desenhar_ceu();
    desenhar_estrelas(tempo);
    desenhar_lua(tempo);
    desenhar_nuvens(scroll, tempo);
    desenhar_castelo(scroll, tempo);
}

/* ------------------------------------------------------------------ */
/*  Muralhas                                                           */
/* ------------------------------------------------------------------ */

static void desenhar_muralha(const Jogo *j, const Cano *c) {
    float x = (c->x - j->camera_x) * (float)TILE;
    float w = (float)c->largura * (float)TILE;
    float y_gt = (float)HUD_H + (float)c->gap_y * (float)TILE;
    float y_gb = (float)HUD_H + (float)(c->gap_y + c->gap_altura) * (float)TILE;
    Cor tint = cor_rgba(255, 255, 255, 1);
    float capw, caph;
    int i;

    if (c->variante == 1) tint = cor_rgba(208, 232, 202, 1);
    else if (c->variante == 2) tint = cor_rgba(206, 200, 224, 1);

    capw = w + 16.0f;
    caph = 26.0f;

    /* colunas */
    desenho_ret_tex_tile(&tex.pedra, x, (float)HUD_H, w, y_gt - (float)HUD_H,
                         w / 64.0f, (y_gt - (float)HUD_H) / 64.0f, tint);
    desenho_ret_tex_tile(&tex.pedra, x, y_gb, w, (float)VH - y_gb,
                         w / 64.0f, ((float)VH - y_gb) / 64.0f, tint);

    /* sombreamento lateral */
    desenho_ret(x, (float)HUD_H, 5, y_gt - (float)HUD_H, cor_rgba(0, 0, 0, 0.22f));
    desenho_ret(x + w - 6, (float)HUD_H, 6, y_gt - (float)HUD_H, cor_rgba(0, 0, 0, 0.14f));
    desenho_ret(x + 2, (float)HUD_H, 2, y_gt - (float)HUD_H, cor_rgba(255, 255, 255, 0.10f));
    desenho_ret(x, y_gb, 5, (float)VH - y_gb, cor_rgba(0, 0, 0, 0.22f));
    desenho_ret(x + w - 6, y_gb, 6, (float)VH - y_gb, cor_rgba(0, 0, 0, 0.14f));
    desenho_ret(x + 2, y_gb, 2, (float)VH - y_gb, cor_rgba(255, 255, 255, 0.10f));

    /* setas/merlões do topo */
    desenho_ret_tex_tile(&tex.pedra, x - 8, y_gt - caph, capw, caph,
                         capw / 64.0f, caph / 64.0f, cor_rgba(245, 245, 245, 1));
    for (i = 0; i < 4; i++) {
        float mx = x - 8 + (float)i * (capw / 4.0f) + 4.0f;
        desenho_ret_tex_tile(&tex.pedra, mx, y_gt, capw / 4.0f - 8.0f, 8.0f,
                             1, 0.15f, cor_rgba(245, 245, 245, 1));
    }
    desenho_ret(x - 8, y_gt - caph, capw, 2, cor_rgba(255, 255, 255, 0.12f));
    desenho_ret(x - 8, y_gt - 3, capw, 3, cor_rgba(0, 0, 0, 0.35f));

    /* setas/merlões da base */
    desenho_ret_tex_tile(&tex.pedra, x - 8, y_gb, capw, caph,
                         capw / 64.0f, caph / 64.0f, cor_rgba(245, 245, 245, 1));
    for (i = 0; i < 4; i++) {
        float mx = x - 8 + (float)i * (capw / 4.0f) + 4.0f;
        desenho_ret_tex_tile(&tex.pedra, mx, y_gb - 8.0f, capw / 4.0f - 8.0f, 8.0f,
                             1, 0.15f, cor_rgba(245, 245, 245, 1));
    }
    desenho_ret(x - 8, y_gb, capw, 3, cor_rgba(0, 0, 0, 0.35f));
    desenho_ret(x - 8, y_gb + caph - 2, capw, 2, cor_rgba(0, 0, 0, 0.28f));

    /* sombra projetada na abertura */
    desenho_ret_grad(x, y_gt, w, 18, cor_rgba(0, 0, 0, 0.30f), cor_rgba(0, 0, 0, 0));
    desenho_ret_grad(x, y_gb - 18, w, 18, cor_rgba(0, 0, 0, 0), cor_rgba(0, 0, 0, 0.30f));

    /* seteira iluminada */
    if (y_gt - (float)HUD_H > 150) {
        float sy = y_gt - 96;
        desenho_ret(x + w / 2 - 4, sy, 8, 16, cor_rgba(35, 24, 20, 1));
        desenho_ret(x + w / 2 - 2, sy + 3, 4, 10, cor_rgba(255, 176, 88, 0.75f));
        desenho_modo_aditivo();
        desenho_circulo(x + w / 2, sy + 8, 14, cor_rgba(255, 150, 60, 0.10f), 16);
        desenho_modo_normal();
    }
    if ((float)VH - y_gb > 150) {
        float sy = y_gb + 80;
        desenho_ret(x + w / 2 - 4, sy, 8, 16, cor_rgba(35, 24, 20, 1));
        desenho_ret(x + w / 2 - 2, sy + 3, 4, 10, cor_rgba(255, 176, 88, 0.75f));
        desenho_modo_aditivo();
        desenho_circulo(x + w / 2, sy + 8, 14, cor_rgba(255, 150, 60, 0.10f), 16);
        desenho_modo_normal();
    }
}

/* ------------------------------------------------------------------ */
/*  Passaro, pedras e parry                                            */
/* ------------------------------------------------------------------ */

static void desenhar_sprite_passaro(float cx, float cy, float escala, float ang,
                                    int linha, int quadro, Cor tint) {
    float u0 = (float)(quadro * 48) / 288.0f;
    float u1 = (float)(quadro * 48 + 48) / 288.0f;
    float v0 = (float)(linha * 48) / 96.0f;
    float v1 = (float)(linha * 48 + 41) / 96.0f;
    glPushMatrix();
    glTranslatef(cx, cy, 0);
    glRotatef(ang, 0, 0, 1);
    desenho_ret_tex(&tex.sprite, -20.0f * escala, -20.0f * escala,
                    48.0f * escala, 41.0f * escala, u0, v0, u1, v1, tint);
    glPopMatrix();
}

static void desenhar_passaro(const Jogo *j) {
    const Passaro *p = &j->passaro;
    float cx = PASSARO_X * (float)TILE;
    float cy = (float)HUD_H + p->y * (float)TILE;
    int linha = 0, quadro;
    Cor tint = cor_rgba(255, 255, 255, 1);

    if (p->parry_ativo > 0.0f) {
        float prog = 1.0f - p->parry_ativo / PARRY_DURACAO;
        linha = 1;
        quadro = (int)(prog * 6.0f);
        if (quadro > 5) quadro = 5;
    } else {
        quadro = (int)(p->anim * 9.0f) % 6;
    }

    if (!p->vivo) tint = cor_rgba(200, 195, 210, 1);

    if (p->flash > 0.0f) {
        desenho_modo_aditivo();
        desenho_circulo(cx, cy, (28.0f + 14.0f * p->flash) * PASSARO_ESCALA,
                        cor_rgba(255, 220, 120, p->flash * 0.75f), 24);
        desenho_modo_normal();
    }

    desenhar_sprite_passaro(cx, cy, PASSARO_ESCALA, p->tilt, linha, quadro, tint);
}

static void desenhar_sombra_passaro(const Jogo *j) {
    float gy = (float)HUD_H + CHAO_Y * (float)TILE;
    float cx = PASSARO_X * (float)TILE;
    float dist = fabsf(gy - ((float)HUD_H + j->passaro.y * (float)TILE));
    float altura = limitar_f(1.0f - dist / (float)(VH - HUD_H), 0.25f, 1.0f);
    desenho_elipse(cx, gy + 8, 26.0f * altura * PASSARO_ESCALA,
                   6.0f * altura * PASSARO_ESCALA,
                   cor_rgba(0, 0, 0, 0.28f * altura), 20);
}

static void desenhar_pedra(const Jogo *j, const Pedra *r) {
    float x = (r->x - j->camera_x) * (float)TILE;
    float y = (float)HUD_H + r->y * (float)TILE;
    float tam = 45.6f;
    Cor tint;

    if (x < -60 || x > largura_tela + 60 || y < -60 || y > VH + 60) return;

    if (r->status == PEDRA_REBATIDA) {
        float a = limitar_f(r->vida / 0.50f, 0.0f, 1.0f);
        desenho_modo_aditivo();
        desenho_circulo(x, y, 18.0f * a, cor_rgba(255, 200, 80, 0.24f * a), 18);
        desenho_modo_normal();
        tint = cor_rgba(255, 210, 110, a);
        desenho_ret_tex_rot(&tex.rocha, x, y, tam * (1.0f + (1.0f - a) * 0.28f),
                            tam * (1.0f + (1.0f - a) * 0.28f), r->rot, tint);
        return;
    }

    /* halo quente: separa a pedra do ceu e das muralhas */
    desenho_modo_aditivo();
    desenho_ret_tex_rot(&tex.rocha, x, y, tam * 1.34f, tam * 1.34f, r->rot,
                        cor_rgba(255, 168, 64, 0.34f));
    desenho_modo_normal();

    /* rastro */
    desenho_ret_tex_rot(&tex.rocha, x - r->vx * 3.0f, y - r->vy * 3.0f,
                        tam * 0.85f, tam * 0.85f, r->rot - 20.0f,
                        cor_rgba(255, 190, 130, 0.22f));
    desenho_ret_tex_rot(&tex.rocha, x - r->vx * 1.5f, y - r->vy * 1.5f,
                        tam * 0.95f, tam * 0.95f, r->rot - 10.0f,
                        cor_rgba(255, 210, 155, 0.30f));

    tint = (r->variante == 0) ? cor_rgba(255, 244, 226, 1)
         : (r->variante == 1) ? cor_rgba(255, 232, 208, 1)
         : (r->variante == 2) ? cor_rgba(255, 238, 200, 1)
                              : cor_rgba(250, 226, 232, 1);
    desenho_ret_tex_rot(&tex.rocha, x, y, tam, tam, r->rot, tint);
}

static void runas_circulo(float cx, float cy, float raio, float ang0, int qtd,
                          float tam, Cor c) {
    int i;
    for (i = 0; i < qtd; i++) {
        float a = ang0 + (float)i * 6.2831853f / (float)qtd;
        glPushMatrix();
        glTranslatef(cx + cosf(a) * raio, cy + sinf(a) * raio, 0);
        glRotatef(a * 57.29578f + 90.0f, 0, 0, 1);
        desenho_ret(-tam * 0.18f, -tam * 0.5f, tam * 0.36f, tam, c);
        desenho_ret(-tam * 0.5f, -tam * 0.18f, tam, tam * 0.36f, c);
        glPopMatrix();
    }
}

static void desenhar_parry(const Jogo *j) {
    const Passaro *p = &j->passaro;
    float cx = PASSARO_X * (float)TILE;
    float cy = (float)HUD_H + p->y * (float)TILE;
    float prog, a, r, esp;

    if (p->parry_ativo <= 0.0f) return;
    prog = 1.0f - p->parry_ativo / PARRY_DURACAO;
    a = 0.95f * (1.0f - prog * 0.62f);
    r = p->parry_raio * (float)TILE;
    /* espessura acompanha o raio: o anel fica compacto do inicio ao fim */
    esp = limitar_f(r * 0.10f, 2.5f, 9.0f);

    desenho_modo_aditivo();

    desenho_circulo(cx, cy, r * 0.96f, cor_rgba(255, 196, 80, 0.035f), 40);
    desenho_anel(cx, cy, r - esp, r + esp, cor_rgba(255, 214, 110, a), 56);
    desenho_anel(cx, cy, r - esp * 2.3f, r - esp * 1.15f, cor_rgba(255, 170, 60, a * 0.30f), 48);
    desenho_anel(cx, cy, r + esp * 1.15f, r + esp * 2.3f, cor_rgba(255, 245, 210, a * 0.24f), 48);

    /* raios */
    {
        int i;
        glLineWidth(1.5f);
        glBegin(GL_LINES);
        for (i = 0; i < 24; i++) {
            float ang = (float)i * 6.2831853f / 24.0f + j->tempo_total * 0.7f;
            float ca = cosf(ang), sa = sinf(ang);
            float ra = r - esp * 1.6f, rb = r + esp * 2.4f;
            glColor4f(1.0f, 0.86f, 0.45f, a * 0.22f);
            glVertex2f(cx + ca * ra, cy + sa * ra);
            glColor4f(1.0f, 0.95f, 0.75f, a * 0.04f);
            glVertex2f(cx + ca * rb, cy + sa * rb);
        }
        glEnd();
        glLineWidth(1.0f);
    }

    /* runas girando */
    runas_circulo(cx, cy, r, j->tempo_total * 2.2f, 8,
                  limitar_f(r * 0.095f, 4.0f, 9.0f),
                  cor_rgba(255, 232, 160, a * 0.95f));
    runas_circulo(cx, cy, r * 0.66f, -j->tempo_total * 1.6f, 5,
                  limitar_f(r * 0.065f, 3.0f, 6.0f),
                  cor_rgba(255, 210, 120, a * 0.50f));

    /* nucleo */
    desenho_circulo(cx, cy, 8.0f + 3.0f * sinf(j->tempo_total * 24.0f),
                    cor_rgba(255, 235, 170, a * 0.28f), 18);
    desenho_modo_normal();
}

static void desenhar_particulas(const Jogo *j) {
    int i;
    desenho_modo_aditivo();
    for (i = 0; i < j->n_particulas; i++) {
        const Particula *p = &j->particulas[i];
        float a;
        if (!p->brilho) continue;
        a = p->vida / p->vida_max;
        desenho_ret_tex(&tex.faisca, p->x - p->tam * 1.4f, p->y - p->tam * 1.4f,
                        p->tam * 2.8f, p->tam * 2.8f, 0, 0, 1, 1,
                        cor_rgba((int)(p->r * 255), (int)(p->g * 255), (int)(p->b * 255), a));
    }
    desenho_modo_normal();
    for (i = 0; i < j->n_particulas; i++) {
        const Particula *p = &j->particulas[i];
        float a;
        if (p->brilho) continue;
        a = p->vida / p->vida_max;
        desenho_circulo(p->x, p->y, p->tam * 0.55f,
                        cor_rgba((int)(p->r * 255), (int)(p->g * 255), (int)(p->b * 255), a * 0.9f), 8);
    }
}

/* ------------------------------------------------------------------ */
/*  HUD                                                                */
/* ------------------------------------------------------------------ */

static void desenhar_hud(const Jogo *j) {
    const Passaro *p = &j->passaro;
    char buf[64];
    float prontidao = 1.0f - p->parry_recarga / PARRY_RECARGA;
    float cx = largura_tela * 0.5f;
    float bx = cx - 100.0f;
    Cor estado;

    desenho_ret_grad(0, 0, largura_tela, HUD_H, cor_rgb(0x1D1626, 1), cor_rgb(0x0D0A13, 1));
    desenho_ret(0, HUD_H - 6, largura_tela, 3, ouro(0.9f));
    desenho_ret(0, HUD_H - 3, largura_tela, 3, cor_rgba(60, 42, 20, 1));
    desenho_ret(0, 0, largura_tela, 3, cor_rgb(0x2F2438, 1));

    /* linhas divisórias em volta do medidor central */
    desenho_ret(cx - 134.0f, 10, 1, HUD_H - 26, cor_rgba(216, 178, 74, 0.18f));
    desenho_ret(cx + 134.0f, 10, 1, HUD_H - 26, cor_rgba(216, 178, 74, 0.18f));

    /* esquerda: pontuacao */
    fonte_texto(22, 12, 1, perga(0.65f), "PONTOS");
    snprintf(buf, sizeof buf, "%06d", p->pontos);
    fonte_texto(23, 28, 3, cor_rgba(70, 45, 12, 0.55f), buf);
    fonte_texto(22, 26, 3, ouro_claro(1.0f), buf);

    /* centro: parry circular */
    fonte_centro(cx, 10, 1, perga(0.65f), "PARRY CIRCULAR [F]");

    desenho_ret(bx - 2, 26, 204, 14, cor_rgba(5, 4, 8, 0.9f));
    desenho_ret(bx, 28, 200, 10, cor_rgba(45, 36, 52, 1));
    if (prontidao > 1.0f) prontidao = 1.0f;
    if (prontidao < 0.0f) prontidao = 0.0f;
    if (p->parry_ativo > 0.0f) {
        float pulso = 0.75f + 0.25f * sinf(j->tempo_total * 18.0f);
        estado = cor_rgba(255, 236, 160, pulso);
    } else if (p->parry_recarga <= 0.0f) {
        float pulso = 0.7f + 0.3f * sinf(j->tempo_total * 6.0f);
        estado = cor_rgba(255, 214, 100, pulso);
    } else {
        estado = cor_rgba(196, 158, 70, 0.85f);
    }
    desenho_ret(bx + 2, 30, 196.0f * prontidao, 6, estado);

    if (p->parry_ativo > 0.0f) {
        fonte_centro(cx, 44, 1, ouro_claro(1.0f), "ATIVO - 360 GRAUS");
    } else if (p->parry_recarga <= 0.0f) {
        fonte_centro(cx, 44, 1, ouro_claro(0.95f), "PRONTO");
    } else {
        fonte_centro(cx, 44, 1, perga(0.55f), "RECARGA");
    }
    fonte_centro(cx, 58, 1, perga(0.38f), "REBATE PEDRAS EM TODAS AS DIRECOES");

    /* direita: tempo e parries (rotulos e valores alinhados a direita) */
    texto_direita(largura_tela - 24.0f, 10, 1, perga(0.65f), "TEMPO");
    snprintf(buf, sizeof buf, "%d s", p->tempo_s);
    texto_direita(largura_tela - 24.0f, 22, 2, perga(1.0f), buf);

    texto_direita(largura_tela - 24.0f, 46, 1, perga(0.65f), "PARRIES");
    snprintf(buf, sizeof buf, "%d", p->parries);
    texto_direita(largura_tela - 24.0f, 58, 2, ouro_claro(1.0f), buf);
}

/* ------------------------------------------------------------------ */
/*  Cena de jogo                                                       */
/* ------------------------------------------------------------------ */

static void mensagem_hud(const Jogo *j) {
    float a = 1.0f;
    if (!j->mensagem[0]) return;
    if (j->msg_timer > 0.0f) {
        a = limitar_f(j->msg_timer * 2.2f, 0.0f, 1.0f);
    }
    fonte_texto_contorno(largura_tela * 0.5f - (float)fonte_largura(j->mensagem, 2) * 0.5f,
                         (float)HUD_H + 16.0f, 2,
                         cor_rgba(255, 232, 160, a), cor_rgba(45, 24, 8, a * 0.9f),
                         j->mensagem);
}

static void desenhar_pronto(const Jogo *j) {
    float pulso = 0.75f + 0.25f * sinf(j->tempo_total * 3.0f);
    float cx = largura_tela * 0.5f;
    float x = cx - 280.0f;
    float y = 500.0f;
    painel(x, y, 560, 280);
    fonte_centro(cx, y + 22, 4, marrom(1.0f), "FLAPPY PARRY");
    fonte_centro(cx, y + 64, 2, cor_rgba(122, 45, 32, 1), "A BATALHA COMECA!");
    fonte_centro(cx, y + 106, 2, marrom(0.95f), "ESPACO / W   VOAR");
    fonte_centro(cx, y + 136, 2, marrom(0.95f), "F   PARRY CIRCULAR (360 GRAUS)");
    fonte_centro(cx, y + 168, 2, cor_rgba(90, 70, 45, 1),
                 "Desvie e rebata as pedras.");
    fonte_centro(cx, y + 220, 2,
                 cor_rgba(160, 40, 30, pulso), "PRESSIONE ESPACO PARA COMECAR");
}

void render_jogo(const Jogo *j) {
    desenhar_fundo(j->camera_x, j->tempo_total);
    desenhar_tochas(j);

    glPushMatrix();
    if (j->shake > 0.0f) {
        float s = j->shake;
        glTranslatef(sinf(j->tempo_total * 91.0f) * 7.0f * s,
                     cosf(j->tempo_total * 73.0f) * 5.0f * s, 0);
    }

    {
        int i;
        for (i = 0; i < j->n_canos; i++) desenhar_muralha(j, &j->canos[i]);
    }
    desenhar_chao(j->camera_x);
    desenhar_sombra_passaro(j);
    {
        int i;
        for (i = 0; i < j->n_pedras; i++) desenhar_pedra(j, &j->pedras[i]);
    }
    desenhar_parry(j);
    desenhar_passaro(j);
    desenhar_particulas(j);
    glPopMatrix();

    desenhar_hud(j);
    mensagem_hud(j);

    if (!j->iniciado) desenhar_pronto(j);

    if (j->flash_tela > 0.0f)
        desenho_ret(0, (float)HUD_H, largura_tela, (float)VH - HUD_H,
                    cor_rgba(255, 210, 120, limitar_f(j->flash_tela * 0.55f, 0, 1)));

    /* borda interna do quadro */
    desenho_ret(0, (float)HUD_H, largura_tela, 2, cor_rgba(0, 0, 0, 0.30f));
}

/* ------------------------------------------------------------------ */
/*  Menu                                                               */
/* ------------------------------------------------------------------ */

static void anel_decorativo(float cx, float cy, float r, float tempo) {
    desenho_modo_aditivo();
    desenho_anel(cx, cy, r - 3, r + 3, cor_rgba(255, 210, 110, 0.30f), 64);
    desenho_anel(cx, cy, r - 20, r - 15, cor_rgba(255, 180, 70, 0.16f), 48);
    runas_circulo(cx, cy, r + 18, tempo * 0.8f, 8, 8, cor_rgba(255, 220, 140, 0.35f));
    desenho_modo_normal();
}

void render_menu(const Jogo *j, int opcao) {
    static const char *rotulos[4] = { "JOGAR", "RANKING", "COMO JOGAR", "SAIR" };
    float cx = largura_tela * 0.5f;
    int i;
    float y;

    desenhar_fundo(j->tempo_total * 2.0f, j->tempo_total);

    fonte_texto_contorno(cx - (float)fonte_largura("FLAPPY PARRY", 6) * 0.5f, 54, 6,
                         ouro_claro(1.0f), cor_rgba(30, 16, 6, 1.0f), "FLAPPY PARRY");
    fonte_centro(cx, 118, 2, perga(0.95f), "A LENDA DO CAVALEIRO ALADO");
    titulo_ornamento(cx, 150, 420, ouro(0.7f));

    anel_decorativo(cx, 286, 78, j->tempo_total);
    {
        int quadro = (int)(j->tempo_total * 9.0f) % 6;
        float bob = sinf(j->tempo_total * 2.0f) * 5.0f;
        desenhar_sprite_passaro(cx, 286 + bob, 3.0f, -4.0f + bob * 0.3f, 0, quadro,
                                cor_rgba(255, 255, 255, 1));
    }

    painel(cx - 170.0f, 404, 340, 292);
    for (i = 0; i < 4; i++) {
        y = 418.0f + (float)i * 64.0f;
        if (i == opcao) {
            desenho_ret(cx - 156.0f, y, 312, 50, cor_rgba(122, 45, 32, 0.95f));
            desenho_ret(cx - 156.0f, y, 4, 50, ouro(1.0f));
            fonte_centro(cx, y + 12, 2, ouro_claro(1.0f), rotulos[i]);
            desenho_ret(cx - 144.0f, y + 20, 10, 10, ouro(1.0f));
        } else {
            fonte_centro(cx, y + 12, 2, marrom(0.9f), rotulos[i]);
        }
    }

    desenho_ret(0, 766, largura_tela, 46, cor_rgba(8, 5, 12, 0.55f));
    fonte_centro(cx, 786, 2, perga(0.80f),
                 "SETAS/W-S ESCOLHE   ENTER OK   ESC SAI");
    fonte_texto(18, (float)VH - 22, 1, perga(0.45f), "FLAPPY PARRY - OPENGL");
    texto_direita(largura_tela - 18, (float)VH - 22, 1, perga(0.45f),
                  audio_ativo() ? "SOM: LIGADO (M)" : "SOM: DESLIGADO (M)");
}

/* ------------------------------------------------------------------ */
/*  Nome do jogador                                                    */
/* ------------------------------------------------------------------ */

void render_nome(const Jogo *j, const char *nome, int cursor) {
    float cx = largura_tela * 0.5f;
    float x = cx - 220.0f, y = 236, w = 440, h = 300;
    float bx = x + 20.0f, by = 330, bw = 400, bh = 58;
    int pisca = ((int)(j->tempo_total * 2.5f)) % 2 == 0;

    desenhar_fundo(j->tempo_total * 2.0f, j->tempo_total);
    painel(x, y, w, h);
    titulo_painel(cx, y + 24, 2, "NOME DO CAVALEIRO");

    desenho_ret(bx - 3, by - 3, bw + 6, bh + 6, marrom(0.95f));
    desenho_ret(bx, by, bw, bh, cor_rgba(246, 236, 206, 1));
    desenho_ret(bx + 4, by + 4, bw - 8, 2, cor_rgba(120, 90, 45, 0.35f));

    fonte_texto(bx + 14, by + 18, 2, marrom(1.0f), nome);
    if (cursor && pisca) {
        float larg = (float)fonte_largura(nome, 2);
        desenho_ret(bx + 14 + larg, by + 16, 3, 22, cor_rgba(122, 45, 32, 0.9f));
    }

    fonte_centro(cx, y + 178, 2, cor_rgba(90, 70, 45, 1), "ENTER confirma.");
    fonte_centro(cx, y + 202, 2, cor_rgba(90, 70, 45, 1),
                 "Vazio = ultimo nome.");
    fonte_centro(cx, y + 232, 2, marrom(0.9f), "MAXIMO 20 CARACTERES");
    fonte_centro(cx, y + 266, 2, cor_rgba(122, 45, 32, 1), "ESC  VOLTAR AO MENU");
    (void)j;
}

/* ------------------------------------------------------------------ */
/*  Fim de jogo                                                        */
/* ------------------------------------------------------------------ */

void render_fim(const Jogo *j) {
    float cx = largura_tela * 0.5f;
    float x = cx - 220.0f, y = 160, w = 440, h = 520;
    char buf[128];
    const Passaro *p = &j->passaro;
    Jogo cena = *j;

    cena.mensagem[0] = '\0';
    render_jogo(&cena);
    desenho_ret(0, 0, largura_tela, VH, cor_rgba(8, 5, 12, 0.62f));

    painel(x, y, w, h);
    fonte_centro(cx, y + 22, 4, cor_rgba(130, 36, 28, 1), "VOCE CAIU!");
    titulo_ornamento(cx, y + 68, 240, ouro(0.7f));

    texto_quebrado(cx, y + 92, 2, marrom(0.95f), 380, j->causa[0] ? j->causa : "A batalha terminou.");

    if (j->novo_recorde) {
        float pulso = 0.7f + 0.3f * sinf(j->tempo_total * 6.0f);
        fonte_centro(cx, y + 160, 2, cor_rgba(190, 60, 30, pulso), "NOVO RECORDE DO REINO!");
    }

    desenho_ret(x + 40, y + 196, w - 80, 2, ouro(0.55f));

    fonte_texto(x + 52, y + 216, 1, cor_rgba(90, 70, 45, 1), "PONTOS");
    snprintf(buf, sizeof buf, "%d", p->pontos);
    fonte_texto(x + 52, y + 230, 4, marrom(1.0f), buf);

    fonte_texto(x + 260, y + 220, 1, cor_rgba(90, 70, 45, 1), "TEMPO");
    snprintf(buf, sizeof buf, "%d s", p->tempo_s);
    fonte_texto(x + 260, y + 236, 2, marrom(1.0f), buf);

    fonte_texto(x + 260, y + 272, 1, cor_rgba(90, 70, 45, 1), "PARRIES");
    snprintf(buf, sizeof buf, "%d", p->parries);
    fonte_texto(x + 260, y + 288, 2, marrom(1.0f), buf);

    desenho_ret(x + 40, y + 330, w - 80, 2, ouro(0.55f));

    fonte_centro(cx, y + 360, 2, cor_rgba(122, 45, 32, 1), "ENTER   NOVA PARTIDA");
    fonte_centro(cx, y + 394, 2, marrom(0.9f), "ESC   MENU PRINCIPAL");
    fonte_centro(cx, y + 440, 1, cor_rgba(90, 70, 45, 1),
                 "DICA: o anel do parry protege os 360 graus ao redor do passaro.");
}

/* ------------------------------------------------------------------ */
/*  Ranking                                                            */
/* ------------------------------------------------------------------ */

void render_ranking(const Jogo *j) {
    float cx = largura_tela * 0.5f;
    float x = cx - 320.0f, y = 54, w = 640, h = 744;
    int i, n;

    desenhar_fundo(j->tempo_total * 2.0f, j->tempo_total);
    painel(x, y, w, h);
    titulo_painel(cx, y + 24, 3, "HALL DA FAMA");

    fonte_texto(x + 40, y + 104, 1, cor_rgba(110, 85, 50, 1), "POS");
    fonte_texto(x + 108, y + 104, 1, cor_rgba(110, 85, 50, 1), "CAVALEIRO");
    texto_direita(x + 516, y + 104, 1, cor_rgba(110, 85, 50, 1), "PONTOS");
    texto_direita(x + 600, y + 104, 1, cor_rgba(110, 85, 50, 1), "TEMPO");
    desenho_ret(x + 30, y + 120, w - 60, 2, ouro(0.55f));

    if (j->n_ranking == 0) {
        fonte_centro(cx, y + 240, 2, marrom(0.9f), "Nenhuma partida registrada.");
        fonte_centro(cx, y + 270, 2, marrom(0.9f), "Va jogar, cavaleiro!");
    } else {
        n = j->n_ranking < TOP_RANKING ? j->n_ranking : TOP_RANKING;
        for (i = 0; i < n; i++) {
            float ry = y + 142.0f + (float)i * 44.0f;
            const Registro *r = &j->ranking[i];
            Cor cor_nome = marrom(0.95f);
            char buf[32];

            if (i == 0) cor_nome = cor_rgba(138, 88, 14, 1);
            else if (i == 1) cor_nome = cor_rgba(82, 82, 94, 1);
            else if (i == 2) cor_nome = cor_rgba(118, 66, 30, 1);

            if (i < 3)
                desenho_circulo(x + 50, ry + 9, 14, ouro(0.20f), 18);
            snprintf(buf, sizeof buf, "%d", i + 1);
            fonte_texto(x + 44, ry, 2, i < 3 ? ouro(0.95f) : cor_rgba(120, 100, 70, 1), buf);

            fonte_texto(x + 108, ry, 2, cor_nome, r->nome);
            snprintf(buf, sizeof buf, "%d", r->pontuacao);
            texto_direita(x + 516, ry, 2, cor_nome, buf);
            snprintf(buf, sizeof buf, "%d s", r->tempo);
            texto_direita(x + 600, ry, 2, cor_nome, buf);

            if (i < n - 1)
                desenho_ret(x + 30, ry + 30, w - 60, 1, cor_rgba(120, 90, 45, 0.22f));
        }
    }

    fonte_centro(cx, y + h - 56, 2, cor_rgba(122, 45, 32, 1), "ENTER / ESC   VOLTAR");
    fonte_centro(cx, y + h - 24, 1, cor_rgba(90, 70, 45, 1),
                 "As melhores pontuacoes do reino, ordenadas por QuickSort.");
}

/* ------------------------------------------------------------------ */
/*  Ajuda                                                              */
/* ------------------------------------------------------------------ */

static void linha_controle(float x, float y, const char *tecla, const char *desc) {
    float larg = (float)fonte_largura(tecla, 2) + 18.0f;
    desenho_ret(x, y - 4, larg, 30, marrom(0.92f));
    desenho_ret(x + 3, y - 1, larg - 6, 24, cor_rgba(246, 236, 206, 1));
    fonte_texto(x + 9, y + 2, 2, marrom(1.0f), tecla);
    fonte_texto(x + larg + 16, y + 2, 2, marrom(0.95f), desc);
}

void render_ajuda(const Jogo *j) {
    float cx = largura_tela * 0.5f;
    float x = cx - 320.0f, y = 32, w = 640, h = 792;
    float yy;

    desenhar_fundo(j->tempo_total * 2.0f, j->tempo_total);
    painel(x, y, w, h);
    titulo_painel(cx, y + 22, 3, "COMO JOGAR");

    yy = y + 96;
    fonte_texto(x + 46, yy, 2, cor_rgba(122, 45, 32, 1), "CONTROLES");
    yy += 30;
    linha_controle(x + 46, yy, "ESPACO / W", "voar (bater asas)"); yy += 34;
    linha_controle(x + 46, yy, "F", "parry circular");          yy += 34;
    linha_controle(x + 46, yy, "P / ESC", "pausar");             yy += 34;
    linha_controle(x + 46, yy, "M", "liga/desliga o som");      yy += 34;
    linha_controle(x + 46, yy, "F11", "tela cheia");            yy += 42;

    fonte_texto(x + 46, yy, 2, cor_rgba(122, 45, 32, 1), "O PARRY DE 360 GRAUS");
    yy += 28;
    yy = texto_quebrado(cx, yy, 2, marrom(0.95f), 600,
                        "O anel dourado nasce no passaro e se expande em todas as "
                        "direcoes. Tudo o que atravessar o anel e rebatido. A recarga "
                        "e curta, entao use o parry sempre que precisar.");
    yy += 8;

    fonte_texto(x + 46, yy, 2, cor_rgba(122, 45, 32, 1), "OBJETIVO");
    yy += 28;
    yy = texto_quebrado(cx, yy, 2, marrom(0.95f), 600,
                        "Atravesse as aberturas das muralhas e sobreviva o maximo "
                        "possivel. Bater no chao, numa muralha ou levar uma pedra "
                        "encerra a partida.");
    yy += 8;

    fonte_texto(x + 46, yy, 2, cor_rgba(122, 45, 32, 1), "PONTUACAO");
    yy += 28;
    texto_quebrado(cx, yy, 2, marrom(0.95f), 600,
                   "10 pontos por segundo vivo + 50 por pedra rebatida.");

    desenho_ret(x + 40, y + h - 170, w - 80, 2, ouro(0.55f));
    {
        int quadro = (int)(j->tempo_total * 9.0f) % 6;
        desenhar_sprite_passaro(x + 84, y + h - 120, PASSARO_ESCALA, 0, 0, quadro,
                                cor_rgba(255, 255, 255, 1));
    }
    fonte_texto(x + 146, y + h - 140, 2, marrom(0.9f), "O CAVALEIRO ALADO");
    fonte_texto(x + 146, y + h - 112, 1, cor_rgba(90, 70, 45, 1),
                "Voce e o passaro de elmo e escudo dourado.");

    fonte_centro(cx, y + h - 44, 2, cor_rgba(122, 45, 32, 1), "ENTER / ESC   VOLTAR");
}

/* ------------------------------------------------------------------ */
/*  Pausa                                                              */
/* ------------------------------------------------------------------ */

void render_pausa(const Jogo *j) {
    float cx = largura_tela * 0.5f;
    float x = cx - 220.0f, y = 300, w = 440, h = 270;
    char buf[64];

    render_jogo(j);
    desenho_ret(0, 0, largura_tela, VH, cor_rgba(8, 5, 12, 0.55f));
    painel(x, y, w, h);
    titulo_painel(cx, y + 22, 3, "PAUSADO");

    snprintf(buf, sizeof buf, "PONTOS  %d", j->passaro.pontos);
    fonte_centro(cx, y + 96, 2, marrom(0.95f), buf);

    fonte_centro(cx, y + 146, 2, cor_rgba(122, 45, 32, 1), "P / ESC   CONTINUAR");
    fonte_centro(cx, y + 180, 2, marrom(0.9f), "Q   VOLTAR AO MENU");
    fonte_centro(cx, y + 214, 1, cor_rgba(90, 70, 45, 1),
                 audio_ativo() ? "SOM LIGADO (M)" : "SOM DESLIGADO (M)");
}
