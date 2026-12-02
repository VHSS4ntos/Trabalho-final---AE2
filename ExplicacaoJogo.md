# Explicação do Código — Flappy Parry (OpenGL)

> Documento de estudo gerado a partir da leitura completa do código do projeto
> **`FlappyParry-OpenGL/`** (C99 + SDL2 + OpenGL). O objetivo é explicar **o
> código essencial** do jogo, arquivo por arquivo.
>
> O texto segue a ordem em que o programa realmente executa: inicialização →
> loop → simulação → renderização → persistência. Ao final há um guia de onde
> alterar cada coisa e uma lista de pontos de atenção.

---

## Sumário

1. [Visão geral](#1-visão-geral)
2. [Mapa de arquivos](#2-mapa-de-arquivos)
3. [Arquitetura e fluxo de dados](#3-arquitetura-e-fluxo-de-dados)
4. [Modelo de coordenadas](#4-modelo-de-coordenadas)
5. [Constantes e tipos (`tipos.h`)](#5-constantes-e-tipos-tiposh)
6. [Estruturas de dados](#6-estruturas-de-dados)
7. [Loop principal e máquina de estados (`main.c`)](#7-loop-principal-e-máquina-de-estados-mainc)
8. [Simulação do jogo (`jogo.c`)](#8-simulação-do-jogo-jogoc)
9. [Renderização (`render.c`)](#9-renderização-renderc)
10. [Primitivas OpenGL (`desenho.c`)](#10-primitivas-opengl-desenhoc)
11. [Texturas (`texturas.c`)](#11-texturas-texturasc)
12. [Fonte bitmap (`fonte.c`)](#12-fonte-bitmap-fontec)
13. [Áudio sintetizado (`audio.c`)](#13-áudio-sintetizado-audioc)
14. [Persistência do ranking (`arquivos.c`)](#14-persistência-do-ranking-arquivosc)
15. [Ordenação (`ordenacao.c`)](#15-ordenação-ordenacaoc)
16. [Utilidades (`util.c`)](#16-utilidades-utilc)
17. [Compilação e execução](#17-compilação-e-execução)
18. [Guia de alteração](#18-guia-de-alteração)
19. [Pontos de atenção](#19-pontos-de-atenção)
20. [Glossário](#20-glossário)

---

## 1. Visão geral

**Flappy Parry** é um *Flappy Bird* medieval. O jogador controla um pássaro-
cavaleiro que atravessa muralhas de pedra e precisa rebater pedras de catapulta
com um **parry circular de 360°**.

A jogabilidade essencial é:

| Elemento | Regra |
| --- | --- |
| Voar | `ESPAÇO`, `W` ou `↑` aplicam um impulso vertical negativo (para cima). |
| Gravidade | Puxa o pássaro continuamente para baixo. |
| Muralhas | Pares de torres com uma abertura; tocar na pedra encerra a partida. |
| Pedras | Chegam pela direita, em linha reta ou diagonal, mirando perto do jogador. |
| Parry | `F` cria um anel dourado que se expande por 360° e rebate pedras ao alcance. |
| Pontuação | `10 × segundos sobrevividos + 50 × pedras rebatidas`. |
| Ranking | Melhores partidas salvas em `ranking.txt`, ordenadas por QuickSort. |

---

## 2. Mapa de arquivos

### 2.1 Estrutura do projeto — `FlappyParry-OpenGL/`

```
FlappyParry-OpenGL/
├── src/
│   ├── main.c        (793 linhas)  Janela SDL2, loop, estados, sessão, CLI
│   ├── jogo.c        (468 linhas)  Física, canos, pedras, parry, colisões
│   ├── jogo.h        ( 31 linhas)  API da simulação
│   ├── render.c      (1003 linhas) Cena, fundo, HUD, menus, telas
│   ├── render.h      ( 27 linhas)  API de renderização
│   ├── texturas.c    (434 linhas)  Texturas procedurais + sprite PNG
│   ├── texturas.h    ( 37 linhas)  Struct Texturas e API
│   ├── desenho.c     (154 linhas)  Retângulos, círculos, anéis em OpenGL
│   ├── desenho.h     ( 32 linhas)  Struct Cor e API de primitivas
│   ├── fonte.c       (124 linhas)  Fonte bitmap 8×8 em atlas OpenGL
│   ├── fonte.h       ( 20 linhas)  API de texto
│   ├── fonte8x8.h    (109 linhas)  Tabela de glifos ASCII 32..126
│   ├── audio.c       (171 linhas)  Sintetizador de efeitos em tempo real
│   ├── audio.h       ( 24 linhas)  API de som
│   ├── arquivos.c    ( 95 linhas)  Leitura/gravação do ranking
│   ├── arquivos.h    ( 28 linhas)  API de persistência
│   ├── ordenacao.c   ( 37 linhas)  QuickSort recursivo
│   ├── ordenacao.h   ( 13 linhas)  API do QuickSort
│   ├── util.c        ( 42 linhas)  RNG xorshift32, clamp, texto
│   ├── util.h        ( 16 linhas)  API utilitária
│   └── tipos.h       (164 linhas)  Constantes, enums e structs
├── stb/stb_image.h              Leitor de PNG (header público)
├── assets/sprite_sheet.png      Sprite do pássaro (6×2 quadros 48×48)
├── CMakeLists.txt               Build via CMake
├── Makefile                     Build alternativo via make/pkg-config
├── README.md                    Manual do jogo
├── ranking.txt                  Ranking persistido
└── ultimo_jogador.txt           Último nome usado
```

Também existem `build/` e `cmake-build-debug/` com artefatos e binários já
compilados.

### 2.2 Assets — `Passaro/`

| Arquivo | Uso |
| --- | --- |
| `sprite_sheet.png` | Usado pelo jogo (6 colunas × 2 linhas de quadros 48×48). |
| `idle.gif` / `parry.gif` | Referência visual da animação; não são lidos pelo jogo. |

---

## 3. Arquitetura e fluxo de dados

O projeto é dividido em camadas bem separadas:

```
                 ┌─────────────────────────────┐
                 │           main.c            │
                 │ janela SDL2, eventos, loop, │
                 │ máquina de estados, sessão  │
                 └──────────────┬──────────────┘
                                │ chama
        ┌───────────────────────┼────────────────────────┐
        ▼                       ▼                        ▼
┌───────────────┐      ┌────────────────┐       ┌────────────────┐
│    jogo.c     │      │    render.c    │       │   arquivos.c   │
│ simulação pura│      │ desenha o Jogo │       │ ranking em .txt│
│ (sem OpenGL)  │      │ (usa OpenGL)   │       │ + ordenacao.c  │
└───────┬───────┘      └───────┬────────┘       └────────────────┘
        │                      │
        │ usa                  │ usa
        ▼                      ▼
  util.c (RNG, clamp)   desenho.c, texturas.c,
                        fonte.c, audio.c
```

Princípio importante: **`jogo.c` não conhece OpenGL nem SDL**. Ele só recebe
um `Jogo*` e um `dt`, atualiza o estado e dispara efeitos de áudio/partículas
por meio de APIs pequenas. Isso permite rodar a simulação sem janela no
`--selftest`.

O estado inteiro de uma partida vive em uma única struct `Jogo`, declarada em
`tipos.h`. Os vetores de canos e pedras são alocados dinamicamente e crescem
com `realloc`.

---

## 4. Modelo de coordenadas

O mundo é lógico e independente da resolução da janela.

```
TILE = 24 px
COLS = 32 tiles  →  VW = 768 px lógicos
ROWS = 32 tiles  →  768 px de mundo
HUD_H = 84 px    →  VH = 32*24 + 84 = 852 px lógicos
```

- **Eixo X do mundo** é medido em *tiles*. A câmera (`camera_x`) avança para a
  direita; a tela mostra `mundo_x - camera_x`.
- **Eixo Y do mundo** também é medido em tiles, com `0` no topo do cenário e
  `CHAO_Y = 31.15` no chão.
- A projeção OpenGL é configurada como `glOrtho(0, largura_tela, VH, 0, -1, 1)`.
  Isso deixa o **Y crescendo para baixo**, igual à tela: `y = 0` é o topo.
- A faixa `0 .. HUD_H` pertence ao HUD; o cenário começa em `y = HUD_H`.

Conversões usadas em todo o código:

```c
/* jogo.c */
static float tela_x(const Jogo *j, float mundo_x) {
    return (mundo_x - j->camera_x) * (float)TILE;
}
static float tela_y(float mundo_y) {
    return (float)HUD_H + mundo_y * (float)TILE;
}
```

O pássaro fica sempre na coluna de tela `PASSARO_X = 8.0` tiles. Quem se move
é o mundo (`camera_x` cresce com a velocidade do cenário).

### Largura visível e tela cheia

Em janelas no formato 768:852, a largura lógica é 768. Em monitores
panorâmicos, o jogo **alarga o mundo** em vez de colocar barras
pretas:

```c
/* render.c */
float render_largura_logica(int dw, int dh) {
    float escala = (float)dh / (float)VH;
    float largura = (float)dw / escala;
    if (largura < (float)VW - 1.0f) return (float)VW; /* janela estreita */
    return largura;                                   /* janela larga   */
}
```

`main.c` guarda esse valor em `jogo.largura_visivel`, e `jogo.c` usa
`colunas_visiveis()` para gerar canos e pedras fora da borda direita real,
evitando que obstáculos "apareçam do nada" em tela cheia.

---

## 5. Constantes e tipos (`tipos.h`)

### 5.1 Geometria e física

| Constante | Valor | Significado |
| --- | ---: | --- |
| `TILE` | 24 | pixels por tile |
| `COLS` / `ROWS` | 32 / 32 | tamanho lógico do mapa |
| `VW` / `VH` | 768 / 852 | resolução lógica |
| `HUD_H` | 84 | altura da faixa de HUD |
| `PASSARO_X` | 8.0 | coluna fixa do pássaro (tiles) |
| `PASSARO_ESCALA` | 1.94 | escala visual (+15% sobre a base) |
| `PASSARO_RAIO` | 0.52 | raio de colisão com pedras (tiles) |
| `PASSARO_HITBOX_X` | 0.60 | meia-largura de colisão com muralhas |
| `PASSARO_HITBOX_Y` | 0.55 | meia-altura de colisão com muralhas |
| `PASSARO_MEIA_ALTURA` | 0.85 | meia-altura visual/física |
| `GRAVIDADE` | 94.64 | tiles/s² |
| `IMPULSO` | −26.21 | tiles/s ao bater asas |
| `VEL_MAX_QUEDA` | 29.9 | limite de queda (tiles/s) |
| `CHAO_Y` | 31.15 | altura do chão (tiles) |

### 5.2 Muralhas

| Constante | Valor | Significado |
| --- | ---: | --- |
| `GAP_ALTURA` | 11 | altura da abertura em tiles |
| `CANO_LARGURA` | 4 | largura da muralha em tiles |
| `CANO_ESPACO` | 14.5 | distância horizontal entre muralhas |
| `CANO_VEL_BASE` | 7.80 | velocidade inicial do cenário (tiles/s) |
| `CANO_VEL_MAX` | 14.30 | velocidade máxima |

### 5.3 Parry e pontuação

| Constante | Valor | Significado |
| --- | ---: | --- |
| `PARRY_DURACAO` | 0.35 s | tempo de expansão do anel |
| `PARRY_RAIO_INICIAL` | 0.85 | raio inicial (tiles) |
| `PARRY_RAIO_MAX` | 3.60 | raio máximo (tiles) |
| `PARRY_ESPESSURA` | 0.10 | folga de colisão do anel (fração do raio) |
| `PARRY_RECARGA` | 1.05 s | cooldown total |
| `BONUS_PARRY` | 50 | pontos por pedra rebatida |
| `TOP_RANKING` | 10 | entradas exibidas |
| `MAX_PARTICULAS` | 360 | limite do vetor fixo de partículas |
| `MAX_TEXTO` | 96 | tamanho de mensagens |

### 5.4 Enums

```c
typedef enum {
    TELA_MENU, TELA_NOME, TELA_JOGO, TELA_PAUSA,
    TELA_FIM, TELA_RANKING, TELA_AJUDA
} Tela;

typedef enum { PEDRA_ATIVA, PEDRA_REBATIDA } StatusPedra;
```

`Tela` é a máquina de estados da interface; `StatusPedra` diferencia uma pedra
que ameaça o jogador de uma que já foi rebatida e está apenas na animação.

---

## 6. Estruturas de dados

### 6.1 `Passaro`

```c
typedef struct {
    char  nome[MAX_NOME];
    float y;              /* centro vertical em tiles (0 = topo) */
    float vy;             /* velocidade vertical (tiles/s) */
    float tilt;           /* inclinação visual em graus */
    int   vivo;
    int   pontos;
    int   tempo_s;
    int   parries;
    float parry_ativo;    /* tempo restante do anel (0 = inativo) */
    float parry_recarga;  /* cooldown restante */
    float parry_raio;     /* raio atual do anel em tiles */
    float anim;           /* tempo acumulado para animação */
    float flash;          /* brilho curto ao rebater */
} Passaro;
```

O pássaro é o núcleo do estado. O parry tem três variáveis: tempo ativo,
recarga e raio atual. O raio é recalculado a cada update a partir do tempo
restante (não é integrado em X/Y).

### 6.2 `Cano` (muralha)

```c
typedef struct {
    float x;          /* coordenada de mundo em tiles */
    int   gap_y;      /* primeira linha da abertura */
    int   gap_altura;
    int   largura;
    int   variante;   /* 0..2: muda a cor/desenho */
} Cano;
```

A muralha é um par de torres: tudo acima de `gap_y` e tudo abaixo de
`gap_y + gap_altura` é sólido. `variante` só altera a tonalidade no desenho.

### 6.3 `Pedra`

```c
typedef struct {
    float x, y;
    float vx, vy;        /* tiles/s, incluindo diagonais */
    float raio;
    float rot, rotv;     /* rotação visual */
    float vida;          /* usada na animação de rebatida */
    StatusPedra status;
    int   variante;
} Pedra;
```

A pedra tem `vx` e `vy`, permitindo trajetórias diagonais mirando o jogador.

### 6.4 `Particula`

```c
typedef struct {
    float x, y;              /* pixels de tela */
    float vx, vy;            /* pixels/s */
    float vida, vida_max;
    float tam;
    float r, g, b;
    int   brilho;            /* 1 = blending aditivo */
} Particula;
```

As partículas são armazenadas em um vetor **fixo** de 360 posições dentro de
`Jogo`. Quando o vetor enche, `jogo_faiscas()` recicla uma partícula aleatória.

### 6.5 `Registro` (linha do ranking)

```c
typedef struct {
    char nome[MAX_NOME];
    int  pontuacao;
    int  tempo;
} Registro;
```

### 6.6 `Jogo` — estado completo

```c
typedef struct {
    Passaro passaro;

    Cano  *canos;      int n_canos,  cap_canos;   /* malloc + realloc */
    Pedra *pedras;     int n_pedras, cap_pedras;  /* malloc + realloc */

    Particula particulas[MAX_PARTICULAS];
    int    n_particulas;

    Registro *ranking; int n_ranking;

    float camera_x;        /* deslocamento do mundo em tiles */
    float largura_visivel; /* colunas visíveis (tela cheia) */
    float tempo;           /* tempo sobrevivido da partida */
    float tempo_total;     /* relógio global (animações/menu) */
    float prox_cano_x;     /* próxima muralha no mundo */
    float prox_pedra;      /* countdown para nova pedra */
    float shake;           /* tremor de tela */
    float flash_tela;      /* clarão dourado */

    char  mensagem[MAX_TEXTO];  float msg_timer;
    char  causa[MAX_TEXTO];

    int   iniciado;
    float morte_timer;
    int   pontuacao_salva;
    int   novo_recorde;

    int   sessao_ativa;
    int   sessao_melhor_pontos;
    int   sessao_melhor_tempo;

    unsigned int rng;
} Jogo;
```

Observações de projeto:

- `tempo` é o tempo **da partida**; `tempo_total` é o relógio **global**, usado
  para animações mesmo no menu/pausa.
- `iniciado` diferencia a tela "pronto" (pássaro pairando) do início real da
  física.
- `sessao_*` é o mecanismo que grava apenas a melhor partida de uma sequência
  do mesmo jogador (detalhado na seção 7.4).
- `rng` é o estado do gerador xorshift32, determinístico e re-semeado a cada
  `jogo_iniciar()`.

---

## 7. Loop principal e máquina de estados (`main.c`)

### 7.1 Inicialização

A ordem em `main()` é:

1. `ler_argumentos()` — opções de linha de comando (`--selftest`, `--tela-cheia`).
2. Se `--selftest`, roda `executar_selftest()` e sai (sem janela).
3. `SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER)`.
4. `audio_iniciar()` — falha silenciosamente se não houver dispositivo.
5. Configura atributos do contexto OpenGL **2.1** (compatibilidade).
6. Calcula o tamanho da janela (90% da área útil, mantendo 768:852).
7. Cria janela e contexto, `render_iniciar()` (texturas + fonte).
8. Define a seed inicial do RNG (`0xC0FFEE`).
9. Entra no `while (rodando)`.

### 7.2 Máquina de estados

O `switch (tela)` fica dentro do tratamento de eventos `SDL_KEYDOWN`.

| Estado | Teclas | Transição |
| --- | --- | --- |
| `TELA_MENU` | ↑/↓ ou W/S | percorre 4 opções (`(opcao + 1) % 4`) |
| | `1`..`4` | escolhe direto |
| | ENTER/ESPAÇO | Jogar → `TELA_NOME`; Ranking; Ajuda; Sair |
| | ESC | finaliza sessão e fecha o jogo |
| `TELA_NOME` | texto | `SDL_TEXTINPUT` insere ASCII imprimível (sem `;`) |
| | BACKSPACE | apaga caractere |
| | ENTER | sanitiza, copia o nome, inicia nova partida e sessão → `TELA_JOGO` |
| | ESC | volta ao menu |
| `TELA_JOGO` | ESPAÇO/W/↑ | `jogo_pular()` |
| | `F` | `jogo_parry()` |
| | `P`/ESC | `TELA_PAUSA` |
| | `Q` | finaliza sessão → `TELA_MENU` |
| `TELA_PAUSA` | `P`/ESC/ENTER | volta a `TELA_JOGO` |
| | `Q` | finaliza sessão → `TELA_MENU` |
| `TELA_FIM` | ENTER/ESPAÇO | reinicia a **mesma sessão** |
| | ESC | finaliza sessão → `TELA_MENU` |
| `TELA_RANKING` / `TELA_AJUDA` | ESC/ENTER/BACKSPACE | volta ao menu |

Teclas globais:

- `F11` ou `ALT+ENTER` → alterna tela cheia (`SDL_WINDOW_FULLSCREEN_DESKTOP`).
- `M` → liga/desliga o som.

### 7.3 Timestep fixo

O loop usa o relógio de alta precisão da SDL e um **acumulador**:

```c
Uint64 agora = SDL_GetPerformanceCounter();
float dt = (agora - relogio_anterior) / SDL_GetPerformanceFrequency();
if (dt > 0.10f) dt = 0.10f;   /* evita saltos após travadas */

acumulador += dt;
int passos = 0;
while (acumulador >= 1.0f / 120.0f && passos < 12) {
    jogo_atualizar(&jogo, 1.0f / 120.0f);
    acumulador -= 1.0f / 120.0f;
    passos++;
}
```

A simulação roda em passos fixos de **1/120 s** (120 Hz), independente da taxa
de quadros. Isso mantém a física estável e reproduzível. O limite de 12 passos
evita a "espiral da morte" se um quadro demorar muito.

### 7.4 Sessão do jogador

Esse é um dos detalhes mais importantes do projeto: **uma sessão inteira gera
uma única linha no ranking**.

- `sessao_iniciar()` zera o melhor da sessão ao confirmar o nome.
- Cada morte chama `sessao_registrar_partida()`, que guarda a maior pontuação
  (e o tempo correspondente) **sem gravar em disco**.
- `sessao_finalizar()` grava uma linha com o melhor da sessão e o último nome
  usado. Ela é chamada ao voltar ao menu, ao sair pelo menu, ao fechar a janela
  e numa "rede de segurança" no fim de `main()`.
- ENTER na tela de fim **reinicia a mesma sessão** (`jogo_iniciar` sem
  `sessao_iniciar`), então várias partidas seguidas contam como uma.

```c
static void sessao_registrar_partida(Jogo *j) {
    if (!j->sessao_ativa) return;
    if (j->passaro.pontos > j->sessao_melhor_pontos) {
        j->sessao_melhor_pontos = j->passaro.pontos;
        j->sessao_melhor_tempo  = j->passaro.tempo_s;
    }
}
```

### 7.5 Argumentos de linha de comando

`main.c` aceita apenas duas opções:

| Argumento | Efeito |
| --- | --- |
| `--selftest` | Roda QuickSort + 120 s de simulação automática sem janela |
| `--tela-cheia` / `--fullscreen` | Abre em tela cheia |

Qualquer outro argumento é ignorado com aviso em `stderr`.

---

## 8. Simulação do jogo (`jogo.c`)

### 8.1 Ciclo de vida

```c
void jogo_iniciar(Jogo *j, const char *nome);  /* nova partida, memória reaproveitada */
void jogo_destruir(Jogo *j);                   /* libera canos e pedras */
```

`jogo_iniciar()` faz `memset` do pássaro, zera contadores e câmera, posiciona o
pássaro em `y = 15.5`, define `prox_cano_x = COLS + 3` e `prox_pedra`, e
"tempera" o RNG com o tempo total. Os vetores **não são realocados**: o
`n_canos`/`n_pedras` volta a zero e a capacidade é reaproveitada.

`jogo_destruir()` libera `canos` e `pedras`; o ranking é liberado pelo
`main.c`, que é o dono dele.

### 8.2 Entrada

```c
int jogo_pular(Jogo *j) {
    if (!j->passaro.vivo) return 0;
    if (!j->iniciado) {
        j->iniciado = 1;
        j->passaro.vy = IMPULSO;
        /* partículas + som */
        return 1;
    }
    j->passaro.vy = IMPULSO;
    j->passaro.anim += 0.1f;
    /* som */
    return 1;
}

int jogo_parry(Jogo *j) {
    Passaro *p = &j->passaro;
    if (!p->vivo || !j->iniciado) return 0;
    if (p->parry_recarga > 0.0f) return 0;   /* ainda recarregando */
    p->parry_ativo   = PARRY_DURACAO;
    p->parry_recarga = PARRY_RECARGA;
    p->parry_raio    = PARRY_RAIO_INICIAL;
    /* flash, shake, partículas, som */
    return 1;
}
```

O primeiro pulo apenas "destrava" a partida; a física começa a contar a partir
daí. O parry só funciona durante o jogo e é bloqueado pela recarga.

### 8.3 Física do pássaro

Dentro de `jogo_atualizar()`:

```c
p->vy += GRAVIDADE * dt;
if (p->vy > VEL_MAX_QUEDA) p->vy = VEL_MAX_QUEDA;
p->y += p->vy * dt;

/* teto: não sai pelo topo */
float topo = PASSARO_MEIA_ALTURA * PASSARO_ESCALA + 0.10f;
if (p->y < topo) {
    p->y = topo;
    if (p->vy < 0.0f) p->vy = 0.0f;
}

/* inclinação visual suavizada */
float alvo = p->vy * 2.1f;
p->tilt += (alvo - p->tilt) * (dt * 14.0f);
p->tilt = limitar_f(p->tilt, -24.0f, 64.0f);
```

É integração de Euler semi-implícita: primeiro atualiza a velocidade, depois a
posição. A inclinação é apenas cosmética, mas acompanha a velocidade.

Antes de `iniciado`, o pássaro paira com uma senoide em `y = 15.5` e não sofre
gravidade.

### 8.4 Mundo e geração de muralhas

O cenário rola porque `camera_x` cresce:

```c
float vel = jogo_velocidade_cenario(j); /* 7.80 → 14.30 tiles/s */
j->camera_x += vel * dt;

while (j->prox_cano_x < j->camera_x + colunas_visiveis(j) + 3.0f) {
    criar_cano(j);
    j->prox_cano_x += CANO_ESPACO;
}
```

- As muralhas nascem **antes** de entrar na tela (fora da borda direita).
- `prox_cano_x` guarda a posição de mundo da próxima muralha.
- Muralhas que saíram pela esquerda são removidas por *swap-with-last*:
  `canos[i] = canos[n-1]; n--;`. Isso evita deslocar o vetor inteiro.

Crescimento dinâmico:

```c
static void garantir_canos(Jogo *j) {
    if (j->n_canos < j->cap_canos) return;
    int nova = j->cap_canos ? j->cap_canos * 2 : 8;
    Cano *tmp = realloc(j->canos, (size_t)nova * sizeof(Cano));
    if (!tmp) return;             /* falha silenciosa: mantém o vetor antigo */
    j->canos = tmp;
    j->cap_canos = nova;
}
```

A abertura é sorteada:

```c
c->gap_altura = GAP_ALTURA;
c->gap_y = 4 + sorteio(&j->rng, ROWS - GAP_ALTURA - 8);
c->largura = CANO_LARGURA;
c->variante = sorteio(&j->rng, 3);
```

Com `ROWS = 32` e `GAP_ALTURA = 11`, o topo da abertura é sorteado entre as
linhas **4 e 16** (12 posições possíveis) e a base fica entre **15 e 27**.

### 8.5 Pedras

As pedras são geradas por um *countdown* (`prox_pedra`). O intervalo diminui
com o tempo de jogo, aumentando a dificuldade:

```c
j->prox_pedra -= dt;
if (j->prox_pedra <= 0.0f) {
    float intervalo = 2.0f / 1.3f - j->tempo * 0.012f;
    if (intervalo < 0.85f / 1.3f) intervalo = 0.85f / 1.3f;
    criar_pedra(j);
    j->prox_pedra = intervalo + sorteio_f(&j->rng) * (0.75f / 1.3f);
}
```

`criar_pedra()` escolhe:

- posição de nascimento **à direita da tela visível**:
  `camera_x + vis + 2.5 + rand*3.0`;
- altura aleatória em `-3 .. ROWS+3`;
- um alvo próximo do pássaro (`±1 tile` em X, `±1.5` em Y);
- ângulo `atan2f(alvo_y - y, alvo_x - x)`;
- velocidade `8.32 + tempo*0.05915 + rand*1.82`, limitada a `14.95`;
- garante `vx <= -1.3` para que a pedra **sempre** venha pela frente.

A cada update, a pedra anda e gira:

```c
r->x += r->vx * dt;
r->y += r->vy * dt;
r->rot += r->rotv * dt;
```

### 8.6 Parry circular

O parry é uma máquina de três estados: **inativo**, **ativo** e **recarga**.

```c
static void atualizar_parry(Jogo *j, float dt) {
    Passaro *p = &j->passaro;

    if (p->parry_recarga > 0.0f) {
        p->parry_recarga -= dt;
        if (p->parry_recarga < 0.0f) p->parry_recarga = 0.0f;
    }

    if (p->parry_ativo > 0.0f) {
        p->parry_ativo -= dt;
        if (p->parry_ativo < 0.0f) p->parry_ativo = 0.0f;
        float prog = 1.0f - p->parry_ativo / PARRY_DURACAO;
        prog = 1.0f - powf(1.0f - prog, 3.0f);   /* ease-out cúbico */
        p->parry_raio = PARRY_RAIO_INICIAL +
                        (PARRY_RAIO_MAX - PARRY_RAIO_INICIAL) * prog;
    } else {
        p->parry_raio = 0.0f;
    }
}
```

O raio cresce de 0,85 até 3,60 tiles em 0,35 s, com desaceleração no final.
A colisão de rebatida é circular:

```c
float dx = r->x - px, dy = r->y - p->y;
float d = sqrtf(dx*dx + dy*dy);
if (d <= p->parry_raio * (1.0f + PARRY_ESPESSURA) + r->raio) {
    r->status = PEDRA_REBATIDA;
    r->vida = 0.50f;
    r->vx = -r->vx * 0.75f;   /* inverte e desacelera */
    r->vy = -r->vy * 0.75f;
    r->rotv *= 3.0f;
    p->parries++;
    /* flash, shake, mensagem, partículas, som */
}
```

Note que a colisão soma o raio da pedra e uma folga (`PARRY_ESPESSURA`), então
o anel rebate pedras que apenas encostam na borda. Depois de rebatida, a pedra
vira uma animação de 0,5 s e **não colide mais**.

### 8.7 Colisões

Três testes encerram a partida:

1. **Chão** — círculo/AABB aproximado:
   ```c
   if (p->y + PASSARO_MEIA_ALTURA * PASSARO_ESCALA >= CHAO_Y)
       morrer(j, "Voce caiu nas pedras do castelo!");
   ```
2. **Muralha** — AABB:
   ```c
   static int cano_bateu(const Passaro *p, const Cano *c, float px) {
       float meia_larg = PASSARO_HITBOX_X * PASSARO_ESCALA;
       float meia_alt  = PASSARO_HITBOX_Y * PASSARO_ESCALA;
       float esq = px - meia_larg, dir = px + meia_larg;
       float cima = p->y - meia_alt, baixo = p->y + meia_alt;
       float ce = c->x, cd = c->x + c->largura;
       if (dir < ce || esq > cd) return 0;
       return cima < c->gap_y || baixo > c->gap_y + c->gap_altura;
   }
   ```
3. **Pedra** — círculo × círculo:
   ```c
   static int pedra_no_passaro(const Pedra *r, float px, float py) {
       float dx = r->x - px, dy = r->y - py;
       float alcance = r->raio + PASSARO_RAIO * PASSARO_ESCALA;
       return dx*dx + dy*dy <= alcance*alcance;
   }
   ```

`morrer()` centraliza o fim de jogo: define `vivo = 0`, guarda a causa, liga o
tremor, emite partículas e toca o som de morte. O `morte_timer` de 1,05 s segura
a transição para a tela de fim.

### 8.8 Pontuação

```c
p->tempo_s = (int)j->tempo;
p->pontos  = p->tempo_s * 10 + p->parries * BONUS_PARRY;
```

O tempo é contado em `j->tempo` (float), incrementado apenas enquanto
`iniciado && vivo`. O bônus de parry é pago no momento da rebatida.

### 8.9 Partículas

`jogo_faiscas()` gera partículas em coordenadas de **tela** (não de mundo).
Cada uma tem vida, velocidade, tamanho e cor. `atualizar_particulas()` aplica
gravidade às partículas não brilhantes e arrasto às brilhantes. O render as
desenha em dois passes: aditivo (`brilho = 1`) e normal.

> Detalhe: como as partículas usam coordenadas de tela, elas não acompanham a
> rolagem da câmera. Para efeitos rápidos isso é imperceptível, mas é uma
> escolha consciente do código.

### 8.10 Pseudocódigo do update

```
jogo_atualizar(j, dt):
    limita dt a 0.05
    atualiza shake, flash_tela, msg_timer
    atualiza partículas

    se pássaro morto:
        decrementa morte_timer
        retorna

    p->anim += dt

    se !iniciado:
        paira com senoide
        atualiza parry
        retorna

    j->tempo += dt
    aplica gravidade e integra y
    limita teto e inclinação
    atualiza parry
    atualiza câmera, gera/remove canos
    atualiza pedras (spawn, movimento, rebatida, remoção)
    testa colisões (chão, canos, pedras) → morrer() e retorna
    atualiza pontuação
```

---

## 9. Renderização (`render.c`)

### 9.1 Pipeline de quadro

`main.c` chama, a cada quadro:

```c
render_iniciar_quadro(dw, dh);
switch (tela) { ... }   /* render_jogo, render_menu, ... */
SDL_GL_SwapWindow(janela);
```

`render_iniciar_quadro()`:

1. Calcula a escala `dh / VH`.
2. Se a tela é larga o bastante, usa o viewport inteiro e alarga a projeção
   (`largura_tela = dw / escala`).
3. Se a tela é mais estreita que 768:852, faz **letterbox** centralizado.
4. Limpa com cor escura.
5. Configura `glOrtho(0, largura_tela, VH, 0, -1, 1)` — Y para baixo.
6. Habilita blending e modo normal.

O jogo usa **OpenGL imediato (legacy)**, adequado ao contexto 2.1 pedido no
`main.c`. Não há shaders nem VBOs: cada primitiva é desenhada com
`glBegin/glEnd`. É simples e portátil, embora não seja o caminho moderno.

### 9.2 Ordem das camadas em `render_jogo()`

```
1. desenhar_fundo()      céu, estrelas, lua, nuvens, castelos
2. desenhar_tochas()     tochas no chão
3. [push matrix + shake]
4. desenhar_muralha()    para cada cano
5. desenhar_chao()
6. desenhar_sombra_passaro()
7. desenhar_pedra()      para cada pedra
8. desenhar_parry()      anel 360°
9. desenhar_passaro()
10. desenhar_particulas()
11. [pop matrix]
12. desenhar_hud()
13. mensagem_hud()
14. desenhar_pronto()    se !iniciado
15. flash_tela           clarão do parry
16. borda interna do quadro
```

O tremor (`shake`) é aplicado com `glTranslatef` em seno/cosseno de alta
frequência, afetando tudo que está na cena, mas **não** o HUD.

### 9.3 Fundo

- `desenhar_ceu()`: três gradientes verticais (azul → lilás → laranja).
- `desenhar_estrelas()`: estrelas pseudoaleatórias determinísticas por índice,
  cintilando com `sinf(tempo)`.
- `desenhar_lua()`: textura da lua com halo aditivo pulsante.
- `desenhar_nuvens()`: nuvens em parallax lento (`scroll * 0.10`).
- `desenhar_castelo()`: duas silhuetas em parallax (0,10 e 0,22), repetidas
  horizontalmente com `fmodf`.
- `desenhar_chao()`: piso texturizado com rolagem em `scroll * TILE`, mais
  linhas de destaque.

### 9.4 Muralhas

`desenhar_muralha()` desenha duas colunas texturizadas (acima e abaixo da
abertura), sombreamento lateral, "merlões" (ameias) no topo e na base,
gradientes de sombra na abertura e, quando há espaço, uma seteira iluminada.
A variante do cano tinge a pedra de verde (musgo) ou lilás.

### 9.5 Pássaro

O sprite é uma folha 288×96 (6 colunas × 2 linhas de quadros 48×48):

```c
float u0 = (quadro * 48) / 288.0f;
float u1 = (quadro * 48 + 48) / 288.0f;
float v0 = (linha * 48) / 96.0f;
float v1 = (linha * 48 + 41) / 96.0f;   /* corta 7 px da base */
```

- Linha 0 = animação normal; linha 1 = animação de parry.
- `quadro = (int)(p->anim * 9.0f) % 6` no voo normal.
- Durante o parry, o quadro segue o progresso do anel (0..5).
- Morto → tint acinzentado.
- `flash > 0` → halo aditivo ao redor.
- A rotação usa `p->tilt` (inclinação).

`desenhar_sombra_passaro()` desenha uma elipse no chão cujo tamanho/alpha
depende da distância do pássaro ao solo.

### 9.6 Pedras

`desenhar_pedra()`:

- Fora da tela → retorna cedo (culling).
- Pedra rebatida → halo aditivo + textura com alpha e escala crescente.
- Pedra ativa → halo quente, dois rastros atrás (usando `vx/vy`) e a rocha
  rotacionada com uma das quatro tonalidades.

### 9.7 Parry visual

`desenhar_parry()` desenha, em modo aditivo:

- um disco interno suave;
- três anéis concêntricos (principal + interno + externo);
- 24 raios radiais girando;
- duas coroas de "runas" girando em sentidos opostos;
- um núcleo pulsante.

A espessura do anel acompanha o raio (`r * 0.10`, entre 2,5 e 9 px), então o
anel parece compacto do início ao fim.

### 9.8 HUD

`desenhar_hud()` desenha a faixa superior de 84 px:

- **esquerda**: `PONTOS` com 6 dígitos;
- **centro**: título `PARRY CIRCULAR [F]`, barra de recarga e estado
  (`ATIVO - 360 GRAUS`, `PRONTO`, `RECARGA`);
- **direita**: `TEMPO` em segundos e `PARRIES`.

A barra usa `prontidao = 1 - parry_recarga / PARRY_RECARGA`. Atenção: ela
representa o **cooldown**, não a duração do anel; ao acionar o parry ela começa
a encher de novo enquanto o anel ainda está ativo.

### 9.9 Telas

| Função | Conteúdo |
| --- | --- |
| `render_menu` | Título, pássaro animado com anel decorativo, painel com 4 opções, rodapé |
| `render_nome` | Painel de pergaminho, campo de texto com cursor piscante |
| `render_fim` | Renderiza o jogo congelado ao fundo, escurece, painel com causa, pontos, tempo, parries; recorde opcional |
| `render_ranking` | Top 10 com cores de pódio, nome, pontos e tempo |
| `render_ajuda` | Lista de controles e textos explicativos sobre parry/objetivo/pontuação |
| `render_pausa` | Renderiza o jogo ao fundo, escurece, painel `PAUSADO` |

`render_fim` e `render_pausa` reutilizam `render_jogo` como pano de fundo. No
caso de `render_fim`, uma cópia rasa `Jogo cena = *j` é usada apenas para
limpar a mensagem temporária — os vetores dinâmicos não são copiados nem
liberados.

### 9.10 Auxiliares de layout

- `texto_direita()`: alinha texto pela borda direita.
- `texto_quebrado()`: quebra texto em palavras para caber em uma largura,
  retornando o Y final.
- `painel()`: pergaminho com moldura de madeira, filete dourado, rebites e
  vinheta.
- `titulo_ornamento()` / `titulo_painel()`: título com losango e linhas.
- `linha_controle()`: desenha uma "tecla" estilizada ao lado da descrição.

---

## 10. Primitivas OpenGL (`desenho.c`)

`desenho.c` isola todo o desenho 2D. As funções recebem coordenadas em pixels
lógicos e uma struct `Cor`:

```c
typedef struct { float r, g, b, a; } Cor;

Cor cor_rgb(unsigned int rgb, float a);      /* 0xRRGGBB + alpha */
Cor cor_rgba(int r, int g, int b, float a);  /* componentes 0..255 */
```

Modos de mistura:

```c
void desenho_modo_normal(void)  { glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); }
void desenho_modo_aditivo(void) { glBlendFunc(GL_SRC_ALPHA, GL_ONE); }
```

O modo aditivo é usado para brilhos, halos, fogo, parry e partículas.

| Função | Técnica |
| --- | --- |
| `desenho_ret` | `GL_QUADS` sem textura |
| `desenho_ret_grad` | `GL_QUADS` com cor diferente em cima/embaixo |
| `desenho_ret_tex` | `GL_QUADS` texturizado com coordenadas UV |
| `desenho_ret_tex_tile` | idem, com UV repetido (textura com `GL_REPEAT`) |
| `desenho_ret_tex_rot` | rotação manual dos 4 vértices (sem `glRotate`) |
| `desenho_circulo` | `GL_TRIANGLE_FAN` |
| `desenho_elipse` | `GL_TRIANGLE_FAN` com raios diferentes |
| `desenho_anel` | dois `GL_TRIANGLE_STRIP` com alpha 0 nas bordas |

`desenho_anel` merece destaque: ele desenha a faixa interna→meio com alpha 0→a
e a faixa meio→externa com alpha a→0. Isso cria um anel com brilho suave no
centro da espessura, sem precisar de textura.

---

## 11. Texturas (`texturas.c`)

Todas as texturas, exceto o sprite, são **geradas proceduralmente em memória**
na inicialização. Não há arquivos de imagem para cenário.

### 11.1 Ruído determinístico

```c
static unsigned int hash2(int x, int y, int semente) {
    unsigned int h = x * 374761393u + y * 668265263u + semente * 2147483647u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}
static float ruido(int x, int y, int semente) {
    return (hash2(x, y, semente) & 0xFFFF) / 65535.0f;
}
```

`ruido_suave()` faz interpolação bilinear com curva suave (`3t² - 2t³`), o que
gera manchas orgânicas (musgo, papel, rocha).

### 11.2 Imagens geradas

| Textura | Tamanho | Como é gerada |
| --- | ---: | --- |
| `pedra` | 64×64 | Tijolos 32×16 com argamassa, ruído e musgo |
| `chao` | 64×64 | Lajes 32×32 irregulares, rachaduras e veios |
| `castelo_longe/perto` | 512×190 | Silhueta com muralha, 4 torres, ameias, telhados, bandeiras, janelas e portão |
| `nuvem` | 160×80 | Círculos suaves sobrepostos |
| `lua` | 128×128 | Círculos suaves + crateras |
| `rocha` | 64×64 | Contorno irregular por ângulo, iluminação e rachaduras |
| `faisca` | 32×32 | Glow radial branco-amarelado |
| `papel` | 256×256 | Ruído suave + fibras + vinheta |

O upload é feito por `subir_textura()`, que define filtro (`GL_NEAREST` para
pixel-art, `GL_LINEAR` para elementos suaves) e modo de repetição.

### 11.3 Sprite do pássaro

`buscar_sprite()` procura o PNG em vários caminhos:

```c
"assets/sprite_sheet.png"
"../assets/sprite_sheet.png"
"../Passaro/sprite_sheet.png"
"Passaro/sprite_sheet.png"
"sprite_sheet.png"
```

Isso permite rodar tanto da raiz do projeto quanto de `build/`. O PNG é lido
com `stb_image` em RGBA e enviado para a GPU. Se não for encontrado, o jogo
mostra uma mensagem e encerra.

### 11.4 Liberação

`texturas_liberar()` chama `glDeleteTextures` para cada textura e zera a
struct. É chamada por `render_encerrar()` no fim do `main`.

---

## 12. Fonte bitmap (`fonte.c`)

A fonte é um atlas 8×8 com 95 glifos (ASCII 32..126), empacotados em uma
textura de 1024×8:

```c
#define FONTE_PASSO 9   /* 8 px do glifo + 1 px de respiro */
```

Cada glifo é uma tabela de 8 bytes em `fonte8x8.h`; o bit 0 de cada byte é a
coluna mais à esquerda. `fonte_iniciar()` expande esses bits para pixels
brancos com alpha no atlas e envia para a GPU com filtro `GL_NEAREST`.

`fonte_texto()` percorre a string, calcula UV de cada caractere e desenha um
quad por glifo. Suporta `\n`. `fonte_centro()` centraliza horizontalmente.
`fonte_texto_contorno()` desenha o mesmo texto 8 vezes deslocado (contorno) e
depois o texto principal por cima — usado em títulos e mensagens.

Limitação intencional: a fonte não tem acentos. Por isso o jogo restringe o
nome a ASCII imprimível e evita textos acentuados na interface.

---

## 13. Áudio sintetizado (`audio.c`)

Não há arquivos de som. O jogo implementa um pequeno sintetizador com:

- taxa de **22050 Hz**, mono, `Sint16`;
- **16 vozes** simultâneas (`Voz`);
- três formas de onda: quadrada, seno e ruído (xorshift);
- envelope com ataque de 4% e decaimento linear no restante;
- varredura de frequência (`f0 → f1`);
- mixagem com saturação em ±1 e volume final de 0.55.

```c
typedef struct {
    int ativa;
    Onda onda;
    float fase, f0, f1, duracao, tempo, volume;
    unsigned int semente;
} Voz;
```

`audio_tocar()` escolhe uma voz livre (ou toma a mais avançada) e configura os
parâmetros. Exemplos:

| Som | Onda | Frequência | Duração |
| --- | --- | --- | --- |
| `SOM_PULO` | quadrada | 540 → 300 | 0.09 s |
| `SOM_PARRY` | seno ×2 | 320 → 980 e 640 → 1600 | 0.22 / 0.18 s |
| `SOM_REBATE` | seno + ruído | 1200 → 520 | 0.16 s |
| `SOM_MORTE` | quadrada + ruído | 230 → 48 | 0.72 s |
| `SOM_UI` | seno | 900 → 700 | 0.05 s |
| `SOM_RECORDE` | seno ×3 | 660, 880, 1320 | até 0.30 s |

O acesso às vozes é protegido por `SDL_LockAudioDevice`. Se o dispositivo não
abrir, todas as funções degradam suavemente (sem som, sem travar). `M`
alterna o mudo; ao mutar, todas as vozes são zeradas.

---

## 14. Persistência do ranking (`arquivos.c`)

### 14.1 Formato

`ranking.txt`, uma linha por sessão:

```
Nome;Pontuacao;Tempo
Victor;650;45
```

`ultimo_jogador.txt` guarda apenas o último nome usado.

### 14.2 Gravação

```c
int arquivos_salvar_resultado(const char *nome, int pontuacao, int tempo) {
    FILE *f = fopen(ARQ_RANKING, "a");   /* append */
    if (!f) return 0;
    fprintf(f, "%s;%d;%d\n", nome, pontuacao, tempo);
    fclose(f);
    return 1;
}
```

Não há reescrita nem compactação: o arquivo só cresce. A exibição limita a 10
entradas, mas o total é mostrado na tela de ranking.

### 14.3 Leitura

`arquivos_carregar_ranking()`:

1. Abre o arquivo.
2. Aloca um vetor com capacidade 8.
3. Lê linha a linha com `fgets`.
4. Converte com `strtok` (`parse_linha`): nome, pontuação e tempo.
5. Dobra a capacidade com `realloc` quando enche.
6. Devolve a quantidade; o chamador deve `free()`.

Linhas malformadas são ignoradas silenciosamente.

### 14.4 Sanitização do nome

```c
void arquivos_sanitizar_nome(char *s) {
    /* ';' e caracteres de controle → '_' */
    /* remove espaços nas pontas */
    /* vazio → "Anonimo" */
}
```

Isso evita quebrar o formato `Nome;Pontuacao;Tempo` e nomes vazios.

### 14.5 Último jogador

`arquivos_salvar_ultimo()` grava o nome; `arquivos_carregar_ultimo()` lê com
`fscanf(f, " %20[^\n]", dest)`. O `20` é fixo e corresponde a `MAX_NOME - 1`.

### 14.6 Recorde

Em `main.c`, ao morrer:

```c
int melhor = jogo.sessao_melhor_pontos;
recarregar_ranking(&jogo);
if (jogo.n_ranking > 0 && jogo.ranking[0].pontuacao > melhor)
    melhor = jogo.ranking[0].pontuacao;
jogo.novo_recorde = (jogo.passaro.pontos > melhor && jogo.passaro.pontos > 0);
```

Ou seja, "novo recorde" significa superar o melhor da sessão **e** o topo do
ranking carregado.

---

## 15. Ordenação (`ordenacao.c`)

QuickSort recursivo com partição de Lomuto e **pivô do meio** (para evitar o
pior caso em vetores já ordenados):

```c
static int vem_antes(const Registro *a, const Registro *b) {
    if (a->pontuacao != b->pontuacao) return a->pontuacao > b->pontuacao;
    if (a->tempo != b->tempo)         return a->tempo > b->tempo;
    return strcmp(a->nome, b->nome) < 0;
}

static int particionar(Registro *v, int lo, int hi) {
    int i = lo - 1, k;
    trocar(&v[lo + (hi - lo) / 2], &v[hi]);   /* pivô do meio */
    for (k = lo; k < hi; k++)
        if (vem_antes(&v[k], &v[hi])) { i++; trocar(&v[i], &v[k]); }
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
```

Critério de ordenação:

1. maior pontuação primeiro;
2. empate → maior tempo;
3. empate → ordem alfabética do nome.

O QuickSort é executado ao carregar o ranking (`recarregar_ranking`) e também é
testado no `--selftest`.

---

## 16. Utilidades (`util.c`)

| Função | Papel |
| --- | --- |
| `sorteio(estado, n)` | inteiro em `[0, n)` |
| `sorteio_f(estado)` | float em `[0, 1)` |
| `limitar_f` / `limitar_i` | *clamp* |
| `lerp_f` | interpolação linear |
| `copiar_texto` | cópia segura que sempre termina em `'\0'` |

O RNG é **xorshift32**:

```c
x ^= x << 13;
x ^= x >> 17;
x ^= x << 5;
```

É rápido, determinístico e não depende de `rand()`. A sequência é temperada com
`tempo_total` em `jogo_iniciar()`, então cada partida é diferente.

---

## 17. Compilação e execução

### 17.1 Dependências (Linux)

```bash
sudo apt install build-essential cmake libsdl2-dev libgl1-mesa-dev
```

Fedora:

```bash
sudo dnf install gcc cmake SDL2-devel mesa-libGL-devel
```

Arch:

```bash
sudo pacman -S base-devel cmake sdl2 mesa
```

### 17.2 Build

Com CMake:

```bash
cd FlappyParry-OpenGL
cmake -S . -B build
cmake --build build
./build/flappy_parry_gl
```

Com Make:

```bash
make
./flappy_parry_gl
```

O CMake copia `assets/` para junto do executável via `POST_BUILD`.

### 17.3 Testes

```bash
# Teste de lógica sem abrir janela
./build/flappy_parry_gl --selftest
```

O `--selftest` valida o QuickSort e simula 120 s de partida com piloto
automático interno, imprimindo mortes, melhor pontuação e parries.

---

## 18. Guia de alteração

| Quero mudar... | Onde mexer |
| --- | --- |
| Dificuldade da gravidade/impulso | `GRAVIDADE` e `IMPULSO` em `src/tipos.h` |
| Tamanho da abertura das muralhas | `GAP_ALTURA` em `tipos.h` |
| Frequência das muralhas | `CANO_ESPACO` em `tipos.h` |
| Velocidade base do cenário | `CANO_VEL_BASE` e `jogo_velocidade_cenario()` |
| Duração/alcance/recarga do parry | `PARRY_*` em `tipos.h` |
| Pontuação por tempo/parry | `jogo_atualizar()` (fim) e `BONUS_PARRY` |
| Frequência/intensidade das pedras | `criar_pedra()` e o *countdown* em `atualizar_pedras()` |
| Visual do HUD | `desenhar_hud()` em `render.c` |
| Cores da cena | macros `COR_*` no topo de `render.c` |
| Textura procedural | funções `gerar_*()` em `texturas.c` |
| Novos efeitos sonoros | enum `SomJogo` + `audio_tocar()` |
| Textos dos menus | funções `render_*` em `render.c` |
| Critério do ranking | `vem_antes()` em `ordenacao.c` |
| Formato do arquivo | `arquivos.c` (gravação e `parse_linha`) |
| Novas telas/estados | enum `Tela` + `switch` em `main.c` + `render_*` |

Ao adicionar um novo arquivo `.c`, inclua-o no `CMakeLists.txt` (lista do
`add_executable`). Se usar `make`, ele é capturado automaticamente pelo
`wildcard src/*.c` do `Makefile`.

---

## 19. Pontos de atenção

Coisas que valem saber ao estudar ou evoluir o código:

1. **OpenGL legado**: o jogo usa contexto 2.1 e `glBegin/glEnd`. Funciona bem,
   mas não é compatível com *core profile* moderno. Migrar para shaders/VBOs
   seria um projeto à parte.
2. **Ranking cresce indefinidamente**: não há limite nem compactação do
   `ranking.txt`; a exibição limita a 10, mas o arquivo acumula.
3. **Sessão**: a maior pontuação da sessão é gravada apenas ao sair para o
   menu/fechar. Se o processo for morto à força (`SIGKILL`), a sessão pode não
   ser gravada; há uma rede de segurança no fim normal do `main`.
4. **Barra do parry**: representa recarga, não a duração do anel. Ao acionar,
   ela reinicia o preenchimento enquanto o anel ainda está expandindo.
5. **Partículas em coordenadas de tela**: não acompanham a câmera. Para
   efeitos rápidos não há problema; efeitos longos "ficariam para trás".
6. **Cópia rasa em `render_fim`**: `Jogo cena = *j` compartilha os ponteiros
   de canos/pedras/ranking. A cópia é usada só para leitura e para limpar a
   mensagem; não a libere.
7. **Sprite**: o retângulo de desenho usa 41 px de altura de textura (não 48),
   cortando a base do quadro. Se trocar o sprite, ajuste esses UVs.
8. **Fonte sem acentos**: mantenha textos da interface em ASCII ou amplie a
   tabela `fonte8x8.h` e o mapeamento em `fonte.c`.
9. **Falhas de alocação**: `garantir_canos()`/`garantir_pedras()` retornam sem
   avisar. Em memória muito baixa, o jogo continua sem gerar novos obstáculos.
10. **`main.c` é o dono do ranking**: `jogo_destruir()` libera canos e pedras,
    mas o `free(jogo.ranking)` é feito no `main`. Mantenha essa divisão ao
    refatorar.
11. **Não determinismo proposital**: o RNG é "temperado" em `jogo_iniciar()`
    com `tempo_total`, de modo que cada partida gera uma sequência diferente de
    canos e pedras. Testes reproduzíveis devem usar `--selftest`.
12. **Artefatos de build**: `build/`, `cmake-build-debug/` e binários estão
    dentro do projeto. Se for versionar, crie um `.gitignore`.

---

## 20. Glossário

| Termo | Significado |
| --- | --- |
| **Tile** | Unidade lógica do mundo; 24 px. |
| **Câmera (`camera_x`)** | Deslocamento horizontal do mundo; cresce com o tempo. |
| **Cano / muralha** | Par de torres com uma abertura vertical. |
| **Gap** | Abertura entre as torres. |
| **Parry** | Anel dourado de 360° que rebate pedras. |
| **Recarga (cooldown)** | Tempo até poder usar o parry de novo. |
| **Sessão** | Sequência de partidas do mesmo jogador até voltar ao menu. |
| **Recorde** | Pontuação maior que o melhor da sessão e o topo do ranking. |
| **Passo fixo** | Atualização da simulação em intervalos constantes de 1/120 s. |
| **Swap-with-last** | Remoção O(1) trocando o elemento com o último do vetor. |
| **Blending aditivo** | `GL_ONE` como fator de destino; usado para brilhos. |
| **Value noise** | Ruído interpolado usado nas texturas procedurais. |
| **Xorshift32** | Gerador pseudoaleatório rápido usado no jogo. |

---

### Resumo final

- A **lógica** está concentrada em `jogo.c` (simulação) e `tipos.h` (estado).
- O **controle** do fluxo está em `main.c` (SDL2, eventos, estados, timestep,
  sessão).
- A **apresentação** está em `render.c`, apoiada por `desenho.c`,
  `texturas.c`, `fonte.c` e `audio.c`.
- A **persistência** está em `arquivos.c` + `ordenacao.c`.

Com esse mapa, é possível localizar rapidamente qualquer comportamento do jogo:
primeiro identifique se ele é **regra** (`jogo.c`), **fluxo** (`main.c`),
**visual** (`render.c`/`desenho.c`/`texturas.c`) ou **dados**
(`arquivos.c`/`ordenacao.c`).
