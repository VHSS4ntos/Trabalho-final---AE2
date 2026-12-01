#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "jogo.h"
#include "util.h"
#include "audio.h"

/* ------------------------------------------------------------------ */
/*  Helpers                                                            */
/* ------------------------------------------------------------------ */

static float tela_x(const Jogo *j, float mundo_x) {
    return (mundo_x - j->camera_x) * (float)TILE;
}

static float tela_y(float mundo_y) {
    return (float)HUD_H + mundo_y * (float)TILE;
}

void jogo_mensagem(Jogo *j, const char *txt, float duracao) {
    copiar_texto(j->mensagem, txt, MAX_TEXTO);
    j->msg_timer = duracao;
}

static void garantir_canos(Jogo *j) {
    if (j->n_canos < j->cap_canos) return;
    {
        int nova = j->cap_canos ? j->cap_canos * 2 : 8;
        Cano *tmp = (Cano *)realloc(j->canos, (size_t)nova * sizeof(Cano));
        if (!tmp) return;
        j->canos = tmp;
        j->cap_canos = nova;
    }
}

static void garantir_pedras(Jogo *j) {
    if (j->n_pedras < j->cap_pedras) return;
    {
        int nova = j->cap_pedras ? j->cap_pedras * 2 : 16;
        Pedra *tmp = (Pedra *)realloc(j->pedras, (size_t)nova * sizeof(Pedra));
        if (!tmp) return;
        j->pedras = tmp;
        j->cap_pedras = nova;
    }
}

void jogo_faiscas(Jogo *j, float x, float y, int qtd, float r, float g, float b,
                  float forca, int aditivo) {
    int i;
    for (i = 0; i < qtd; i++) {
        Particula *p;
        float ang, vel;
        if (j->n_particulas >= MAX_PARTICULAS) {
            /* recicla a mais antiga */
            int idx = sorteio(&j->rng, MAX_PARTICULAS);
            p = &j->particulas[idx];
        } else {
            p = &j->particulas[j->n_particulas++];
        }
        ang = sorteio_f(&j->rng) * 6.2831853f;
        vel = forca * (0.25f + sorteio_f(&j->rng) * 0.95f);
        p->x = x;
        p->y = y;
        p->vx = cosf(ang) * vel;
        p->vy = sinf(ang) * vel;
        p->vida_max = 0.35f + sorteio_f(&j->rng) * 0.55f;
        p->vida = p->vida_max;
        p->tam = 3.0f + sorteio_f(&j->rng) * 4.5f;
        p->r = r; p->g = g; p->b = b;
        p->brilho = aditivo;
    }
}

/* ------------------------------------------------------------------ */
/*  Criacao / reinicio                                                 */
/* ------------------------------------------------------------------ */

void jogo_iniciar(Jogo *j, const char *nome) {
    memset(&j->passaro, 0, sizeof j->passaro);
    copiar_texto(j->passaro.nome, nome, MAX_NOME);
    j->passaro.y = 15.5f;
    j->passaro.vivo = 1;

    j->n_canos = 0;
    j->n_pedras = 0;
    j->n_particulas = 0;
    j->camera_x = 0.0f;
    j->tempo = 0.0f;
    j->prox_cano_x = COLS + 3.0f;
    j->prox_pedra = 2.0f / 1.3f;
    j->shake = 0.0f;
    j->flash_tela = 0.0f;
    j->iniciado = 0;
    j->morte_timer = 0.0f;
    j->pontuacao_salva = 0;
    j->novo_recorde = 0;
    j->mensagem[0] = '\0';
    j->msg_timer = 0.0f;
    j->causa[0] = '\0';
    if (j->rng == 0) j->rng = 0xC0FFEEu;
    j->rng ^= (unsigned int)(j->tempo_total * 1000.0f) + 0x9E3779B9u;
}

void jogo_destruir(Jogo *j) {
    free(j->canos);
    free(j->pedras);
    j->canos = NULL;
    j->pedras = NULL;
    j->cap_canos = j->cap_pedras = 0;
    j->n_canos = j->n_pedras = 0;
}

/* ------------------------------------------------------------------ */
/*  Entrada                                                            */
/* ------------------------------------------------------------------ */

int jogo_pular(Jogo *j) {
    if (!j->passaro.vivo) return 0;
    if (!j->iniciado) {
        j->iniciado = 1;
        j->passaro.vy = IMPULSO;
        audio_tocar(SOM_PULO);
        jogo_faiscas(j, tela_x(j, j->camera_x + PASSARO_X), tela_y(j->passaro.y),
                     8, 1.0f, 0.95f, 0.75f, 90.0f, 1);
        return 1;
    }
    j->passaro.vy = IMPULSO;
    j->passaro.anim += 0.1f;
    audio_tocar(SOM_PULO);
    return 1;
}

