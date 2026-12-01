/* =====================================================================
 *  FLAPPY PARRY - EDICAO OPENGL
 *
 *  COMPILAR (Linux):
 *    cmake -S . -B build && cmake --build build
 *  ou:
 *    gcc -std=c99 -O2 -Wall -Wextra -o flappy_parry_gl src/arquivos.c src/audio.c \
 *        src/desenho.c src/fonte.c src/jogo.c src/main.c src/ordenacao.c \
 *        src/render.c src/texturas.c src/util.c -Isrc -Istb \
 *        $(pkg-config --cflags --libs sdl2) -lGL -lm
 * ===================================================================== */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <SDL.h>
#include <GL/gl.h>

#include "arquivos.h"
#include "audio.h"
#include "jogo.h"
#include "ordenacao.h"
#include "render.h"
#include "tipos.h"
#include "util.h"

/* ------------------------------------------------------------------ */
/*  Argumentos de teste/demonstracao                                   */
/* ------------------------------------------------------------------ */

typedef struct {
    int  selftest;
    int  tela_cheia;        /* abre direto em tela cheia                  */
    const char *shot;       /* arquivo .ppm de saida                      */
    const char *tela;       /* menu, jogo, ranking, ajuda, fim, nome      */
    float tempo_alvo;       /* segundos de jogo antes do screenshot       */
    unsigned int seed;
    int  seed_definida;
    int  janela_w, janela_h; /* tamanho de teste (0 = padrao)             */
} Opcoes;

static Opcoes opcoes;

static void ler_argumentos(int argc, char **argv) {
    int i;
    memset(&opcoes, 0, sizeof opcoes);
    opcoes.tela = "jogo";
    opcoes.tempo_alvo = 6.0f;
    for (i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--selftest")) {
            opcoes.selftest = 1;
        } else if (!strcmp(argv[i], "--tela-cheia") ||
                   !strcmp(argv[i], "--fullscreen")) {
            opcoes.tela_cheia = 1;
        } else if (!strcmp(argv[i], "--shot") && i + 1 < argc) {
            opcoes.shot = argv[++i];
        } else if (!strcmp(argv[i], "--tela") && i + 1 < argc) {
            opcoes.tela = argv[++i];
        } else if (!strcmp(argv[i], "--janela") && i + 1 < argc) {
            int w = 0, h = 0;
            if (sscanf(argv[++i], "%dx%d", &w, &h) == 2 && w > 0 && h > 0) {
                opcoes.janela_w = w;
                opcoes.janela_h = h;
            }
        } else if (!strcmp(argv[i], "--tempo") && i + 1 < argc) {
            opcoes.tempo_alvo = (float)atof(argv[++i]);
        } else if (!strcmp(argv[i], "--seed") && i + 1 < argc) {
            opcoes.seed = (unsigned int)strtoul(argv[++i], NULL, 10);
            opcoes.seed_definida = 1;
        } else {
            fprintf(stderr, "Argumento ignorado: %s\n", argv[i]);
        }
    }
}

/* ------------------------------------------------------------------ */
/*  Janela proporcional                                                */
/* ------------------------------------------------------------------ */

/* Abre a janela no maior tamanho que cabe na tela, mantendo 768:852. */
static void calcular_tamanho_janela(int *w, int *h) {
    SDL_Rect area;
    float escala;
    *w = VW;
    *h = VH;
    if (SDL_GetDisplayUsableBounds(0, &area) != 0) return;
    if (area.w <= 0 || area.h <= 0) return;
    escala = fminf((float)area.w * 0.90f / (float)VW,
                   (float)area.h * 0.90f / (float)VH);
    if (escala > 1.75f) escala = 1.75f;
    if (escala < 0.30f) escala = 0.30f;
    *w = (int)((float)VW * escala + 0.5f);
    *h = (int)((float)VH * escala + 0.5f);
    if (*w < 1) *w = 1;
    if (*h < 1) *h = 1;
}

