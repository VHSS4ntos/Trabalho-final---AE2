/* =====================================================================
 *  render.h - OpenGL: cenario, HUD, telas e efeitos
 * ===================================================================== */
#ifndef RENDER_H
#define RENDER_H

#include "jogo.h"

int  render_iniciar(void);
void render_encerrar(void);

/* Largura logica que a tela cobre: VW na janela proporcional e mais larga
 * em telas cheias panoramicas, para nao deixar barras pretas. */
float render_largura_logica(int largura_drawable, int altura_drawable);

/* Prepara viewport, limpa a tela e a projecao logica. */
void render_iniciar_quadro(int largura_drawable, int altura_drawable);

void render_jogo(const Jogo *j);
void render_menu(const Jogo *j, int opcao);
void render_nome(const Jogo *j, const char *nome, int cursor);
void render_fim(const Jogo *j);
void render_ranking(const Jogo *j);
void render_ajuda(const Jogo *j);
void render_pausa(const Jogo *j);

#endif /* RENDER_H */
