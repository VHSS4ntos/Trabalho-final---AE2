# Roteiro de Apresentação — Flappy Parry (OpenGL)

> Roteiro de slides baseado em `ExplicacaoJogo.md`. Cada bloco traz o que
> **aparece no slide**, o que **dizer** e uma **dica visual**.
>
> **Duração alvo:** 20–25 min de fala + 5 min de perguntas.
> **Versão curta (15 min):** pule os slides marcados com _(opcional)_.
> **Público:** colegas de turma/professor com base em C e noções de jogos.

---

## Antes de começar — checklist

- [ ] Build funcionando: `cmake -S . -B build && cmake --build build`
- [ ] `./build/flappy_parry_gl` abre e o pássaro responde ao ESPAÇO e ao F
- [ ] Capturas de tela de reserva (menu, jogo, parry ativo, fim, ranking), feitas fora do jogo
- [ ] Cronômetro/controle de tempo: 1 slide ≈ 40–60 s
- [ ] Plano B: se a janela falhar, use as imagens capturadas previamente

### Comandos úteis durante a demo

```bash
# Teste de lógica sem abrir janela (bom para provar robustez)
./build/flappy_parry_gl --selftest
```

---

## Mapa dos slides

| # | Slide | Tempo | Bloco |
|---:|---|---:|---|
| 1 | Capa | 15 s | Abertura |
| 2 | O problema: um Flappy Bird medieval | 45 s | Abertura |
| 3 | A mecânica que muda tudo: o parry | 60 s | Abertura |
| 4 | Demo | 60 s | Abertura |
| 5 | Stack e restrições | 45 s | Arquitetura |
| 6 | Arquitetura em camadas | 75 s | Arquitetura |
| 7 | O estado central: `struct Jogo` | 60 s | Arquitetura |
| 8 | Mapa de arquivos _(opcional)_ | 45 s | Arquitetura |
| 9 | Modelo de coordenadas | 60 s | Núcleo |
| 10 | Loop principal e timestep fixo | 75 s | Núcleo |
| 11 | Máquina de estados das telas | 60 s | Núcleo |
| 12 | Sessão: uma linha por jogador | 60 s | Núcleo |
| 13 | Física do pássaro | 60 s | Núcleo |
| 14 | Muralhas: geração e reciclagem | 60 s | Mecânicas |
| 15 | Pedras: mira e dificuldade progressiva | 75 s | Mecânicas |
| 16 | Parry circular: 360° em 0,35 s | 90 s | Mecânicas |
| 17 | Colisões: três testes, três mortes | 60 s | Mecânicas |
| 18 | Pontuação e feedback | 45 s | Mecânicas |
| 19 | Pipeline de renderização | 75 s | Gráficos |
| 20 | Texturas procedurais | 60 s | Gráficos |
| 21 | Fonte bitmap 8×8 | 45 s | Gráficos |
| 22 | Áudio sintetizado _(opcional)_ | 45 s | Gráficos |
| 23 | Ranking: arquivo + QuickSort | 60 s | Dados |
| 24 | Ferramentas: CLI, selftest, screenshots | 45 s | Dados |
| 25 | Build e dependências _(opcional)_ | 30 s | Dados |
| 26 | Onde alterar cada coisa | 45 s | Fechamento |
| 27 | Limitações e próximos passos | 60 s | Fechamento |
| 28 | O que o projeto demonstra | 45 s | Fechamento |
| 29 | Perguntas | — | Fechamento |

---

# Bloco 1 — Abertura

## Slide 1 — Capa

**No slide**

```
FLAPPY PARRY
Um Flappy Bird medieval em C99 + SDL2 + OpenGL

[Nome] · [Disciplina/Evento] · [Data]
```

**Fala**

> “Boa tarde. Vou apresentar o Flappy Parry, um jogo feito em C99 com SDL2 e
> OpenGL. A ideia é simples de explicar e difícil de jogar: é um Flappy Bird em
> que você também precisa rebater pedras de catapulta com um parry circular.
> Vou mostrar como o projeto está organizado, como as mecânicas funcionam e
> onde cada coisa vive no código.”

**Dica visual:** screenshot do menu ao fundo, escurecido.

---

## Slide 2 — O problema: um Flappy Bird medieval

**No slide**