/* Ao redimensionar, ajusta o lado que mudou para conservar a proporcao. */
static void manter_proporcao_janela(SDL_Window *janela, int ultimo_w, int ultimo_h) {
    int w, h, alvo;
    Uint32 flags;
    if (!janela) return;
    flags = SDL_GetWindowFlags(janela);
    if (flags & (SDL_WINDOW_FULLSCREEN | SDL_WINDOW_FULLSCREEN_DESKTOP |
                 SDL_WINDOW_MAXIMIZED | SDL_WINDOW_MINIMIZED))
        return;
    SDL_GetWindowSize(janela, &w, &h);
    if (w < 1 || h < 1) return;
    if (fabsf((float)h - (float)w * (float)VH / (float)VW) <= 1.5f) return;

    if (abs(w - ultimo_w) >= abs(h - ultimo_h)) {
        alvo = (int)((float)w * (float)VH / (float)VW + 0.5f);
        if (alvo < 1) alvo = 1;
        if (alvo != h) SDL_SetWindowSize(janela, w, alvo);
    } else {
        alvo = (int)((float)h * (float)VW / (float)VH + 0.5f);
        if (alvo < 1) alvo = 1;
        if (alvo != w) SDL_SetWindowSize(janela, alvo, h);
    }
}

/* Liga/desliga a tela cheia proporcional (desktop fullscreen). */
static void alternar_tela_cheia(SDL_Window *janela) {
    Uint32 flags;
    int cheia;
    if (!janela) return;
    flags = SDL_GetWindowFlags(janela);
    cheia = (flags & SDL_WINDOW_FULLSCREEN_DESKTOP) == SDL_WINDOW_FULLSCREEN_DESKTOP;
    SDL_SetWindowFullscreen(janela, cheia ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP);
}

/* ------------------------------------------------------------------ */
/*  Ranking                                                            */
/* ------------------------------------------------------------------ */

static void recarregar_ranking(Jogo *j) {
    free(j->ranking);
    j->ranking = NULL;
    j->n_ranking = arquivos_carregar_ranking(&j->ranking);
    if (j->n_ranking > 1)
        quicksort_recursivo(j->ranking, 0, j->n_ranking - 1);
}

/* ------------------------------------------------------------------ */
/*  Sessao do jogador                                                  */
/* ------------------------------------------------------------------ */

/* Contabiliza a partida atual na sessao (sem gravar em disco ainda). */
static void sessao_registrar_partida(Jogo *j) {
    if (!j->sessao_ativa) return;
    if (j->passaro.pontos > j->sessao_melhor_pontos) {
        j->sessao_melhor_pontos = j->passaro.pontos;
        j->sessao_melhor_tempo = j->passaro.tempo_s;
    }
}

/* Abre a sessao. Ate voltar ao menu, toda partida e do mesmo jogador. */
static void sessao_iniciar(Jogo *j) {
    j->sessao_ativa = 1;
    j->sessao_melhor_pontos = 0;
    j->sessao_melhor_tempo = 0;
}

/* Fecha a sessao: grava UMA linha com a maior pontuacao alcancada. */
static void sessao_finalizar(Jogo *j) {
    if (!j->sessao_ativa) return;
    sessao_registrar_partida(j); /* inclui a partida em andamento */
    j->sessao_ativa = 0;
    if (opcoes.shot) return;     /* screenshots nao alteram o ranking */
    arquivos_salvar_resultado(j->passaro.nome, j->sessao_melhor_pontos,
                              j->sessao_melhor_tempo);
    arquivos_salvar_ultimo(j->passaro.nome);
}

/* ------------------------------------------------------------------ */
/*  Teste automatizado (sem janela)                                    */
/* ------------------------------------------------------------------ */