int jogo_parry(Jogo *j) {
    Passaro *p = &j->passaro;
    float x, y;
    if (!p->vivo || !j->iniciado) return 0;
    if (p->parry_recarga > 0.0f) return 0;

    p->parry_ativo = PARRY_DURACAO;
    p->parry_recarga = PARRY_RECARGA;
    p->parry_raio = PARRY_RAIO_INICIAL;
    p->flash = 0.16f;
    j->flash_tela = 0.07f;
    j->shake = 0.07f;

    x = tela_x(j, j->camera_x + PASSARO_X);
    y = tela_y(p->y);
    jogo_faiscas(j, x, y, 12, 1.0f, 0.86f, 0.42f, 135.0f, 1);
    audio_tocar(SOM_PARRY);
    return 1;
}

/* ------------------------------------------------------------------ */
/*  Geracao de obstaculos                                              */
/* ------------------------------------------------------------------ */

float jogo_velocidade_cenario(const Jogo *j) {
    float v = CANO_VEL_BASE + j->tempo * 0.0845f;
    return v > CANO_VEL_MAX ? CANO_VEL_MAX : v;
}

/* Largura realmente visivel em colunas (tela cheia alarga o mundo). */
static float colunas_visiveis(const Jogo *j) {
    return j->largura_visivel > (float)COLS ? j->largura_visivel : (float)COLS;
}

static void criar_cano(Jogo *j) {
    Cano *c;
    garantir_canos(j);
    if (j->n_canos >= j->cap_canos) return;
    c = &j->canos[j->n_canos++];
    c->x = j->prox_cano_x;
    c->gap_altura = GAP_ALTURA;
    c->gap_y = 4 + sorteio(&j->rng, ROWS - GAP_ALTURA - 8);
    c->largura = CANO_LARGURA;
    c->variante = sorteio(&j->rng, 3);
}

static void criar_pedra(Jogo *j) {
    Passaro *p = &j->passaro;
    Pedra *r;
    float alvo_x, alvo_y, ang, vel;
    float vis = colunas_visiveis(j);

    garantir_pedras(j);
    if (j->n_pedras >= j->cap_pedras) return;
    r = &j->pedras[j->n_pedras++];
    memset(r, 0, sizeof *r);
    r->status = PEDRA_ATIVA;
    r->raio = 0.672f;
    r->variante = sorteio(&j->rng, 4);
    r->rot = sorteio_f(&j->rng) * 6.28f;
    r->rotv = (sorteio_f(&j->rng) - 0.5f) * 220.0f;

    alvo_x = j->camera_x + PASSARO_X + (sorteio_f(&j->rng) - 0.5f) * 2.0f;
    alvo_y = p->y + (sorteio_f(&j->rng) - 0.5f) * 3.0f;

    /* Toda pedra nasce a frente do passaro (fora da borda direita), mas a
     * altura e o ponto de origem variam: ela pode entrar reta, de cima ou
     * de baixo, sempre vindo pela frente. Nunca surge atras do jogador. */
    r->x = j->camera_x + vis + 2.5f + sorteio_f(&j->rng) * 3.0f;
    r->y = -3.0f + sorteio_f(&j->rng) * ((float)ROWS + 6.0f);

    ang = atan2f(alvo_y - r->y, alvo_x - r->x);
    vel = 8.32f + j->tempo * 0.05915f + sorteio_f(&j->rng) * 1.82f;
    if (vel > 14.95f) vel = 14.95f;
    r->vx = cosf(ang) * vel;
    r->vy = sinf(ang) * vel;

    /* Garante o sentido "pela frente": sempre viajando para a esquerda. */
    if (r->vx > -1.3f) r->vx = -1.3f;
}

/* ------------------------------------------------------------------ */
/*  Parry / colisoes                                                   */
/* ------------------------------------------------------------------ */

static void atualizar_parry(Jogo *j, float dt) {
    Passaro *p = &j->passaro;
    if (p->parry_recarga > 0.0f) {
        p->parry_recarga -= dt;
        if (p->parry_recarga < 0.0f) p->parry_recarga = 0.0f;
    }
    if (p->parry_ativo > 0.0f) {
        float prog;
        p->parry_ativo -= dt;
        if (p->parry_ativo < 0.0f) p->parry_ativo = 0.0f;
        prog = 1.0f - p->parry_ativo / PARRY_DURACAO;
        prog = 1.0f - powf(1.0f - prog, 3.0f);      /* ease-out */
        p->parry_raio = PARRY_RAIO_INICIAL +
                        (PARRY_RAIO_MAX - PARRY_RAIO_INICIAL) * prog;
    } else {
        p->parry_raio = 0.0f;
    }
    if (p->flash > 0.0f) p->flash -= dt;
}