```
A receita

Voar        ESPAÇO / W / ↑        impulso para cima
Gravidade   puxa sempre para baixo
Muralhas    pares de torres com abertura
Pedras      chegam pela direita, inclusive na diagonal
Parry       F → anel dourado de 360°
Pontos      10 × segundos + 50 × parries
```

**Fala**

> “A base é conhecida: o pássaro sobe com um impulso e cai com gravidade
> constante. O que muda é a camada de ameaça. Além das muralhas, pedras de
> catapulta entram pela direita — algumas em linha reta, outras mirando perto
> do jogador. Sem o parry, o jogo seria só desviar. Com o parry, ele vira um
> jogo de tempo: você precisa escolher entre passar pela abertura ou gastar o
> parry para ganhar 50 pontos.”

**Dica visual:** diagrama simples de uma muralha com gap, uma pedra e o anel.

---

## Slide 3 — A mecânica que muda tudo: o parry

**No slide**

```
PARRY CIRCULAR
  tecla F
  anel de 360°, raio 0,85 → 3,60 tiles
  dura 0,35 s
  recarrega em 1,05 s
  rebate a pedra: inverte a velocidade e soma +50

Risco x recompensa:
  usar cedo  → pedra longe, não rebate
  usar tarde → pedra já colidiu
```

**Fala**

> “O parry é a assinatura do projeto. Ele não é um escudo: é um anel que se
> expande por 360 graus e só rebate o que estiver dentro do raio naquele
> instante. Isso cria uma janela de tempo. Se você aperta cedo, a pedra ainda
> está longe; se aperta tarde, já morreu. E como a recarga é de mais de um
> segundo, cada uso é uma decisão.”

**Dica visual:** três quadros do anel: pequeno, médio, máximo — ou o GIF
`Passaro/parry.gif` como referência.

---

## Slide 4 — Demo

**No slide**

```
[DEMO AO VIVO — 60 s]
ou screenshot da partida
```

**Fala**

> “Antes de entrar no código, deixa eu mostrar o jogo rodando. Reparem em três
> coisas: a rolagem do cenário, o anel quando aperto F e o HUD no topo com
> pontos, tempo e parries.”

**Roteiro da demo (se ao vivo):**
1. Abrir o jogo, mostrar o menu e as 4 opções.
2. Jogar ~20 s: passar por 2–3 muralhas.
3. Forçar um parry visível (pedra chegando).
4. Morrer de propósito para mostrar a tela de fim.
5. Voltar ao menu e abrir o ranking.

**Dica visual:** se a demo falhar, use os screenshots e siga para o slide 5 sem
pausa.

---

# Bloco 2 — Arquitetura

## Slide 5 — Stack e restrições

**No slide**

```
C99
SDL2      janela, eventos, áudio, relógio
OpenGL 2.1 (legado, glBegin/glEnd)
stb_image  leitura do PNG do pássaro
CMake / Make

Sem engine. Sem shaders. Sem assets de cenário.
```

**Fala**

> “O projeto é C99 puro com SDL2 para janela, entrada, áudio e tempo, e OpenGL
> 2.1 para desenhar. É OpenGL legado, de modo imediato — `glBegin`/`glEnd` —
> então não há shaders nem VBOs. Isso é uma escolha consciente: o foco é a
> lógica do jogo, não o pipeline gráfico moderno. A única imagem externa é o
> sprite do pássaro; todo o resto do cenário é gerado em memória.”

**Dica visual:** logos pequenos de C, SDL2, OpenGL.

---

## Slide 6 — Arquitetura em camadas

**No slide**

```
            main.c
   janela · eventos · loop · estados · sessão
        /          |            \
   jogo.c     render.c      arquivos.c
 simulação   desenho        ranking
 sem GL      com GL         + ordenacao.c
      \          /
   util.c   desenho.c · texturas.c · fonte.c · audio.c
```

**Fala**

> “A regra de ouro do projeto é esta: `jogo.c` não conhece OpenGL nem SDL. Ele
> recebe um `Jogo*` e um `dt`, atualiza o estado e pronto. Quem desenha é
> `render.c`; quem controla o fluxo é `main.c`; quem persiste é `arquivos.c`.
> Essa separação é o que permite rodar a simulação sem janela no `--selftest`.
> Se amanhã eu quisesse trocar OpenGL por outra API, só `render.c` mudaria.”

