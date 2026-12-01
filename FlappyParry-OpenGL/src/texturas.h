/* =====================================================================
 *  texturas.h - Texturas OpenGL (sprite do passaro + arte procedural)
 * ===================================================================== */
#ifndef TEXTURAS_H
#define TEXTURAS_H

#include <GL/gl.h>

typedef struct {
    GLuint id;
    int    w, h;
} Textura;

/* Todo o acervo grafico do jogo. A arte medieval e gerada em memoria
 * (tijolos, castelos, nuvens, lua, rocha, pergaminho), sem assets extras. */
typedef struct {
    Textura sprite;          /* assets/sprite_sheet.png (6x2 quadros 48x48) */
    Textura pedra;           /* muralhas de tijolo                            */
    Textura chao;            /* piso de pedra                                 */
    Textura castelo_longe;   /* silhueta parallax distante                    */
    Textura castelo_perto;   /* silhueta parallax proxima                     */
    Textura nuvem;
    Textura lua;
    Textura rocha;
    Textura faisca;
    Textura papel;           /* pergaminho dos paineis                        */
} Texturas;

/* Cria todas as texturas. Retorna 1 em caso de sucesso. */
int  texturas_carregar(Texturas *t);
void texturas_liberar(Texturas *t);

/* Procura o sprite em alguns caminhos usuais (aceita rodar da raiz do
 * projeto ou de uma pasta de build). */
const char *texturas_caminho_sprite(void);

#endif /* TEXTURAS_H */
