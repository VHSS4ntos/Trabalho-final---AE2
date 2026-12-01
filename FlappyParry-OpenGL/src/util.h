#ifndef UTIL_H
#define UTIL_H

/* Numero aleatorio inteiro em [0, n) com o estado do jogo. */
int   sorteio(unsigned int *estado, int n);
/* Float em [0, 1). */
float sorteio_f(unsigned int *estado);
/* Prende v em [mn, mx]. */
float limitar_f(float v, float mn, float mx);
int   limitar_i(int v, int mn, int mx);
/* Interpolacao linear. */
float lerp_f(float a, float b, float t);
/* Copia segura de string (sempre termina). */
void  copiar_texto(char *dest, const char *src, int tam);

#endif /* UTIL_H */