**Dica visual:** destacar com cor o bloco `jogo.c` e a frase “sem OpenGL”.

---

## Slide 7 — O estado central: `struct Jogo`

**No slide**

```c
typedef struct {
    Passaro passaro;

    Cano  *canos;   int n_canos,  cap_canos;
    Pedra *pedras;  int n_pedras, cap_pedras;

    Particula particulas[MAX_PARTICULAS];  /* 360 fixas */
    Registro *ranking; int n_ranking;

    float camera_x, tempo, tempo_total;
    float shake, flash_tela;
    int   sessao_ativa, sessao_melhor_pontos;
    unsigned int rng;
} Jogo;
```

**Fala**

> “Todo o estado de uma partida vive numa única struct. Isso simplifica muito:
> reiniciar é resetar campos, e o render só precisa de um ponteiro. Reparem em
> duas escolhas. Primeiro, canos e pedras são vetores dinâmicos com `realloc`;
> partículas são um vetor fixo de 360, porque são muitas e de vida curta.
> Segundo, existem dois tempos: `tempo` é o da partida e para quando você morre;
> `tempo_total` é o relógio global, que continua girando no menu e na pausa para
> animar as coisas.”

**Dica visual:** destacar `jogo.c` não aparece aqui — é `tipos.h`.

---

## Slide 8 — Mapa de arquivos _(opcional)_

**No slide**

```
~3.800 linhas de código (3.321 só nos .c)

main.c      793   fluxo, estados, sessão, CLI
render.c   1003   cena, HUD, menus, telas
jogo.c      468   física, canos, pedras, parry
texturas.c  434   arte procedural
audio.c     171   sintetizador
desenho.c   154   primitivas 2D
fonte.c     124   atlas 8×8
arquivos.c   95   ranking
util.c       42   RNG, clamp
ordenacao.c  37   QuickSort
```

**Fala**

> “Só para dar noção de tamanho: o projeto tem cerca de 3.900 linhas. O maior
> arquivo é `render.c`, com mil linhas, porque concentra cena, HUD e todas as
> telas. A simulação em si, `jogo.c`, tem menos de 500 — o que mostra que a
> parte de regra é enxuta e a parte visual é que dá trabalho.”

**Dica visual:** tabela simples; se o tempo estiver curto, pule.

---

# Bloco 3 — Núcleo

## Slide 9 — Modelo de coordenadas

**No slide**

```
TILE = 24 px
COLS = ROWS = 32        → mundo de 768 × 768 px
HUD_H = 84 px           → tela lógica 768 × 852

X do mundo em tiles, câmera avança:
    tela_x = (mundo_x - camera_x) * TILE
Y cresce para baixo (igual à tela):
    tela_y = HUD_H + mundo_y * TILE

Pássaro fixo em PASSARO_X = 8 tiles.
Quem se move é o mundo.
```

**Fala**

> “O mundo é lógico e independente da resolução. A unidade é o tile de 24
> pixels, e o mapa tem 32 por 32. O pássaro não se move no eixo X: ele fica
> sempre na coluna 8; o que avança é a câmera. E o Y cresce para baixo, porque
> a projeção é montada com `glOrtho` invertido — isso faz o código de colisão
> ficar igual à intuição de tela. Em tela cheia panorâmica, o jogo não coloca
> barras pretas: ele alarga o mundo e passa a gerar obstáculos mais à direita,
> fora da borda real.”

**Dica visual:** um grid 32×32 com o pássaro na coluna 8 e a câmera seta.

---

## Slide 10 — Loop principal e timestep fixo

**No slide**

```c
dt = (agora - anterior) / frequencia;
if (dt > 0.10f) dt = 0.10f;

acumulador += dt;
while (acumulador >= 1.0f/120.0f && passos < 12) {
    jogo_atualizar(&jogo, 1.0f/120.0f);
    acumulador -= 1.0f/120.0f;
    passos++;
}
```

```
simulação: 120 Hz fixo
render:    taxa do monitor
limite de 12 passos: evita "espiral da morte"
```

**Fala**

> “A simulação roda em passos fixos de 1/120 de segundo, independente do FPS.
> Isso é o que mantém a física estável e reproduzível: em 60 ou 144 Hz, o
> pássaro cai igual. O padrão é acumulador: o tempo real entra, e enquanto
> houver pelo menos um passo de 1/120, a simulação avança. O limite de 12
> passos por quadro evita a espiral da morte — se a máquina travar, o jogo
> descarta tempo em vez de tentar recuperar tudo de uma vez.”

