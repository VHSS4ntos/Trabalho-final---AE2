/* =====================================================================
 *  FLAPPY PARRY - EDICAO OPENGL
 *
 *  COMPILAR (Linux):
 *    cmake -S . -B build && cmake --build build
 *  ou:
 *    gcc -std=c99 -O2 -Wall -Wextra -o flappy_parry_gl src/arquivos.c src/audio.c \
 *        src/demo.c src/desenho.c src/fonte.c src/jogo.c src/main.c src/ordenacao.c \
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
#include "demo.h"
#include "jogo.h"
#include "ordenacao.h"
#include "render.h"
#include "tipos.h"
#include "util.h"

/* ------------------------------------------------------------------ */
/*  Argumentos de linha de comando                                     */
/* ------------------------------------------------------------------ */

typedef struct {
    int selftest;           /* roda a bateria de testes sem janela        */
    int tela_cheia;         /* abre direto em tela cheia                  */
    int demo;               /* inicia o piloto automatico (modo demo)     */
    int demo_bench;         /* roda a bateria headless do piloto          */
} Opcoes;

static Opcoes opcoes;

static void ler_argumentos(int argc, char **argv) {
    int i;
    memset(&opcoes, 0, sizeof opcoes);
    for (i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--selftest")) {
            opcoes.selftest = 1;
        } else if (!strcmp(argv[i], "--tela-cheia") ||
                   !strcmp(argv[i], "--fullscreen")) {
            opcoes.tela_cheia = 1;
        } else if (!strcmp(argv[i], "--demo")) {
            opcoes.demo = 1;
        } else if (!strcmp(argv[i], "--demo-bench")) {
            opcoes.demo_bench = 1;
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
    int janela_w = VW, janela_h = VH;
    int ultimo_w = VW, ultimo_h = VH;
    Demo demo;
    int demo_ativo;

    ler_argumentos(argc, argv);
    memset(&jogo, 0, sizeof jogo);
    memset(&demo, 0, sizeof demo);
    demo_ativo = opcoes.demo;

    if (opcoes.selftest) return executar_selftest();
    if (opcoes.demo_bench) return demo_benchmark(600.0f);

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) != 0) {
        fprintf(stderr, "Erro SDL_Init: %s\n", SDL_GetError());
        return 1;
    }
    audio_iniciar();

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 0);
    SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 0);
    SDL_GL_SetAttribute(SDL_GL_RED_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_GREEN_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_BLUE_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, 8);

    calcular_tamanho_janela(&janela_w, &janela_h);
    janela = SDL_CreateWindow("Flappy Parry - Edicao OpenGL",
                              SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                              janela_w, janela_h,
                              SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);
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
    SDL_GL_SetSwapInterval(1);

    if (opcoes.tela_cheia)
        SDL_SetWindowFullscreen(janela, SDL_WINDOW_FULLSCREEN_DESKTOP);

    if (!render_iniciar()) {
        fprintf(stderr, "Erro ao carregar texturas.\n");
        SDL_GL_DeleteContext(gl);
        SDL_DestroyWindow(janela);
        SDL_Quit();
        return 1;
    }

    jogo.rng = 0xC0FFEEu;

    if (demo_ativo) {
        demo_reiniciar(&demo, &jogo);
        tela = TELA_JOGO;
    }

    relogio_anterior = SDL_GetPerformanceCounter();

    while (rodando) {
        SDL_Event ev;
        Uint64 agora = SDL_GetPerformanceCounter();
        float dt = (float)(agora - relogio_anterior) /
                   (float)SDL_GetPerformanceFrequency();
        relogio_anterior = agora;
        if (dt > 0.10f) dt = 0.10f;
        jogo.tempo_total += dt;

        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_QUIT) { sessao_finalizar(&jogo); rodando = 0; continue; }
            if (ev.type == SDL_WINDOWEVENT &&
                ev.window.event == SDL_WINDOWEVENT_CLOSE) { sessao_finalizar(&jogo); rodando = 0; continue; }
            if (ev.type == SDL_WINDOWEVENT &&
                (ev.window.event == SDL_WINDOWEVENT_RESIZED ||
                 ev.window.event == SDL_WINDOWEVENT_SIZE_CHANGED)) {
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
                        tela = TELA_JOGO;
                        audio_tocar(SOM_UI);
                    }
                    break;

                case TELA_JOGO:
                    if (demo_ativo &&
                        ev.key.keysym.sym != SDLK_p &&
                        ev.key.keysym.sym != SDLK_ESCAPE &&
                        ev.key.keysym.sym != SDLK_q) {
                        /* no modo demo o piloto controla o passaro */
                        break;
                    }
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
        if (tela == TELA_JOGO || tela == TELA_FIM) {
            acumulador += dt;
            {
                int passos = 0;
                while (acumulador >= 1.0f / 120.0f && passos < 12) {
                    if (demo_ativo && tela == TELA_JOGO)
                        demo_decidir(&demo, &jogo, 1.0f / 120.0f);
                    jogo_atualizar(&jogo, 1.0f / 120.0f);
                    acumulador -= 1.0f / 120.0f;
                    passos++;
                }
            }

            if (!demo_ativo && !jogo.passaro.vivo && !jogo.pontuacao_salva) {
                jogo.pontuacao_salva = 1;
                {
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

            if (demo_ativo) {
                if (!jogo.passaro.vivo && jogo.morte_timer <= 0.0f)
                    demo_reiniciar(&demo, &jogo);
            } else if (tela == TELA_JOGO && !jogo.passaro.vivo &&
                       jogo.pontuacao_salva && jogo.morte_timer <= 0.0f) {
                tela = TELA_FIM;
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
