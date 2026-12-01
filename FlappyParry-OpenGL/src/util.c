#include <string.h>

#include "util.h"

/* xorshift32: rapido, deterministico e sem dependencias. */
static unsigned int proximo(unsigned int *estado) {
    unsigned int x = *estado ? *estado : 0x9E3779B9u;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *estado = x;
    return x;
}

int sorteio(unsigned int *estado, int n) {
    if (n <= 0) return 0;
    return (int)(proximo(estado) % (unsigned int)n);
}

float sorteio_f(unsigned int *estado) {
    return (float)(proximo(estado) >> 8) / 16777216.0f;
}

float limitar_f(float v, float mn, float mx) {
    return v < mn ? mn : (v > mx ? mx : v);
}

int limitar_i(int v, int mn, int mx) {
    return v < mn ? mn : (v > mx ? mx : v);
}

float lerp_f(float a, float b, float t) {
    return a + (b - a) * t;
}

void copiar_texto(char *dest, const char *src, int tam) {
    int i;
    if (!dest || tam <= 0) return;
    if (!src) { dest[0] = '\0'; return; }
    for (i = 0; i < tam - 1 && src[i]; i++) dest[i] = src[i];
    dest[i] = '\0';
}