**Dica visual:** diagrama de acumulador enchendo e consumindo passos.

---

## Slide 11 — Máquina de estados das telas

**No slide**

```
TELA_MENU ──► TELA_NOME ──► TELA_JOGO ──► TELA_FIM
    │                           │  ▲          │
    │                           ▼  │          │
    │                        TELA_PAUSA       │
    ▼                           │             ▼
TELA_RANKING / TELA_AJUDA ◄─────┴──────── TELA_MENU
```

**Fala**

> “A interface é uma máquina de estados simples com sete telas. O `switch`
> principal fica no tratamento de eventos de teclado. O detalhe interessante é
> a tela de fim: ENTER reinicia a mesma sessão, então várias partidas seguidas
> contam como uma só para o ranking. ESC finaliza a sessão e volta ao menu.
> Também existem teclas globais: F11 para tela cheia e M para mudo.”

**Dica visual:** setas coloridas; destacar o laço JOGO → FIM → JOGO.

---

## Slide 12 — Sessão: uma linha por jogador

**No slide**

```
sessao_iniciar()            zera o melhor da sessão
sessao_registrar_partida()  guarda o maior pontos/tempo (sem disco)
sessao_finalizar()          grava 1 linha no ranking

ENTER na tela de fim → reinicia a MESMA sessão
voltar ao menu / sair / fechar a janela → finaliza e grava
```

**Fala**

> “Esse é um dos detalhes que mais gosto no projeto. Se o ranking gravasse a
> cada morte, quem jogasse dez partidas seguidas apareceria dez vezes. Então
> existe o conceito de sessão: você digita o nome uma vez, joga quantas vezes
> quiser, e só a sua melhor partida é gravada — e só quando você volta ao menu
> ou fecha o jogo. Tem até uma rede de segurança no fim do `main` para gravar
> se o programa terminar normalmente.”

**Dica visual:** três partidas (120, 340, 210 pontos) → uma linha “340”.

---

## Slide 13 — Física do pássaro

**No slide**

```c
p->vy += GRAVIDADE * dt;          /* 94.64 tiles/s²   */
if (p->vy > VEL_MAX_QUEDA)        /* 29.9 tiles/s     */
    p->vy = VEL_MAX_QUEDA;
p->y += p->vy * dt;

/* impulso */
p->vy = IMPULSO;                  /* -26.21 tiles/s   */

/* inclinação visual */
alvo = p->vy * 2.1f;
tilt += (alvo - tilt) * (dt * 14.0f);
tilt = clamp(tilt, -24°, +64°);
```

**Fala**

> “A física é Euler semi-implícito: primeiro atualiza a velocidade, depois a
> posição. A gravidade é 94,64 tiles por segundo ao quadrado e o impulso é
> menos 26,21 — números escolhidos para o pássaro subir cerca de dois tiles e
> cair com controle. A velocidade de queda tem teto para o jogo não virar
> queda livre. E tem um detalhe puramente cosmético: o `tilt`. Ele é
> proporcional à velocidade vertical, com suavização, e limitado entre menos 24
> e mais 64 graus. É por isso que o pássaro mergulha como um avião — não é bug,
> é uma decisão visual que dá sensação de peso.”

**Dica visual:** gráfico de `vy` no tempo, com pulo e queda.

> **Nota para perguntas:** se alguém reclamar do mergulho, a resposta é que
> basta trocar o fator `2.1` e os limites em `jogo.c`; nada disso afeta a
> colisão.

---

# Bloco 4 — Mecânicas

## Slide 14 — Muralhas: geração e reciclagem

**No slide**

```
camera_x += velocidade * dt         7,80 → 14,30 tiles/s

while (prox_cano_x < camera_x + colunas_visiveis() + 3)
    criar_cano();
    prox_cano_x += CANO_ESPACO;     /* 14,5 */

gap_y     = 4 + sorteio(12)         → topo entre 4 e 16
gap_altura = 11
largura    = 4
variante   = sorteio(3)             → cor/desenho

saída pela esquerda → swap-with-last (O(1))
```

**Fala**