static void morrer(Jogo *j, const char *causa) {
    Passaro *p = &j->passaro;
    if (!p->vivo) return;
    p->vivo = 0;
    copiar_texto(j->causa, causa, MAX_TEXTO);
    jogo_mensagem(j, causa, 0.0f);
    j->morte_timer = 1.05f;
    j->shake = 1.0f;
    p->flash = 0.0f;
    jogo_faiscas(j, tela_x(j, j->camera_x + PASSARO_X), tela_y(p->y),
                 44, 1.0f, 0.42f, 0.22f, 320.0f, 0);
    jogo_faiscas(j, tela_x(j, j->camera_x + PASSARO_X), tela_y(p->y),
                 16, 1.0f, 0.9f, 0.55f, 180.0f, 1);
    audio_tocar(SOM_MORTE);
}

static int pedra_no_passaro(const Pedra *r, float px, float py) {
    float dx = r->x - px, dy = r->y - py;
    float alcance = r->raio + PASSARO_RAIO * PASSARO_ESCALA;
    return dx * dx + dy * dy <= alcance * alcance;
}

static int cano_bateu(const Passaro *p, const Cano *c, float px) {
    float bx = px;                /* centro do passaro no mundo           */
    float meia_larg = PASSARO_HITBOX_X * PASSARO_ESCALA;
    float meia_alt = PASSARO_HITBOX_Y * PASSARO_ESCALA;
    float esq = bx - meia_larg, dir = bx + meia_larg;
    float cima = p->y - meia_alt, baixo = p->y + meia_alt;
    float ce = c->x, cd = c->x + (float)c->largura;
    if (dir < ce || esq > cd) return 0;
    return cima < (float)c->gap_y || baixo > (float)(c->gap_y + c->gap_altura);
}

/* ------------------------------------------------------------------ */
/*  Atualizacao das entidades                                          */
/* ------------------------------------------------------------------ */

static void atualizar_canos(Jogo *j, float dt) {
    float vel = jogo_velocidade_cenario(j);
    int i = 0;

    j->camera_x += vel * dt;

    /* gera muralhas antes de entrarem na tela */
    while (j->prox_cano_x < j->camera_x + colunas_visiveis(j) + 3.0f) {
        criar_cano(j);
        j->prox_cano_x += CANO_ESPACO;
    }

    while (i < j->n_canos) {
        Cano *c = &j->canos[i];
        if (c->x + (float)c->largura < j->camera_x - 2.0f) {
            j->canos[i] = j->canos[j->n_canos - 1];
            j->n_canos--;
        } else {
            i++;
        }
    }
}

static void atualizar_pedras(Jogo *j, float dt) {
    Passaro *p = &j->passaro;
    float px = j->camera_x + PASSARO_X;

    j->prox_pedra -= dt;
    if (j->prox_pedra <= 0.0f) {
        float intervalo = 2.0f / 1.3f - j->tempo * 0.012f;
        if (intervalo < 0.85f / 1.3f) intervalo = 0.85f / 1.3f;
        criar_pedra(j);
        j->prox_pedra = intervalo + sorteio_f(&j->rng) * (0.75f / 1.3f);
    }

    for (int i = 0; i < j->n_pedras; ) {
        Pedra *r = &j->pedras[i];
        int remover = 0;

        if (r->status == PEDRA_ATIVA) {
            r->x += r->vx * dt;
            r->y += r->vy * dt;
            r->rot += r->rotv * dt;

            /* o anel rebate TUDO o que estiver ao alcance, em 360 graus */
            if (p->vivo && p->parry_ativo > 0.0f) {
                float dx = r->x - px, dy = r->y - p->y;
                float d = sqrtf(dx * dx + dy * dy);
                if (d <= p->parry_raio * (1.0f + PARRY_ESPESSURA) + r->raio) {
                    r->status = PEDRA_REBATIDA;
                    r->vida = 0.50f;
                    r->vx = -r->vx * 0.75f;
                    r->vy = -r->vy * 0.75f;
                    r->rotv *= 3.0f;
                    p->parries++;
                    p->flash = 0.16f;
                    j->flash_tela = 0.055f;
                    j->shake = 0.10f;
                    jogo_mensagem(j, "PARRY PERFEITO! +50", 0.8f);
                    jogo_faiscas(j, tela_x(j, r->x), tela_y(r->y), 14,
                                 1.0f, 0.86f, 0.35f, 155.0f, 1);
                    jogo_faiscas(j, tela_x(j, r->x), tela_y(r->y), 5,
                                 1.0f, 0.55f, 0.2f, 90.0f, 0);
                    audio_tocar(SOM_REBATE);
                }
            }

            if (r->x < j->camera_x - 3.0f ||
                r->x > j->camera_x + colunas_visiveis(j) + 8.0f ||
                r->y < -4.0f || r->y > ROWS + 5.0f)
                remover = 1;
        } else {
            r->x += r->vx * dt;
            r->y += r->vy * dt;
            r->rot += r->rotv * dt;
            r->vida -= dt;
            if (r->vida <= 0.0f) remover = 1;
        }

        if (remover) {
            j->pedras[i] = j->pedras[j->n_pedras - 1];
            j->n_pedras--;
        } else {
            i++;
        }
    }
}