static int executar_selftest(void) {
    Jogo j;
    Registro teste[6];
    int i, passo, mortes = 0, max_pontos = 0, parries = 0;
    float tempo_total = 0.0f;
    float auto_flap = 0.0f;

    memset(&j, 0, sizeof j);
    memset(teste, 0, sizeof teste);
    j.rng = 0xABCDEF01u;

    /* QuickSort */
    {
        const int pontos[6] = { 50, 650, 350, 580, 510, 650 };
        const int tempos[6] = { 5, 45, 20, 33, 36, 30 };
        for (i = 0; i < 6; i++) {
            snprintf(teste[i].nome, MAX_NOME, "Jogador %d", i + 1);
            teste[i].pontuacao = pontos[i];
            teste[i].tempo = tempos[i];
        }
        quicksort_recursivo(teste, 0, 5);
        for (i = 1; i < 6; i++)
            if (teste[i - 1].pontuacao < teste[i].pontuacao) {
                fprintf(stderr, "SELFTEST FALHOU: quicksort fora de ordem.\n");
                return 1;
            }
    }

    jogo_iniciar(&j, "Teste");
    for (passo = 0; passo < 120 * 120; passo++) {
        float dt = 1.0f / 120.0f;
        j.tempo_total += dt;
        tempo_total += dt;

        if (j.passaro.vivo) {
            /* piloto automatico simples */
            auto_flap -= dt;
            if (!j.iniciado) {
                jogo_pular(&j);
                auto_flap = 0.20f;
            }
            if (j.passaro.y > 17.0f && j.passaro.vy > 0.0f && auto_flap <= 0.0f) {
                jogo_pular(&j);
                auto_flap = 0.16f;
            }
            if (limitar_i((int)(j.tempo_total * 1000) % 700, 0, 1000) < 4 &&
                j.passaro.parry_recarga <= 0.0f)
                jogo_parry(&j);
        }

        jogo_atualizar(&j, dt);

        if (!j.passaro.vivo) {
            if (j.passaro.pontos > max_pontos) max_pontos = j.passaro.pontos;
            parries += j.passaro.parries;
            mortes++;
            jogo_iniciar(&j, "Teste");
            j.rng ^= (unsigned int)passo;
        }
    }

    printf("SELFTEST OK\n");
    printf("  tempo simulado : %.0f s\n", tempo_total);
    printf("  mortes         : %d\n", mortes);
    printf("  melhor pontos  : %d\n", max_pontos);
    printf("  parries totais : %d\n", parries);
    printf("  canos/pedras   : %d / %d (capacidades %d / %d)\n",
           j.n_canos, j.n_pedras, j.cap_canos, j.cap_pedras);
    jogo_destruir(&j);
    return 0;
}

/* ------------------------------------------------------------------ */
/*  Screenshot PPM                                                     */
/* ------------------------------------------------------------------ */

static int salvar_ppm(const char *caminho, int w, int h) {
    unsigned char *px;
    FILE *f;
    int y;
    if (w <= 0 || h <= 0) return 0;
    px = (unsigned char *)malloc((size_t)w * h * 3);
    if (!px) return 0;
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, w, h, GL_RGB, GL_UNSIGNED_BYTE, px);
    f = fopen(caminho, "wb");
    if (!f) { free(px); return 0; }
    fprintf(f, "P6\n%d %d\n255\n", w, h);
    for (y = h - 1; y >= 0; y--)
        fwrite(px + (size_t)y * w * 3, 1, (size_t)w * 3, f);
    fclose(f);
    free(px);
    return 1;
}

/* ------------------------------------------------------------------ */
/*  Autopiloto de demonstracao                                         */
/* ------------------------------------------------------------------ */

static int demo_ativo = 0;

static void pedir_screenshot_demo(const Jogo *j, const char *motivo) {
    (void)j;
    printf("Screenshot: %s\n", motivo);
}

static void autopiloto(Jogo *j, float dt, float *flap_cd, float *parry_cd) {
    int i;
    float alvo = 15.5f;
    float px = j->camera_x + PASSARO_X;
    float melhor_dist = 1e9f;

    *flap_cd -= dt;
    *parry_cd -= dt;

    for (i = 0; i < j->n_canos; i++) {
        const Cano *c = &j->canos[i];
        float d = c->x + (float)c->largura - px;
        if (d > -1.0f && d < melhor_dist) {
            melhor_dist = d;
            alvo = (float)c->gap_y + (float)c->gap_altura * 0.5f;
        }
    }
    if (j->passaro.y > alvo + 0.5f && j->passaro.vy > 0.0f && *flap_cd <= 0.0f) {
        jogo_pular(j);
        *flap_cd = 0.14f;
    }

    if (j->passaro.parry_recarga <= 0.0f && *parry_cd <= 0.0f) {
        for (i = 0; i < j->n_pedras; i++) {
            const Pedra *r = &j->pedras[i];
            float dx, dy;
            if (r->status != PEDRA_ATIVA) continue;
            dx = r->x - px;
            dy = r->y - j->passaro.y;
            if (dx * dx + dy * dy < 5.0f * 5.0f) {
                jogo_parry(j);
                *parry_cd = 0.5f;
                break;
            }
        }
    }
}