> “As muralhas nascem fora da tela, à direita, e o cenário acelera com o tempo,
> de 7,8 até 14,3 tiles por segundo. A abertura é sorteada entre as linhas 4 e
> 16, com 11 tiles de altura — uma faixa generosa no começo, mas que exige
> precisão quando a velocidade sobe. Quando uma muralha sai pela esquerda, ela
> é removida com swap-with-last: copia a última por cima e decrementa o
> contador. Isso é O(1) e evita deslocar o vetor inteiro a cada remoção.”

**Dica visual:** animação de três muralhas passando; destacar o gap.

---

## Slide 15 — Pedras: mira e dificuldade progressiva

**No slide**

```
intervalo = 2,0/1,3 - tempo*0,012      (mínimo 0,85/1,3)
nasce à direita da tela visível

alvo = pássaro ± 1 tile em X, ± 1,5 em Y
ângulo = atan2(alvo_y - y, alvo_x - x)
velocidade = 8,32 + tempo*0,059 + rand*1,82   (máx 14,95)
garante vx <= -1,3  → sempre vem pela frente
```

**Fala**

> “As pedras são o que diferencia o jogo. Elas não vêm só na horizontal: cada
> uma calcula um alvo perto do pássaro e usa `atan2` para mirar. A velocidade
> cresce com o tempo de partida, e o intervalo entre pedras diminui — então a
> dificuldade não é fixa, ela escala. Tem uma garantia importante: o componente
> horizontal é forçado a ser menor ou igual a menos 1,3, para nenhuma pedra
> ficar parada ou andar para trás e quebrar a lógica de colisão.”

**Dica visual:** vetores de velocidade saindo da pedra em direção ao pássaro.

---

## Slide 16 — Parry circular: 360° em 0,35 s

**No slide**

```
inativo → ativo (0,35 s) → recarga (1,05 s)

prog = 1 - t_restante/duração
prog = 1 - (1 - prog)³            ease-out cúbico
raio = 0,85 + (3,60 - 0,85) * prog

colisão:
d = dist(pedra, pássaro)
se d <= raio*(1 + 0,10) + raio_pedra:
    pedra rebatida, vx/vy *= -0,75, +50 pontos
```

**Fala**

> “O parry é uma máquina de três estados. Quando você aperta F, o anel começa
> em 0,85 tile e cresce até 3,6 em 0,35 segundo, com desaceleração no final —
> esse `ease-out` faz o anel parecer que ‘estala’ e desacelera. A colisão é
> circular e soma o raio da pedra mais 10% de folga, então o anel rebate
> pedras que só encostam na borda. Depois de rebatida, a pedra inverte a
> velocidade com 75% do módulo, gira mais rápido e vira uma animação de meio
> segundo — ela não colide mais.”

**Dica visual:** três frames do anel + círculo de colisão pontilhado.

---

## Slide 17 — Colisões: três testes, três mortes

**No slide**

```
1) CHÃO      y + meia_altura >= CHAO_Y
             "Voce caiu nas pedras do castelo!"

2) MURALHA   AABB
             meia_larg = 0,60 * escala
             meia_alt  = 0,55 * escala

3) PEDRA     círculo × círculo
             d² <= (raio_pedra + 0,52*escala)²

morrer(): vivo = 0, causa, shake, partículas, som
          morte_timer = 1,05 s antes da tela de fim
```

**Fala**

> “São três testes de colisão, cada um com a forma que faz sentido. Chão é uma
> comparação de borda. Muralha é AABB — caixa contra caixa — com hitbox menor
> que o visual, o que perdoa o jogador. Pedra é círculo contra círculo, porque
> a pedra gira e um AABB ficaria injusto. Todos convergem para `morrer()`, que
> centraliza o fim: marca o pássaro como morto, guarda a causa, liga o tremor,
> solta partículas e toca o som. O `morte_timer` de 1,05 segundo segura a
> transição para a tela de fim, então você vê o impacto antes do menu.”

**Dica visual:** três mini-diagramas: borda, retângulo e dois círculos.

---

## Slide 18 — Pontuação e feedback

**No slide**

```
pontos = tempo_s * 10 + parries * 50

tempo só conta enquanto iniciado && vivo

feedback:
  parry   → flash dourado + shake + mensagem + som
  rebate  → +50, partículas, rotação acelerada
  morte   → shake, partículas, som descendente
  recorde → som de arpejo (660, 880, 1320 Hz)
```

