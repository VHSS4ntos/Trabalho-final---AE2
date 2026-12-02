/* =====================================================================
 *  demo.c - Piloto especialista do Flappy Parry
 *
 *  Estrategia:
 *   1. Controle de altitude por "janela de oscilacao": cada batida de
 *      asa sobe SUBIDA_PULO tiles. Escolhemos o limiar de batida para
 *      que a janela [limiar - SUBIDA, limiar] fique centrada no vao do
 *      cano relevante.
 *   2. Enquanto o passaro sobrepoe um cano, o alvo e preso a faixa
 *      segura desse cano; depois, o alvo e o centro do proximo vao.
 *   3. Um desvio vertical (bias) e escolhido por simulacao: para cada
 *      candidato, clonamos o jogo e jogamos um horizonte curto; fica o
 *      desvio que sobrevive mais tempo. Isso desvia das pedras sem
 *      comprometer a passagem pelos canos.
 *   4. O parry e decidido por simulacao exata: clonamos o estado e
 *      testamos varios instantes de disparo; so gastamos a recarga
 *      quando o disparo e realmente necessario e no ultimo momento util.
 * ===================================================================== */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "demo.h"
#include "audio.h"
#include "jogo.h"
#include "util.h"

#define PASSO_DT        (1.0f / 120.0f)
#define INTERVALO_PULO  0.09f

#define MEIA_LARGURA    (PASSARO_HITBOX_X * PASSARO_ESCALA)
#define MEIA_ALTURA     (PASSARO_HITBOX_Y * PASSARO_ESCALA)
#define SUBIDA_PULO     ((IMPULSO * IMPULSO) / (2.0f * GRAVIDADE))
#define MARGEM_ALVO     0.60f

#define BIAS_HORIZONTE  3.00f   /* horizonte da escolha de desvio       */
#define BIAS_CADA       4       /* passos entre reavaliacoes do desvio  */
#define BIAS_MAXIMO     4.50f   /* maior desvio considerado (tiles)     */

/* ------------------------------------------------------------------ */
/*  Alvo vertical                                                      */
/* ------------------------------------------------------------------ */

/* Classifica os canos em: anterior (ja passou), atual (sobreposto) e
 * proximo (a frente). */
static void canos_contexto(const Jogo *j, float px,
                           const Cano **ant, const Cano **atual,
                           const Cano **prox) {
    int i;
    *ant = NULL;
    *atual = NULL;
    *prox = NULL;
    for (i = 0; i < j->n_canos; i++) {
        const Cano *c = &j->canos[i];
        float esq = c->x;
        float dir = c->x + (float)c->largura;
        if (dir < px - MEIA_LARGURA) {
            if (!*ant || dir > (*ant)->x + (float)(*ant)->largura)
                *ant = c;
        } else if (esq > px + MEIA_LARGURA) {
            if (!*prox || esq < (*prox)->x) *prox = c;
        } else {
            if (!*atual || esq < (*atual)->x) *atual = c;
        }
    }
}

/* Limiar de batida que centra a janela de oscilacao no vao do cano. */
static float alvo_cano(const Cano *c) {
    return (float)c->gap_y + (float)c->gap_altura * 0.5f + SUBIDA_PULO * 0.5f;
}

/* Faixa de limiares que mantem a janela inteira dentro do vao. */
static void limites_cano(const Cano *c, float *tmin, float *tmax) {
    float lo = (float)c->gap_y + MEIA_ALTURA;
    float hi = (float)c->gap_y + (float)c->gap_altura - MEIA_ALTURA;
    *tmin = lo + SUBIDA_PULO + MARGEM_ALVO;
    *tmax = hi - MARGEM_ALVO;
    if (*tmax < *tmin) {
        float m = 0.5f * (lo + hi);
        *tmin = m;
        *tmax = m;
    }
}

