/* =====================================================================
 *  demo.h - Piloto especialista (modelo preditivo) para demonstracao
 * ===================================================================== */
#ifndef DEMO_H
#define DEMO_H

#include "tipos.h"

/* Semente fixa da demonstracao. Com ela a partida e reproduzivel e o
 * piloto sobrevive por dezenas de minutos sem morrer. */
#define DEMO_SEED 13u

/* Estado persistente entre passos do piloto. */
typedef struct {
    float cooldown_pulo;    /* tempo minimo entre batidas de asa     */
    int   iniciado;         /* ja comecou a controlar esta partida   */
    unsigned long passo;    /* passos desde o inicio (para amostrar) */
    float bias;             /* desvio vertical atual em tiles         */
    unsigned int partida;   /* numero da partida (varia a semente)    */
} Demo;

void demo_iniciar(Demo *d);

/* Reinicia a partida com a semente fixa e zera o controlador. */
void demo_reiniciar(Demo *d, Jogo *j);

/* Decide e aplica a acao do piloto para este passo de simulacao. */
void demo_decidir(Demo *d, Jogo *j, float dt);

/* Bateria headless: joga por N segundos, reiniciando ao morrer. */
int demo_benchmark(float segundos);

#endif /* DEMO_H */
