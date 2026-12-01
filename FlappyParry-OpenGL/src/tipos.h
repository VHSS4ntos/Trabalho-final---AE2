/* =====================================================================
 *  tipos.h - Constantes, tipos e estado global do Flappy Parry (OpenGL)
 *
 *  O mapa logico tem 32 x 32 tiles (COLS x ROWS). A janela mostra o mapa
 *  inteiro na vertical e rola horizontalmente, como o Flappy classico.
 * ===================================================================== */
#ifndef TIPOS_H
#define TIPOS_H

/* ---- Geometria do mundo ------------------------------------------- */
#define TILE            24                     /* pixels por tile        */
#define COLS            32                     /* tiles visiveis na horizontal */
#define ROWS            32                     /* altura do mapa em tiles */
#define VW              (COLS * TILE)          /* 768 px logicos         */
#define HUD_H           84                     /* faixa superior (HUD)   */
#define VH              (ROWS * TILE + HUD_H)  /* 852 px logicos         */

/* ---- Jogador ------------------------------------------------------- */
#define MAX_NOME        21                     /* 20 caracteres + '\0'   */
#define PASSARO_X          8.0f                /* coluna fixa (tiles)    */
#define PASSARO_ESCALA     1.94f               /* tamanho visual do passaro (+15%) */
#define PASSARO_RAIO       0.52f               /* raio de colisao (tiles)*/
#define PASSARO_HITBOX_X   0.60f               /* meia-largura de colisao */
#define PASSARO_HITBOX_Y   0.55f               /* meia-altura de colisao  */
#define PASSARO_MEIA_ALTURA 0.85f              /* meia-altura do sprite   */
#define GRAVIDADE       94.64f                 /* tiles/s^2 (fisica 30% mais rapida) */
#define IMPULSO         (-26.21f)              /* tiles/s ao bater asas (+20%) */
#define VEL_MAX_QUEDA   29.9f                  /* tiles/s                */
#define CHAO_Y          31.15f                 /* altura do chao (tiles) */

/* ---- Muralhas (canos) ---------------------------------------------- */
#define GAP_ALTURA      11                     /* abertura vertical (-10%) */
#define CANO_LARGURA    4                      /* largura em tiles       */
#define CANO_ESPACO     14.5f                  /* distancia entre canos  */
#define CANO_VEL_BASE   7.80f                  /* tiles/s (rolagem +25%) */
#define CANO_VEL_MAX    14.30f

/* ---- Parry circular ------------------------------------------------ */
#define PARRY_DURACAO      0.35f               /* tempo de expansao (s)  */
#define PARRY_RAIO_INICIAL 0.85f               /* tiles                  */
#define PARRY_RAIO_MAX     3.60f               /* tiles                  */
#define PARRY_ESPESSURA    0.10f               /* espessura do anel (fracao do raio) */
#define PARRY_RECARGA      1.05f               /* recarga total (s)      */
#define BONUS_PARRY        50

/* ---- Pontuacao / arquivos ------------------------------------------ */
#define TOP_RANKING     10
#define ARQ_RANKING     "ranking.txt"
#define ARQ_ULTIMO      "ultimo_jogador.txt"

/* ---- Limites de vetores dinamicos ---------------------------------- */
#define MAX_PARTICULAS  360
#define MAX_TEXTO       96

typedef enum {
    TELA_MENU,
    TELA_NOME,
    TELA_JOGO,
    TELA_PAUSA,
    TELA_FIM,
    TELA_RANKING,
    TELA_AJUDA
} Tela;

typedef enum { PEDRA_ATIVA, PEDRA_REBATIDA } StatusPedra;

/* Passaro-cavaleiro: fisica, pontuacao e estado do parry. */
typedef struct {
    char  nome[MAX_NOME];
    float y;                /* centro vertical em tiles (0 = topo)      */
    float vy;               /* velocidade vertical (tiles/s)            */
    float tilt;             /* inclinacao visual em graus               */
    int   vivo;
    int   pontos;
    int   tempo_s;
    int   parries;
    float parry_ativo;      /* tempo restante do anel (0 = inativo)     */
    float parry_recarga;    /* cooldown restante                        */
    float parry_raio;       /* raio atual do anel em tiles              */
    float anim;             /* tempo acumulado para animacao            */
    float flash;            /* brilho curto ao rebater                  */
} Passaro;

/* Cano/muralha: par de torres de pedra com uma abertura. */
typedef struct {
    float x;                /* coordenada de mundo em tiles             */
    int   gap_y;
    int   gap_altura;
    int   largura;
    int   variante;         /* muda o desenho (musgo, janelas)          */
} Cano;

/* Pedra de catapulta. */
typedef struct {
    float x, y;             /* centro em tiles                          */
    float vx, vy;           /* tiles/s                                  */
    float raio;             /* tiles                                    */
    float rot, rotv;        /* rotacao visual                           */
    float vida;             /* usada na animacao de rebatida            */
    StatusPedra status;
    int   variante;
} Pedra;

/* Faisca/particula usada em explosoes, rastro e parry. */
typedef struct {
    float x, y;             /* pixels de tela                           */
    float vx, vy;           /* pixels/s                                 */
    float vida, vida_max;
    float tam;
    float r, g, b;
    int   brilho;           /* 1 = blending aditivo                     */
} Particula;

/* Linha do ranking. */
typedef struct {
    char nome[MAX_NOME];
    int  pontuacao;
    int  tempo;
} Registro;

/* Estado completo de uma partida. Vetores alocados dinamicamente. */
typedef struct {
    Passaro passaro;

    Cano  *canos;           /* malloc + realloc                        */
    int    n_canos, cap_canos;

    Pedra *pedras;          /* malloc + realloc                        */
    int    n_pedras, cap_pedras;

    Particula particulas[MAX_PARTICULAS];
    int    n_particulas;

    Registro *ranking;      /* historico lido do arquivo               */
    int       n_ranking;

    float camera_x;         /* deslocamento do mundo em tiles          */
    float largura_visivel;  /* colunas visiveis na tela (0 = COLS)     */
    float tempo;            /* tempo sobrevivido da partida            */
    float tempo_total;      /* relogio global (animacoes/menu)         */
    float prox_cano_x;      /* proxima muralha (mundo)                 */
    float prox_pedra;       /* contagem regressiva para nova pedra     */
    float shake;            /* tremor de tela ao morrer/rebater        */
    float flash_tela;       /* clarão dourado do parry                 */

    char  mensagem[MAX_TEXTO];
    float msg_timer;
    char  causa[MAX_TEXTO]; /* motivo do fim de jogo                   */

    int   iniciado;         /* 1 depois do primeiro voo                 */
    float morte_timer;      /* contagem para exibir a tela de fim      */
    int   pontuacao_salva;  /* 1 = partida ja contabilizada na sessao  */
    int   novo_recorde;

    /* Sessao: varias partidas do mesmo jogador ate voltar ao menu.
     * So no fim da sessao uma unica linha e gravada no ranking. */
    int   sessao_ativa;         /* 1 = sessao aberta                   */
    int   sessao_melhor_pontos; /* maior pontuacao de toda a sessao    */
    int   sessao_melhor_tempo;  /* tempo da partida com a maior        */

    unsigned int rng;
} Jogo;

#endif /* TIPOS_H */