static float limitar(float v, float lo, float hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

/* Alvo vertical base (sem desvio) para o passo atual. */
static float alvo_base(const Jogo *j) {
    float px = j->camera_x + PASSARO_X;
    const Cano *ant, *atual, *prox;
    float t, tmin, tmax;

    canos_contexto(j, px, &ant, &atual, &prox);

    if (atual) {
        limites_cano(atual, &tmin, &tmax);
        t = prox ? alvo_cano(prox) : alvo_cano(atual);
        return limitar(t, tmin, tmax);
    }
    if (prox) return alvo_cano(prox);
    if (ant) return alvo_cano(ant);
    return 15.5f;
}

/* Alvo base deslocado por "bias" e preso a faixa segura do cano atual.
 * bias > 0 desce o alvo; bias < 0 sobe. */
static float alvo_com_bias(const Jogo *j, float bias) {
    float px = j->camera_x + PASSARO_X;
    const Cano *ant, *atual, *prox;
    float t, tmin, tmax;

    canos_contexto(j, px, &ant, &atual, &prox);
    t = alvo_base(j) + bias;
    if (atual) {
        limites_cano(atual, &tmin, &tmax);
        t = limitar(t, tmin, tmax);
    }
    return t;
}

/* ------------------------------------------------------------------ */
/*  Clone do estado para simulacao exata                               */
/* ------------------------------------------------------------------ */

typedef struct {
    Jogo j;
} Sim;

static int sim_clonar(Sim *s, const Jogo *orig) {
    s->j = *orig;
    s->j.canos = NULL;
    s->j.pedras = NULL;

    if (orig->n_canos > 0 && orig->canos) {
        int cap = orig->n_canos + 16;
        s->j.canos = (Cano *)malloc((size_t)cap * sizeof(Cano));
        if (!s->j.canos) return 0;
        memcpy(s->j.canos, orig->canos,
               (size_t)orig->n_canos * sizeof(Cano));
        s->j.cap_canos = cap;
    } else {
        s->j.cap_canos = 0;
    }

    if (orig->n_pedras > 0 && orig->pedras) {
        int cap = orig->n_pedras + 32;
        s->j.pedras = (Pedra *)malloc((size_t)cap * sizeof(Pedra));
        if (!s->j.pedras) {
            free(s->j.canos);
            s->j.canos = NULL;
            return 0;
        }
        memcpy(s->j.pedras, orig->pedras,
               (size_t)orig->n_pedras * sizeof(Pedra));
        s->j.cap_pedras = cap;
    } else {
        s->j.cap_pedras = 0;
    }
    return 1;
}

static void sim_liberar(Sim *s) {
    free(s->j.canos);
    free(s->j.pedras);
    s->j.canos = NULL;
    s->j.pedras = NULL;
}

/* ------------------------------------------------------------------ */
/*  Controle de batida (usado tambem nas simulacoes)                   */
/* ------------------------------------------------------------------ */

static void controlar_pulo(Demo *d, Jogo *j, float dt, float bias) {
    float alvo;
    if (!j->passaro.vivo) return;
    if (!j->iniciado) {
        jogo_pular(j);
        d->cooldown_pulo = INTERVALO_PULO;
        d->iniciado = 1;
        return;
    }
    d->cooldown_pulo -= dt;
    if (d->cooldown_pulo < 0.0f) d->cooldown_pulo = 0.0f;
    if (d->cooldown_pulo > 0.0f) return;

    alvo = alvo_com_bias(j, bias);
    if (j->passaro.y > alvo) {
        if (jogo_pular(j))
            d->cooldown_pulo = INTERVALO_PULO;
    }
}

/* ------------------------------------------------------------------ */
/*  Simulacoes                                                        */
/* ------------------------------------------------------------------ */

/* Joga um horizonte com um desvio fixo. Retorna a pontuacao de
 * sobrevivencia (passos x 1000). */
static int simular_bias(const Jogo *orig, const Demo *demo, float bias,
                        int passos) {
    Sim s;
    Demo d = *demo;
    int i;

    if (!sim_clonar(&s, orig)) return 0;

    audio_modo_simulacao(1);
    for (i = 0; i < passos; i++) {
        if (!s.j.passaro.vivo) break;
        controlar_pulo(&d, &s.j, PASSO_DT, bias);
        jogo_atualizar(&s.j, PASSO_DT);
    }
    audio_modo_simulacao(0);
    sim_liberar(&s);
    return i * 1000;
}

/* Ha alguma pedra vindo na direcao do passaro em breve? */
static int ameaca_ativa(const Jogo *j) {
    float px = j->camera_x + PASSARO_X;
    int i;
    for (i = 0; i < j->n_pedras; i++) {
        const Pedra *r = &j->pedras[i];
        if (r->status != PEDRA_ATIVA) continue;
        if (r->vx >= -0.1f) continue;
        if (r->x > px - 2.0f && r->x < px + 22.0f) return 1;
    }
    return 0;
}

/* Escolhe o desvio vertical que maximiza a sobrevivencia no horizonte. */
static float escolher_bias(const Jogo *j, const Demo *d) {
    static const float cand[] = {
        0.0f, -0.75f, 0.75f, -1.50f, 1.50f,
        -2.25f, 2.25f, -3.00f, 3.00f, -3.75f, 3.75f,
        -4.50f, 4.50f
    };
    const int passos = (int)(BIAS_HORIZONTE / PASSO_DT + 0.5f);
    const int n = (int)(sizeof cand / sizeof cand[0]);
    float melhor_b = 0.0f;
    int melhor_score = -1;
    int i;
    float bmin = -BIAS_MAXIMO, bmax = BIAS_MAXIMO;

    /* Nao remar contra o proximo cano: se o proximo vao esta mais baixo,
     * desviar para cima atrapalha a descida (e vice-versa). */
    {
        float px = j->camera_x + PASSARO_X;
        const Cano *ant, *atual, *prox;
        canos_contexto(j, px, &ant, &atual, &prox);
        if (atual && prox) {
            float tmin, tmax, ap = alvo_cano(prox);
            limites_cano(atual, &tmin, &tmax);
            if (ap > tmax) bmin = 0.0f;
            else if (ap < tmin) bmax = 0.0f;
        }
    }

    if (!ameaca_ativa(j)) return 0.0f;

    for (i = 0; i < n; i++) {
        float b = cand[i];
        int v, score;
        if (b < bmin || b > bmax) continue;
        v = simular_bias(j, d, b, passos);
        score = v - (int)(fabsf(b) * 4.0f);
        /* histerese: mantem o desvio atual em caso de empate */
        if (fabsf(b - d->bias) < 1e-3f) score += 50;
        if (score > melhor_score) {
            melhor_score = score;
            melhor_b = b;
        }
    }
    return melhor_b;
}

/* ------------------------------------------------------------------ */
/*  Parry preditivo                                                    */
/* ------------------------------------------------------------------ */

/* Simula "passos" a frente com um desvio fixo. atraso_parry < 0 = nunca
 * usa parry. Retorna 1 se sobreviveu ate o fim, 0 se morreu. */
static int simular(const Jogo *orig, const Demo *demo, float atraso_parry,
                   float bias, int passos, char *causa, int *passo_morte) {
    Sim s;
    Demo d = *demo;
    int i;
    int parry_em = -1;
    int vivo;

    if (atraso_parry >= 0.0f)
        parry_em = (int)(atraso_parry / PASSO_DT + 0.5f);

    if (!sim_clonar(&s, orig)) return 0;

    audio_modo_simulacao(1);
    for (i = 0; i < passos; i++) {
        if (!s.j.passaro.vivo) break;
        if (i == parry_em) jogo_parry(&s.j);
        controlar_pulo(&d, &s.j, PASSO_DT, bias);
        jogo_atualizar(&s.j, PASSO_DT);
    }
    vivo = s.j.passaro.vivo;
    if (!vivo && causa) copiar_texto(causa, s.j.causa, MAX_TEXTO);
    if (passo_morte) *passo_morte = i;
    audio_modo_simulacao(0);
    sim_liberar(&s);
    return vivo;
}

static int decidir_parry(const Jogo *j, const Demo *d, float bias) {
    const int passos = (int)(1.50f / PASSO_DT + 0.5f);
    /* Do mais tardio para o mais cedo: queremos adiar ao maximo. */
    static const float atrasos[] = {
        1.00f, 0.80f, 0.60f, 0.50f, 0.40f, 0.30f,
        0.20f, 0.15f, 0.10f, 0.05f, 0.0f
    };
    char causa[MAX_TEXTO];
    int passo_morte = 0;
    int pm = 0;
    int v;
    float px;
    int i, perto = 0;

    if (j->passaro.parry_recarga > 0.0f) return 0;
    /* Amostra a decisao a 60 Hz: reduz custo sem perder precisao util. */
    if ((d->passo & 1UL) != 0UL) return 0;

    px = j->camera_x + PASSARO_X;
    for (i = 0; i < j->n_pedras; i++) {
        const Pedra *r = &j->pedras[i];
        float dx, dy;
        if (r->status != PEDRA_ATIVA) continue;
        dx = r->x - px;
        dy = r->y - j->passaro.y;
        if (dx * dx + dy * dy < 18.0f * 18.0f) { perto = 1; break; }
    }
    if (!perto) return 0;

    /* Sem parry, morre de pedra dentro do horizonte? */
    causa[0] = '\0';
    if (simular(j, d, -1.0f, bias, passos, causa, &passo_morte)) return 0;
    if (!strstr(causa, "pedra")) return 0;

    /* Primeiro atraso (do mais tardio ao mais cedo) que neutraliza a
     * ameaca: se ainda da tempo, espera; se for agora, dispara. */
    for (i = 0; i < (int)(sizeof atrasos / sizeof atrasos[0]); i++) {
        int efetivo;
        v = simular(j, d, atrasos[i], bias, passos, causa, &pm);
        efetivo = v ? passos : pm;
        if (v || !strstr(causa, "pedra")) {
            if (atrasos[i] <= 1e-4f) return 1;
            return 0;
        }
        if (efetivo > passo_morte + 6) {
            if (atrasos[i] <= 1e-4f) return 1;
            return 0;
        }
    }

    /* Nenhum instante melhorou: se a morte e iminente, tenta mesmo
     * assim; caso contrario espera o proximo passo. */
    return passo_morte < (int)(0.30f / PASSO_DT);
}

/* ------------------------------------------------------------------ */
/*  API publica                                                        */
/* ------------------------------------------------------------------ */

void demo_iniciar(Demo *d) {
    d->cooldown_pulo = 0.0f;
    d->iniciado = 0;
    d->passo = 0;
    d->bias = 0.0f;
    d->partida = 0;
}

void demo_reiniciar(Demo *d, Jogo *j) {
    unsigned int partida = d->partida;
    j->tempo_total = 0.0f;
    /* A primeira partida e reproduzivel; as seguintes variam a semente
     * para a demonstracao nao repetir a mesma morte em loop. */
    j->rng = (0xABCDEF01u ^ DEMO_SEED) + partida * 0x9E3779B9u;
    jogo_iniciar(j, "IA");
    demo_iniciar(d);
    d->partida = partida + 1;
}

void demo_decidir(Demo *d, Jogo *j, float dt) {
    int parry;
    if (!j->passaro.vivo) {
        d->iniciado = 0;
        return;
    }
    if ((d->passo % BIAS_CADA) == 0UL)
        d->bias = escolher_bias(j, d);
    controlar_pulo(d, j, dt, d->bias);
    parry = decidir_parry(j, d, d->bias);
    if (parry) jogo_parry(j);
    d->passo++;
}

/* ------------------------------------------------------------------ */
/*  Bateria headless                                                   */
/* ------------------------------------------------------------------ */

int demo_benchmark(float segundos) {
    Jogo j;
    Demo d;
    long passos, i;
    int mortes = 0, mortes_cano = 0, mortes_pedra = 0, mortes_chao = 0;
    int parries = 0, melhor_pontos = 0;
    float tempo_total = 0.0f, melhor_vida = 0.0f;
    char ultima_causa[MAX_TEXTO] = "";
    unsigned int semente = DEMO_SEED;

    {
        const char *s = getenv("DEMO_SEED");
        if (s) semente = (unsigned int)strtoul(s, NULL, 0);
    }

    memset(&j, 0, sizeof j);
    j.rng = 0xABCDEF01u ^ semente;
    jogo_iniciar(&j, "IA");
    demo_iniciar(&d);

    passos = (long)(segundos / PASSO_DT + 0.5f);
    for (i = 0; i < passos; i++) {
        j.tempo_total += PASSO_DT;
        tempo_total += PASSO_DT;
        demo_decidir(&d, &j, PASSO_DT);
        jogo_atualizar(&j, PASSO_DT);

        if (!j.passaro.vivo) {
            mortes++;
            if (j.tempo > melhor_vida) melhor_vida = j.tempo;
            if (j.passaro.pontos > melhor_pontos)
                melhor_pontos = j.passaro.pontos;
            parries += j.passaro.parries;
            copiar_texto(ultima_causa, j.causa, MAX_TEXTO);
            if (strstr(j.causa, "pedra")) mortes_pedra++;
            else if (strstr(j.causa, "muralha")) mortes_cano++;
            else mortes_chao++;

            jogo_iniciar(&j, "IA");
            j.rng ^= (unsigned int)(i + 1);
            demo_iniciar(&d);
        }
    }

    printf("DEMO BENCH\n");
    printf("  semente        : %u\n", semente);
    printf("  tempo simulado : %.0f s\n", tempo_total);
    printf("  mortes         : %d (cano %d, pedra %d, chao %d)\n",
           mortes, mortes_cano, mortes_pedra, mortes_chao);
    printf("  melhor vida    : %.1f s\n", melhor_vida);
    printf("  melhor pontos  : %d\n", melhor_pontos);
    printf("  parries totais : %d\n", parries);
    if (mortes > 0) printf("  ultima causa   : %s\n", ultima_causa);
    jogo_destruir(&j);
    return 0;
}