**Fala**

> “A pontuação é deliberadamente simples: dez pontos por segundo e cinquenta por
> pedra rebatida. Isso significa que sobreviver vale mais que arriscar parry no
> começo, mas o parry vira a diferença no fim. E cada evento tem feedback em
> três canais ao mesmo tempo: visual, sonoro e textual. É o que faz o jogo
> parecer responsivo mesmo sendo 2D e simples.”

**Dica visual:** HUD ampliado com pontos/tempo/parries.

---

# Bloco 5 — Gráficos e áudio

## Slide 19 — Pipeline de renderização

**No slide**

```
render_iniciar_quadro(dw, dh)
  escala = dh / 852
  tela larga  → alarga a projeção
  tela estreita → letterbox
  glOrtho(0, largura, 852, 0, -1, 1)

render_jogo():
  fundo → tochas → muralhas → chão → sombra
  → pedras → parry → pássaro → partículas
  → HUD → mensagem → "pronto" → flash

shake afeta a cena, NÃO o HUD.
```

**Fala**

> “O render é em camadas, na ordem que resolve sobreposição. O fundo tem céu,
> estrelas, lua, nuvens e castelos em parallax. Depois vêm as muralhas, o chão,
> a sombra, as pedras, o parry, o pássaro e as partículas. O HUD é desenhado
> por último, fora da matriz de tremor — então a tela pode tremer sem o placar
> tremer junto. Em telas panorâmicas, a projeção é alargada em vez de
> letterbox; em telas mais estreitas que 768:852, aí sim entra letterbox
> centralizado.”

**Dica visual:** lista de camadas empilhadas, tipo “onion skin”.

---

## Slide 20 — Texturas procedurais

**No slide**

```
Nenhuma imagem de cenário. Tudo gerado em memória:

pedra      64×64    tijolos + argamassa + musgo
chao       64×64    lajes irregulares + rachaduras
castelo   512×190   silhueta com torres e bandeiras
nuvem     160×80    círculos suaves
lua       128×128   círculos + crateras
rocha      64×64    contorno por ângulo
faisca     32×32    glow radial
papel     256×256   ruído + fibras + vinheta

base: hash2() determinístico + value noise (3t² - 2t³)
```

**Fala**

> “Todo o cenário é procedural. Não existe PNG de castelo, de pedra ou de lua.
> A base é um ruído determinístico: um hash de coordenadas gera valores
> estáveis, e uma interpolação suave transforma isso em manchas orgânicas.
> Com esse ruído, o código desenha tijolos, lajes, crateras, nuvens e até o
> papel do menu. A vantagem é que o projeto não depende de assets e o visual
> fica coerente; a desvantagem é que ajustar a arte significa mexer em código,
> não em um editor de imagem.”

**Dica visual:** mostrar `pedra`, `papel` e `castelo` lado a lado.

---

## Slide 21 — Fonte bitmap 8×8

**No slide**

```
95 glifos ASCII (32..126)
atlas 1024×8, passo de 9 px
cada glifo = 8 bytes em fonte8x8.h
bit 0 = coluna mais à esquerda

fonte_texto()      desenha um quad por caractere
fonte_centro()     centraliza
fonte_texto_contorno()  contorno + texto por cima

Limitação intencional: sem acentos.
```

**Fala**

> “A fonte também é feita em casa. São 95 glifos ASCII guardados como 8 bytes
> cada, um atlas de 1024 por 8 pixels, e cada caractere é desenhado como um
> quad. Isso dá controle total e nenhuma dependência de fonte do sistema. A
> limitação é intencional: não tem acento. Por isso o nome do jogador é
> restrito a ASCII imprimível e a interface evita palavras acentuadas. Se
> quisesse acentos, bastaria ampliar a tabela e o mapeamento.”

**Dica visual:** zoom no atlas, mostrando os glifos.

---

## Slide 22 — Áudio sintetizado _(opcional)_

**No slide**

```
Sem arquivos de som.

22050 Hz · mono · Sint16 · 16 vozes
ondas: quadrada, seno, ruído (xorshift)
envelope: ataque 4% + decaimento linear
varredura de frequência f0 → f1

pulo     540 → 300 Hz     0,09 s
parry    320 → 980 Hz     0,22 s
morte    230 → 48 Hz      0,72 s
recorde  660 / 880 / 1320 Hz
```