static void atualizar_particulas(Jogo *j, float dt) {
    int i = 0;
    while (i < j->n_particulas) {
        Particula *p = &j->particulas[i];
        p->vida -= dt;
        if (p->vida <= 0.0f) {
            j->particulas[i] = j->particulas[j->n_particulas - 1];
            j->n_particulas--;
            continue;
        }
        p->x += p->vx * dt;
        p->y += p->vy * dt;
        if (p->brilho) {
            p->vx *= (1.0f - 1.8f * dt);
            p->vy *= (1.0f - 1.8f * dt);
            p->vy -= 40.0f * dt;
        } else {
            p->vy += 520.0f * dt;
            p->vx *= (1.0f - 0.6f * dt);
        }
        i++;
    }
}

/* ------------------------------------------------------------------ */
/*  Loop principal                                                     */
/* ------------------------------------------------------------------ */

void jogo_atualizar(Jogo *j, float dt) {
    Passaro *p = &j->passaro;
    int i;

    if (dt > 0.05f) dt = 0.05f;

    if (j->shake > 0.0f) j->shake -= dt * 2.2f;
    if (j->flash_tela > 0.0f) j->flash_tela -= dt * 2.0f;
    if (j->msg_timer > 0.0f) {
        j->msg_timer -= dt;
        if (j->msg_timer <= 0.0f) j->mensagem[0] = '\0';
    }
    atualizar_particulas(j, dt);

    if (!p->vivo) {
        if (j->morte_timer > 0.0f) j->morte_timer -= dt;
        return;
    }

    p->anim += dt;

    if (!j->iniciado) {
        /* pairando na tela de "pronto" */
        p->y = 15.5f + sinf(j->tempo_total * 2.0f) * 0.55f;
        p->tilt = sinf(j->tempo_total * 2.0f) * 4.0f;
        atualizar_parry(j, dt);
        return;
    }

    j->tempo += dt;

    /* fisica do voo */
    p->vy += GRAVIDADE * dt;
    if (p->vy > VEL_MAX_QUEDA) p->vy = VEL_MAX_QUEDA;
    p->y += p->vy * dt;
    {
        float topo = PASSARO_MEIA_ALTURA * PASSARO_ESCALA + 0.10f;
        if (p->y < topo) {
            p->y = topo;
            if (p->vy < 0.0f) p->vy = 0.0f;
        }
    }
    {
        float alvo = p->vy * 2.1f;
        p->tilt += (alvo - p->tilt) * (dt * 14.0f);
        p->tilt = limitar_f(p->tilt, -24.0f, 64.0f);
    }

    atualizar_parry(j, dt);
    atualizar_canos(j, dt);
    atualizar_pedras(j, dt);

    /* colisoes */
    if (p->y + PASSARO_MEIA_ALTURA * PASSARO_ESCALA >= CHAO_Y) {
        morrer(j, "Voce caiu nas pedras do castelo!");
        return;
    }
    for (i = 0; i < j->n_canos; i++) {
        float px = j->camera_x + PASSARO_X;
        if (cano_bateu(p, &j->canos[i], px)) {
            morrer(j, "Voce bateu na muralha!");
            return;
        }
    }
    for (i = 0; i < j->n_pedras; i++) {
        if (j->pedras[i].status == PEDRA_ATIVA &&
            pedra_no_passaro(&j->pedras[i], j->camera_x + PASSARO_X, p->y)) {
            morrer(j, "Uma pedra de catapulta te acertou!");
            return;
        }
    }

    /* pontuacao */
    p->tempo_s = (int)j->tempo;
    p->pontos = p->tempo_s * 10 + p->parries * BONUS_PARRY;
}