/* ------------------------------------------------------------------ */
/*  Entrada de nome                                                    */
/* ------------------------------------------------------------------ */

static void nome_inserir(char *nome, int *len, const char *texto) {
    int i;
    for (i = 0; texto[i]; i++) {
        unsigned char c = (unsigned char)texto[i];
        /* a fonte bitmap so tem ASCII imprimivel; ignora acentos e ';' */
        if (c < 32 || c > 126 || c == ';') continue;
        if (*len >= MAX_NOME - 1) break;
        nome[(*len)++] = (char)c;
        nome[*len] = '\0';
    }
}

static void nome_apagar(char *nome, int *len) {
    if (*len <= 0) return;
    (*len)--;
    while (*len > 0 && ((unsigned char)nome[*len] & 0xC0) == 0x80) (*len)--;
    nome[*len] = '\0';
}

/* ------------------------------------------------------------------ */
/*  main                                                               */
/* ------------------------------------------------------------------ */

int main(int argc, char **argv) {
    SDL_Window *janela = NULL;
    SDL_GLContext gl = NULL;
    Jogo jogo;
    Tela tela = TELA_MENU;
    int rodando = 1;
    int opcao_menu = 0;
    char nome[MAX_NOME] = "";
    int nome_len = 0;
    Uint64 relogio_anterior;
    float acumulador = 0.0f;
    float auto_flap_cd = 0.0f, auto_parry_cd = 0.0f;
    int shot_feito = 0;
    float shot_espera = -1.0f;
    int demo_pediu_parry = 0;
    Uint64 frames = 0;
    int forcar_tela = -1;
    int janela_w = VW, janela_h = VH;
    int ultimo_w = VW, ultimo_h = VH;

    ler_argumentos(argc, argv);
    memset(&jogo, 0, sizeof jogo);

    if (opcoes.selftest) return executar_selftest();

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) != 0) {
        fprintf(stderr, "Erro SDL_Init: %s\n", SDL_GetError());
        return 1;
    }
    audio_iniciar();

    if (opcoes.shot) {
        if (!strcmp(opcoes.tela, "menu")) forcar_tela = TELA_MENU;
        else if (!strcmp(opcoes.tela, "ranking")) forcar_tela = TELA_RANKING;
        else if (!strcmp(opcoes.tela, "ajuda")) forcar_tela = TELA_AJUDA;
        else if (!strcmp(opcoes.tela, "fim")) forcar_tela = TELA_FIM;
        else if (!strcmp(opcoes.tela, "nome")) forcar_tela = TELA_NOME;
        else if (!strcmp(opcoes.tela, "pausa")) forcar_tela = TELA_PAUSA;
        else if (!strcmp(opcoes.tela, "pronto")) forcar_tela = TELA_JOGO;
        else forcar_tela = TELA_JOGO;
        demo_ativo = (forcar_tela == TELA_JOGO || forcar_tela == TELA_FIM ||
                      forcar_tela == TELA_PAUSA) &&
                     strcmp(opcoes.tela, "pronto") != 0;
    }

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 0);
    SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 0);
    SDL_GL_SetAttribute(SDL_GL_RED_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_GREEN_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_BLUE_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, 8);

    if (opcoes.shot) {
        janela_w = opcoes.janela_w > 0 ? opcoes.janela_w : VW;
        janela_h = opcoes.janela_h > 0 ? opcoes.janela_h : VH;
    } else {
        calcular_tamanho_janela(&janela_w, &janela_h);
    }
    janela = SDL_CreateWindow("Flappy Parry - Edicao OpenGL",
                              SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                              janela_w, janela_h,
                              SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE |
                              (opcoes.shot ? SDL_WINDOW_HIDDEN : 0));
    if (!janela) {
        fprintf(stderr, "Erro ao criar janela: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }
    SDL_SetWindowMinimumSize(janela, VW / 2, VH / 2);
    SDL_GetWindowSize(janela, &ultimo_w, &ultimo_h);

    gl = SDL_GL_CreateContext(janela);
    if (!gl) {
        fprintf(stderr, "Erro ao criar contexto OpenGL: %s\n", SDL_GetError());
        SDL_DestroyWindow(janela);
        SDL_Quit();
        return 1;
    }
    SDL_GL_SetSwapInterval(opcoes.shot ? 0 : 1);

    if (opcoes.tela_cheia && !opcoes.shot)
        SDL_SetWindowFullscreen(janela, SDL_WINDOW_FULLSCREEN_DESKTOP);

    if (!render_iniciar()) {
        fprintf(stderr, "Erro ao carregar texturas.\n");
        SDL_GL_DeleteContext(gl);
        SDL_DestroyWindow(janela);
        SDL_Quit();
        return 1;
    }

    jogo.rng = opcoes.seed_definida ? opcoes.seed : 0xC0FFEEu;

    /* prepara estados usados pelos screenshots */
    if (forcar_tela != -1) {
        if (forcar_tela == TELA_RANKING) {
            recarregar_ranking(&jogo);
            if (jogo.n_ranking == 0) {
                static Registro exemplo[6];
                const char *nomes[6] = { "Sir Robin", "Dama Beatriz", "Dom Quixote",
                                         "Mago Merlin", "Lancelot", "Ana" };
                const int pts[6] = { 1480, 1210, 980, 760, 540, 320 };
                const int tmp[6] = { 68, 59, 47, 40, 31, 20 };
                int i;
                for (i = 0; i < 6; i++) {
                    copiar_texto(exemplo[i].nome, nomes[i], MAX_NOME);
                    exemplo[i].pontuacao = pts[i];
                    exemplo[i].tempo = tmp[i];
                }
                jogo.ranking = (Registro *)malloc(sizeof exemplo);
                if (jogo.ranking) {
                    memcpy(jogo.ranking, exemplo, sizeof exemplo);
                    jogo.n_ranking = 6;
                }
            }
        } else if (forcar_tela == TELA_AJUDA || forcar_tela == TELA_MENU) {
            /* nada extra */
        } else {
            if (!arquivos_carregar_ultimo(nome)) copiar_texto(nome, "Sir Robin", MAX_NOME);
            arquivos_sanitizar_nome(nome);
            nome_len = (int)strlen(nome);
            jogo_iniciar(&jogo, nome);
            if (opcoes.seed_definida) jogo.rng = opcoes.seed;
            tela = (Tela)forcar_tela;
        }
        if (forcar_tela != TELA_JOGO && forcar_tela != TELA_FIM)
            tela = (Tela)forcar_tela;
    }

    relogio_anterior = SDL_GetPerformanceCounter();

    while (rodando) {
        SDL_Event ev;
        Uint64 agora = SDL_GetPerformanceCounter();
        float dt = (float)(agora - relogio_anterior) /
                   (float)SDL_GetPerformanceFrequency();
        relogio_anterior = agora;
        if (dt > 0.10f) dt = 0.10f;
        frames++;
        jogo.tempo_total += dt;

        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_QUIT) { sessao_finalizar(&jogo); rodando = 0; continue; }
            if (ev.type == SDL_WINDOWEVENT &&
                ev.window.event == SDL_WINDOWEVENT_CLOSE) { sessao_finalizar(&jogo); rodando = 0; continue; }
            if (ev.type == SDL_WINDOWEVENT &&
                (ev.window.event == SDL_WINDOWEVENT_RESIZED ||
                 ev.window.event == SDL_WINDOWEVENT_SIZE_CHANGED)) {
                if (!opcoes.shot)
                    manter_proporcao_janela(janela, ultimo_w, ultimo_h);
                SDL_GetWindowSize(janela, &ultimo_w, &ultimo_h);
                continue;
            }

            if (ev.type == SDL_TEXTINPUT && tela == TELA_NOME) {
                nome_inserir(nome, &nome_len, ev.text.text);
                continue;
            }

            if (ev.type != SDL_KEYDOWN) continue;
            if (ev.key.repeat) continue;

            if (ev.key.keysym.sym == SDLK_F11 ||
                (ev.key.keysym.sym == SDLK_RETURN &&
                 (ev.key.keysym.mod & KMOD_ALT))) {
                alternar_tela_cheia(janela);
                audio_tocar(SOM_UI);
                continue;
            }

            if (ev.key.keysym.sym == SDLK_F2 && tela == TELA_JOGO) {
                int dw = VW, dh = VH;
                SDL_GL_GetDrawableSize(janela, &dw, &dh);
                if (salvar_ppm("flappy_parry.ppm", dw, dh))
                    printf("Screenshot salvo em flappy_parry.ppm\n");
                continue;
            }

            if (ev.key.keysym.sym == SDLK_m && tela != TELA_NOME) {
                audio_alternar_mudo();
                continue;
            }

            switch (tela) {
                case TELA_MENU:
                    if (ev.key.keysym.sym == SDLK_UP || ev.key.keysym.sym == SDLK_w) {
                        opcao_menu = (opcao_menu + 3) % 4;
                        audio_tocar(SOM_UI);
                    } else if (ev.key.keysym.sym == SDLK_DOWN || ev.key.keysym.sym == SDLK_s) {
                        opcao_menu = (opcao_menu + 1) % 4;
                        audio_tocar(SOM_UI);
                    } else if (ev.key.keysym.sym == SDLK_ESCAPE) {
                        sessao_finalizar(&jogo);
                        rodando = 0;
                    } else if (ev.key.keysym.sym == SDLK_1) { opcao_menu = 0; goto menu_escolher; }
                    else if (ev.key.keysym.sym == SDLK_2) { opcao_menu = 1; goto menu_escolher; }
                    else if (ev.key.keysym.sym == SDLK_3) { opcao_menu = 2; goto menu_escolher; }
                    else if (ev.key.keysym.sym == SDLK_4) { opcao_menu = 3; goto menu_escolher; }
                    else if (ev.key.keysym.sym == SDLK_RETURN ||
                             ev.key.keysym.sym == SDLK_KP_ENTER ||
                             ev.key.keysym.sym == SDLK_SPACE) {
                        menu_escolher:
                        audio_tocar(SOM_UI);
                        if (opcao_menu == 0) {
                            if (arquivos_carregar_ultimo(nome)) arquivos_sanitizar_nome(nome);
                            else nome[0] = '\0';
                            nome_len = (int)strlen(nome);
                            tela = TELA_NOME;
                            SDL_StartTextInput();
                        } else if (opcao_menu == 1) {
                            recarregar_ranking(&jogo);
                            tela = TELA_RANKING;
                        } else if (opcao_menu == 2) {
                            tela = TELA_AJUDA;
                        } else {
                            sessao_finalizar(&jogo);
                            rodando = 0;
                        }
                    }
                    break;

                case TELA_NOME:
                    if (ev.key.keysym.sym == SDLK_ESCAPE) {
                        SDL_StopTextInput();
                        tela = TELA_MENU;
                        audio_tocar(SOM_UI);
                    } else if (ev.key.keysym.sym == SDLK_BACKSPACE) {
                        nome_apagar(nome, &nome_len);
                    } else if (ev.key.keysym.sym == SDLK_RETURN ||
                               ev.key.keysym.sym == SDLK_KP_ENTER) {
                        if (nome_len == 0) {
                            if (!arquivos_carregar_ultimo(nome))
                                copiar_texto(nome, "Anonimo", MAX_NOME);
                        }
                        arquivos_sanitizar_nome(nome);
                        copiar_texto(jogo.passaro.nome, nome, MAX_NOME);
                        SDL_StopTextInput();
                        sessao_finalizar(&jogo); /* sessao anterior, se houver */
                        jogo_iniciar(&jogo, nome);
                        sessao_iniciar(&jogo);
                        if (opcoes.seed_definida) jogo.rng = opcoes.seed;
                        tela = TELA_JOGO;
                        audio_tocar(SOM_UI);
                    }
                    break;

                case TELA_JOGO:
                    if (ev.key.keysym.sym == SDLK_SPACE ||
                        ev.key.keysym.sym == SDLK_w ||
                        ev.key.keysym.sym == SDLK_UP) {
                        jogo_pular(&jogo);
                    } else if (ev.key.keysym.sym == SDLK_f) {
                        jogo_parry(&jogo);
                    } else if (ev.key.keysym.sym == SDLK_p ||
                               ev.key.keysym.sym == SDLK_ESCAPE) {
                        tela = TELA_PAUSA;
                        audio_tocar(SOM_UI);
                    } else if (ev.key.keysym.sym == SDLK_q) {
                        sessao_finalizar(&jogo);
                        tela = TELA_MENU;
                    }
                    break;

                case TELA_PAUSA:
                    if (ev.key.keysym.sym == SDLK_p ||
                        ev.key.keysym.sym == SDLK_ESCAPE ||
                        ev.key.keysym.sym == SDLK_RETURN) {
                        tela = TELA_JOGO;
                        audio_tocar(SOM_UI);
                    } else if (ev.key.keysym.sym == SDLK_q) {
                        sessao_finalizar(&jogo);
                        tela = TELA_MENU;
                    }
                    break;

                case TELA_FIM:
                    if (ev.key.keysym.sym == SDLK_RETURN ||
                        ev.key.keysym.sym == SDLK_KP_ENTER ||
                        ev.key.keysym.sym == SDLK_SPACE) {
                        jogo_iniciar(&jogo, nome);
                        if (opcoes.seed_definida) jogo.rng = opcoes.seed;
                        tela = TELA_JOGO;
                        audio_tocar(SOM_UI);
                    } else if (ev.key.keysym.sym == SDLK_ESCAPE) {
                        sessao_finalizar(&jogo);
                        tela = TELA_MENU;
                        audio_tocar(SOM_UI);
                    }
                    break;

                case TELA_RANKING:
                case TELA_AJUDA:
                    if (ev.key.keysym.sym == SDLK_ESCAPE ||
                        ev.key.keysym.sym == SDLK_RETURN ||
                        ev.key.keysym.sym == SDLK_KP_ENTER ||
                        ev.key.keysym.sym == SDLK_BACKSPACE) {
                        tela = TELA_MENU;
                        audio_tocar(SOM_UI);
                    }
                    break;
            }
        }

        /* ------------------ largura visivel ------------------ */
        {
            int dw = VW, dh = VH;
            SDL_GL_GetDrawableSize(janela, &dw, &dh);
            jogo.largura_visivel = render_largura_logica(dw, dh) / (float)TILE;
        }

        /* ------------------ atualizacao ------------------ */
        if (tela == TELA_JOGO || tela == TELA_FIM ||
            (tela == TELA_PAUSA && demo_ativo)) {
            if (!jogo.iniciado && demo_ativo) jogo_pular(&jogo);

            if (demo_ativo && jogo.passaro.vivo)
                autopiloto(&jogo, dt, &auto_flap_cd, &auto_parry_cd);

            acumulador += dt;
            {
                int passos = 0;
                while (acumulador >= 1.0f / 120.0f && passos < 12) {
                    jogo_atualizar(&jogo, 1.0f / 120.0f);
                    acumulador -= 1.0f / 120.0f;
                    passos++;
                }
            }

            if (!jogo.passaro.vivo && !jogo.pontuacao_salva) {
                jogo.pontuacao_salva = 1;
                if (!opcoes.shot) {
                    int melhor = jogo.sessao_melhor_pontos;
                    recarregar_ranking(&jogo);
                    if (jogo.n_ranking > 0 && jogo.ranking[0].pontuacao > melhor)
                        melhor = jogo.ranking[0].pontuacao;
                    jogo.novo_recorde = (jogo.passaro.pontos > melhor &&
                                         jogo.passaro.pontos > 0);
                    /* Nao grava ainda: a partida entra no melhor da sessao. */
                    sessao_registrar_partida(&jogo);
                    if (jogo.novo_recorde) audio_tocar(SOM_RECORDE);
                }
            }

            if (tela == TELA_JOGO && !jogo.passaro.vivo &&
                jogo.pontuacao_salva && jogo.morte_timer <= 0.0f)
                tela = TELA_FIM;
        }

        /* ------------------ screenshot/demo ------------------ */
        if (opcoes.shot && !shot_feito && forcar_tela != -1) {
            int pronto = 0;
            if (forcar_tela == TELA_JOGO) {
                if (!demo_ativo) {
                    pronto = 1;
                } else if (demo_ativo && jogo.passaro.vivo && jogo.tempo >= opcoes.tempo_alvo) {
                    if (!demo_pediu_parry) {
                        demo_pediu_parry = 1;
                        jogo.passaro.parry_recarga = 0.0f;
                        if (jogo_parry(&jogo))
                            shot_espera = 0.17f;
                    }
                    if (shot_espera > 0.0f) {
                        shot_espera -= dt;
                        if (shot_espera <= 0.0f) pronto = 1;
                    } else {
                        pronto = 1;
                    }
                } else if (jogo.passaro.vivo && jogo.tempo >= opcoes.tempo_alvo + 4.0f) {
                    pronto = 1;
                } else if (!jogo.passaro.vivo) {
                    pronto = 1;
                }
            } else if (forcar_tela == TELA_FIM) {
                if (jogo.tempo >= opcoes.tempo_alvo && jogo.passaro.vivo) {
                    copiar_texto(jogo.causa, "Uma pedra de catapulta te acertou!", MAX_TEXTO);
                    jogo.passaro.vivo = 0;
                    jogo.passaro.pontos = 1370;
                    jogo.passaro.tempo_s = 62;
                    jogo.passaro.parries = 15;
                    jogo.novo_recorde = 1;
                }
                if (jogo.passaro.vivo == 0) pronto = 1;
            } else if (forcar_tela == TELA_PAUSA) {
                if (jogo.tempo >= opcoes.tempo_alvo || !jogo.passaro.vivo) pronto = 1;
            } else {
                pronto = 1;
            }

            if (pronto) {
                int dw = VW, dh = VH;
                SDL_GL_GetDrawableSize(janela, &dw, &dh);
                render_iniciar_quadro(dw, dh);
                switch (tela) {
                    case TELA_MENU:    render_menu(&jogo, opcao_menu); break;
                    case TELA_NOME:    render_nome(&jogo, nome, 1); break;
                    case TELA_RANKING: render_ranking(&jogo); break;
                    case TELA_AJUDA:   render_ajuda(&jogo); break;
                    case TELA_FIM:     render_fim(&jogo); break;
                    case TELA_PAUSA:   render_pausa(&jogo); break;
                    case TELA_JOGO:    render_jogo(&jogo); break;
                }
                if (salvar_ppm(opcoes.shot, dw, dh))
                    printf("Screenshot salvo em %s (%dx%d)\n", opcoes.shot, dw, dh);
                shot_feito = 1;
                rodando = 0;
                pedir_screenshot_demo(&jogo, opcoes.shot);
            }
        }

        /* ------------------ render ------------------ */
        {
            int dw = VW, dh = VH;
            SDL_GL_GetDrawableSize(janela, &dw, &dh);
            render_iniciar_quadro(dw, dh);
            switch (tela) {
                case TELA_MENU:    render_menu(&jogo, opcao_menu); break;
                case TELA_NOME:    render_nome(&jogo, nome, 1); break;
                case TELA_JOGO:    render_jogo(&jogo); break;
                case TELA_RANKING: render_ranking(&jogo); break;
                case TELA_AJUDA:   render_ajuda(&jogo); break;
                case TELA_FIM:     render_fim(&jogo); break;
                case TELA_PAUSA:   render_pausa(&jogo); break;
            }
            SDL_GL_SwapWindow(janela);
        }
    }

    /* Rede de seguranca: se a sessao ainda estiver aberta (ex.: saida
     * inesperada do loop), grava a maior pontuacao antes de encerrar. */
    sessao_finalizar(&jogo);

    jogo_destruir(&jogo);
    free(jogo.ranking);
    render_encerrar();
    audio_encerrar();
    SDL_GL_DeleteContext(gl);
    SDL_DestroyWindow(janela);
    SDL_Quit();
    return 0;
}
