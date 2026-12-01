/* =====================================================================
 *  arquivos.h - Save/Load do ranking em arquivos .txt
 *  Formato de cada linha: Nome;Pontuacao;Tempo
 * ===================================================================== */
#ifndef ARQUIVOS_H
#define ARQUIVOS_H

#include "tipos.h"

/* Acrescenta uma partida ao fim de ranking.txt. Retorna 1 se deu certo. */
int arquivos_salvar_partida(const Passaro *p);

/* Acrescenta "Nome;Pontuacao;Tempo" (usado no fim da sessao). */
int arquivos_salvar_resultado(const char *nome, int pontuacao, int tempo);

/* Le ranking.txt para um vetor alocado com malloc/realloc.
 * Devolve a quantidade; quem chama deve free(*vetor). */
int arquivos_carregar_ranking(Registro **vetor);

/* Guarda/recupera o ultimo nome usado (dest com MAX_NOME bytes). */
void arquivos_salvar_ultimo(const char *nome);
int  arquivos_carregar_ultimo(char *dest);

/* Remove ';' e caracteres de controle, apara espacos e define
 * "Anonimo" se o nome ficar vazio. */
void arquivos_sanitizar_nome(char *s);

#endif /* ARQUIVOS_H */