**Fala**

> “O áudio segue a mesma filosofia: nada de arquivos. Um sintetizador pequeno
> com 16 vozes gera os efeitos em tempo real. Cada som é uma forma de onda com
> envelope e varredura de frequência. O pulo é uma quadrada descendo; o parry
> é seno subindo; a morte é quadrada com ruído caindo. Se o dispositivo de
> áudio não abrir, o jogo continua sem som — não trava.”

**Dica visual:** forma de onda desenhada para pulo e morte.

---

# Bloco 6 — Dados e ferramentas

## Slide 23 — Ranking: arquivo + QuickSort

**No slide**

```
ranking.txt  (append, uma linha por sessão)
    Nome;Pontuacao;Tempo
    Victor;650;45

leitura: fgets → strtok → realloc (cap. dobra)
nome: ';' e controle → '_'; vazio → "Anonimo"

QuickSort recursivo, pivô do meio:
    1. maior pontuação
    2. empate → maior tempo
    3. empate → nome alfabético

exibe top 10; arquivo cresce sem compactação.
```

**Fala**

> “O ranking é texto puro, uma linha por sessão, no formato nome, ponto e
> vírgula, pontuação, tempo. A gravação é append: o arquivo só cresce. Na
> leitura, o vetor começa com capacidade 8 e dobra com `realloc`. A ordenação é
> QuickSort recursivo com partição de Lomuto e pivô do meio — o pivô do meio
> evita o pior caso em vetores já ordenados, que é justamente o que acontece
> quando você carrega um ranking que já está em ordem. E o nome é sanitizado
> para não quebrar o formato: ponto e vírgula vira underscore, nome vazio vira
> ‘Anonimo’.”

**Dica visual:** arquivo de texto à esquerda, tabela ordenada à direita.

---

## Slide 24 — Ferramentas: CLI e selftest

**No slide**

```
--selftest                     QuickSort + 120 s de simulação sem janela
--tela-cheia / --fullscreen    abre em fullscreen
```

**Fala**

> “O `main` tem um modo de automação que foi essencial para desenvolver e
> testar. Com `--selftest`, o jogo roda 120 segundos de simulação e o QuickSort
> sem abrir janela — serve para CI e para provar que a lógica não depende de
> gráficos. É rápido e determinístico o suficiente para validar qualquer
> mudança sem tocar no áudio nem no OpenGL.”

**Dica visual:** terminal rodando `./build/flappy_parry_gl --selftest` e o resumo da saída.

---

## Slide 25 — Build e dependências _(opcional)_

**No slide**

```
sudo apt install build-essential cmake libsdl2-dev libgl1-mesa-dev

cmake -S . -B build
cmake --build build
./build/flappy_parry_gl

# ou
make && ./flappy_parry_gl
```

**Fala**

> “O build é padrão: CMake ou Make. As dependências são compilador C, CMake,
> SDL2 e Mesa/OpenGL. O CMake copia a pasta `assets` para junto do executável
> no pós-build, então o sprite é encontrado tanto rodando da raiz quanto de
> dentro de `build`.”

**Dica visual:** terminal.

---

# Bloco 7 — Fechamento

## Slide 26 — Onde alterar cada coisa

**No slide**

| Quero mudar… | Onde |
|---|---|
| Gravidade / impulso | `GRAVIDADE`, `IMPULSO` em `tipos.h` |
| Abertura das muralhas | `GAP_ALTURA` |
| Frequência das muralhas | `CANO_ESPACO` |
| Velocidade do cenário | `CANO_VEL_BASE` + `jogo_velocidade_cenario()` |
| Parry (duração/raio/recarga) | `PARRY_*` |
| Pontuação | fim de `jogo_atualizar()` + `BONUS_PARRY` |
| Pedras | `criar_pedra()` + countdown |
| Cores da cena | macros `COR_*` em `render.c` |
| Texturas | funções `gerar_*()` |
| Critério do ranking | `vem_antes()` |

**Fala**

> “Uma coisa que eu tentei deixar clara no código é onde mexer. Quase todo o
> balanceamento está em `tipos.h`: gravidade, impulso, gap, parry, bônus. Se
> você quer mudar o jogo, começa por lá. O visual está em `render.c` e
> `texturas.c`; a regra do ranking está em uma função só, `vem_antes()`. Isso
> evita o clássico ‘caçar número mágico no meio de mil linhas’.”

