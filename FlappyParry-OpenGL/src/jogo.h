/* =====================================================================
 *  jogo.h - Regras, fisica, muralhas, pedras e parry circular
 * ===================================================================== */
#ifndef JOGO_H
#define JOGO_H

#include "tipos.h"

/* Prepara uma nova partida reaproveitando a memoria ja alocada. */
void jogo_iniciar(Jogo *j, const char *nome);
/* Libera os vetores dinamicos. */
void jogo_destruir(Jogo *j);

/* Entrada: retornam 1 quando a acao realmente aconteceu. */
int jogo_pular(Jogo *j);
int jogo_parry(Jogo *j);

/* Avanca a simulacao. dt em segundos. */
void jogo_atualizar(Jogo *j, float dt);

/* Utilitario de mensagem do HUD (duracao <= 0 = permanente). */
void jogo_mensagem(Jogo *j, const char *txt, float duracao);

/* Velocidade atual do cenario (tiles/s), usada tambem no render. */
float jogo_velocidade_cenario(const Jogo *j);

/* Emite faiscas em coordenadas de TELA. */
void jogo_faiscas(Jogo *j, float x, float y, int qtd, float r, float g, float b,
                  float forca, int aditivo);

#endif /* JOGO_H */
