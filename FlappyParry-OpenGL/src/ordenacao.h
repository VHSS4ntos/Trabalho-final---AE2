/* =====================================================================
 *  ordenacao.h - QuickSort recursivo do ranking
 * ===================================================================== */
#ifndef ORDENACAO_H
#define ORDENACAO_H

#include "tipos.h"

/* Ordena v[lo..hi]: maior pontuacao primeiro; empate por maior tempo;
 * persistindo, ordem alfabetica. Funcao recursiva. */
void quicksort_recursivo(Registro *v, int lo, int hi);

#endif /* ORDENACAO_H */