**Dica visual:** tabela grande, legível.

---

## Slide 27 — Limitações e próximos passos

**No slide**

```
Hoje:
  OpenGL 2.1 legado (glBegin/glEnd)
  ranking.txt cresce sem compactação
  partículas em coordenadas de tela
  fonte sem acentos
  falha de alocação é silenciosa

Próximos passos:
  shaders/VBOs (core profile)
  compactar/limitar o ranking
  partículas em coordenadas de mundo
  atlas com acentos
  logging de falha de memória
```

**Fala**

> “Nenhum projeto está pronto, então vale ser honesto sobre as limitações. A
> maior é o OpenGL legado: funciona, mas migrar para shaders e VBOs seria um
> projeto à parte. O ranking cresce para sempre — a tela mostra dez, mas o
> arquivo acumula. As partículas usam coordenadas de tela, então não acompanham
> a câmera; para efeitos rápidos é imperceptível, mas é uma escolha. E a fonte
> não tem acentos, o que limita os textos. São pontos claros para uma próxima
> versão.”

**Dica visual:** duas colunas: “Hoje” e “Próximo”.

---

## Slide 28 — O que o projeto demonstra

**No slide**

```
✔ simulação separada da apresentação
✔ timestep fixo e reproduzível
✔ vetores dinâmicos com realloc
✔ colisões adequadas a cada forma
✔ persistência + ordenação próprias
✔ assets gerados em código
✔ modo de teste sem janela
```

**Fala**

> “Fechando: o Flappy Parry é um projeto pequeno, mas ele toca em pontos que
> aparecem em jogos de verdade. Separação entre regra e apresentação. Loop com
> passo fixo. Alocação dinâmica. Colisão com a forma certa. Persistência e
> ordenação. E ferramentas de teste que rodam sem interface. Se eu tivesse que
> resumir em uma frase: é um jogo simples com decisões de engenharia adultas.”

**Dica visual:** checklist verde.

---

## Slide 29 — Perguntas

**No slide**

```
Perguntas?

Obrigado.
[repositório / contato]
```

**Fala**

> “Obrigado. Estou à disposição para perguntas — principalmente sobre o parry,
> o timestep ou a parte de renderização.”

---

# Anexo — Perguntas prováveis e respostas curtas

**“Por que o pássaro inclina como um avião?”**
> É cosmético. Em `jogo.c`, `alvo = vy * 2.1`, suavizado com `dt * 14` e
> limitado entre −24° e +64°. Não afeta colisão. Para deixar estático, zere
> `p->tilt`; para suavizar, reduza o fator e os limites.

**“Por que 120 Hz e não 60?”**
> O passo fixo de 1/120 dá mais estabilidade em velocidades altas e mantém o
> comportamento igual em monitores de 60, 120 ou 144 Hz. O render continua na
> taxa do monitor.

**“Por que não usar uma engine?”**
> O objetivo era demonstrar o código e as decisões. Uma engine esconderia
> justamente o loop, a colisão, o timestep e o render, que são o conteúdo da
> apresentação.

**“Como o ranking não duplica o mesmo jogador?”**
> Pela sessão. Você joga várias partidas, mas só a melhor é registrada, e só
> quando volta ao menu ou fecha o jogo.

**“O que acontece se a pedra for rebatida?”**
> Ela muda para `PEDRA_REBATIDA`, inverte `vx/vy` com 75% do módulo, acelera a
> rotação e vira animação por 0,5 s. Ela deixa de colidir e não conta de novo.

**“O jogo funciona em tela cheia?”**
> Sim. F11 ou Alt+Enter. Em telas panorâmicas o mundo é alargado e os
> obstáculos nascem fora da borda visível real, evitando “pop-in”.

**“Como testar sem jogar?”**
> `--selftest` roda o QuickSort e 120 s de simulação sem janela, imprimindo mortes, pontuação e parries.

---

# Anexo — Versão de 15 minutos

Se o tempo apertar, mantenha apenas:

1, 2, 3, 4 → 5, 6, 7 → 9, 10, 13 → 14, 15, 16, 17 → 19, 20 → 23, 24 → 27, 28

Corte: 8, 11, 12, 18, 21, 22, 25, 26. A fala de cada slide restante pode ser
reduzida à primeira e à última frase.
