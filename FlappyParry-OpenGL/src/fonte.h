/* =====================================================================
 *  fonte.h - Texto pixel-art 8x8 desenhado em OpenGL
 * ===================================================================== */
#ifndef FONTE_H
#define FONTE_H

#include "desenho.h"

int  fonte_iniciar(void);
void fonte_encerrar(void);

/* escala 1 = 8px de altura. Aceita '\n'. */
void fonte_texto(float x, float y, int escala, Cor c, const char *txt);
void fonte_texto_contorno(float x, float y, int escala, Cor c, Cor contorno,
                          const char *txt);
void fonte_centro(float cx, float y, int escala, Cor c, const char *txt);
int  fonte_largura(const char *txt, int escala);
int  fonte_altura(int escala);

#endif /* FONTE_H */
