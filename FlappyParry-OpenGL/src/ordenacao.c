#include <string.h>

#include "ordenacao.h"

static int vem_antes(const Registro *a, const Registro *b) {
    if (a->pontuacao != b->pontuacao) return a->pontuacao > b->pontuacao;
    if (a->tempo != b->tempo) return a->tempo > b->tempo;
    return strcmp(a->nome, b->nome) < 0;
}

static void trocar(Registro *a, Registro *b) {
    Registro t = *a;
    *a = *b;
    *b = t;
}

/* Lomuto com pivo do meio (evita o pior caso em vetor ja ordenado). */
static int particionar(Registro *v, int lo, int hi) {
    int i = lo - 1, k;
    trocar(&v[lo + (hi - lo) / 2], &v[hi]);
    for (k = lo; k < hi; k++) {
        if (vem_antes(&v[k], &v[hi])) {
            i++;
            trocar(&v[i], &v[k]);
        }
    }
    trocar(&v[i + 1], &v[hi]);
    return i + 1;
}

void quicksort_recursivo(Registro *v, int lo, int hi) {
    if (lo < hi) {
        int p = particionar(v, lo, hi);
        quicksort_recursivo(v, lo, p - 1);
        quicksort_recursivo(v, p + 1, hi);
    }
}
