# Flappy Parry — Edição OpenGL

Uma releitura medieval do clássico "Flappy" feita em **C99 + SDL2 + OpenGL**. Você é um pássaro-cavaleiro de elmo e escudo dourados que cruza muralhas de pedra enquanto rebate pedras de catapulta com um **parry circular de 360°**.

O jogo nasceu do projeto de console `Projeto Final/` (mesma física, canos, pedras, pontuação, ranking, QuickSort e persistência), mas todo o desenho é feito com primitivas OpenGL e texturas geradas em tempo de execução.

---

## Como compilar

### Requisitos

- GCC ou Clang com suporte a C99
- SDL2 (`libsdl2-dev`)
- OpenGL (`libgl1-mesa-dev` / `mesa-libGL-devel`)
- CMake 3.16+ **ou** apenas `make`

Debian / Ubuntu / Mint:

```
sudo apt install build-essential cmake libsdl2-dev libgl1-mesa-dev
```

Fedora:

```
sudo dnf install gcc cmake SDL2-devel mesa-libGL-devel
```

Arch:

```
sudo pacman -S base-devel cmake sdl2 mesa
```

### Com CMake

```
cmake -S . -B build
cmake --build build
./build/flappy_parry_gl
```

### Com Make

```
make
./flappy_parry_gl
```

O sprite do jogador (`assets/sprite_sheet.png`) é copiado para junto do executável pelo CMake. Também é possível rodar a partir da raiz do projeto, pois o jogo procura o arquivo em `assets/` e em `../Passaro/`.

---

## Controles

| Tecla | Ação |
| --- | --- |
| `ESPAÇO` / `W` / `↑` | Bater asas (voar) |
| `F` | Parry circular de 360° |
| `P` / `ESC` | Pausar / continuar |
| `Q` (na pausa) | Voltar ao menu |
| `M` | Liga / desliga o som |
| `F11` / `ALT+ENTER` | Tela cheia |
| `ENTER` | Confirmar / nova partida |
| `ESC` | Voltar |

No menu, use as setas ou `W`/`S` para escolher e `ENTER` para confirmar. Teclas `1` a `4` também selecionam uma opção diretamente. O nome aceita até 20 caracteres ASCII imprimíveis (a fonte bitmap não tem acentos). A tela cheia fica disponível a qualquer momento por `F11` / `ALT+ENTER`.

---

## Como jogar

- Atravesse as aberturas dos **pilares** sem encostar na pedra.
- Não é necessário “andar” para frente, a rolagem horizontal faz esse trabalho.
- **Pedras de catapulta** chegam sempre pela frente, pela direita, mas em alturas e ângulos variados retas ou em diagonal.
- O **parry** cria um anel dourado compacto que se expande em todas as direções por **0,35 s**. Tudo o que crusar com o anel é rebatido, inclusive pedras por cima, por baixo ou por trás.
- O parry tem recarga curta (cerca de 1 segundo), então ele volta rápido e pode ser usado várias vezes na mesma partida.
- Bater no chão, numa muralha ou levar uma pedrada encerra a partida.

### Interface proporcional e tela cheia

A janela abre ajustada à área útil do monitor e mantém a proporção 768:852 ao ser redimensionada. Todo o HUD, menus e painéis escalam junto com a cena, sem distorção.

Em tela cheia (`F11` ou `ALT+ENTER`), a imagem ocupa o monitor inteiro: a altura lógica continua 852, mas a largura visível se expande para preencher telas panorâmicas. O cenário, o chão, a HUD e os menus acompanham essa largura, então **não sobram barras pretas** nas laterais. A geração de muralhas e pedras também passa a considerar a largura real da tela, evitando que obstáculos apareçam de repente dentro do campo de visão. Em janelas mais estreitas que o formato original, o jogo usa letterbox para não cortar a HUD.

### Pontuação

- **10 pontos** por segundo sobrevivido.
- **+50 pontos** por pedra rebatida com o parry.
- O ranking guarda as melhores pontuações em `ranking.txt` (formato `Nome;Pontuacao;Tempo`) e é ordenado com QuickSort.
- Cada **sessão** (partidas seguidas do mesmo jogador até voltar ao menu ou fechar o jogo) grava **uma única entrada**: a maior pontuação alcançada durante toda a sessão. `ENTER` na tela de fim reinicia a mesma sessão; `ESC`/menu encerra e salva.

---

## Estrutura do projeto

```
FlappyParry-OpenGL/
├── assets/sprite_sheet.png   # sprite do pássaro-cavaleiro
├── src/
│   ├── main.c                # SDL2, janela, loop, máquina de estados
│   ├── jogo.c/.h             # física, muralhas, pedras, parry, colisões
│   ├── demo.c/.h             # piloto especialista (modo demonstração)
│   ├── render.c/.h           # cena, HUD, menu, ranking, telas
│   ├── texturas.c/.h         # texturas procedurais + carga do sprite
│   ├── desenho.c/.h          # primitivas OpenGL (retângulos, anéis, ...)
│   ├── fonte.c/.h            # fonte bitmap 8x8 desenhada em OpenGL
│   ├── audio.c/.h            # efeitos sintetizados via SDL2 Audio
│   ├── arquivos.c/.h         # ranking e último jogador em disco
│   ├── ordenacao.c/.h        # QuickSort do ranking
│   ├── tipos.h               # constantes e estruturas
│   └── util.c/.h             # RNG, matemática e texto
├── stb/stb_image.h           # leitura do PNG do sprite
├── CMakeLists.txt
└── Makefile
```

---

## Argumentos de linha de comando

O executável aceita as seguintes opções:

```
# Abrir direto em tela cheia (ou --fullscreen)
./build/flappy_parry_gl --tela-cheia

# Teste de lógica sem abrir janela (QuickSort + simulação)
./build/flappy_parry_gl --selftest

# Modo demonstração: o piloto especialista joga sozinho
./build/flappy_parry_gl --demo

# Bateria headless do piloto (10 min, imprime o relatório)
./build/flappy_parry_gl --demo-bench
```

O `--selftest` valida o QuickSort e simula 120 s de partida com piloto
automático interno, imprimindo mortes, melhor pontuação e parries.

O `--demo` inicia direto no jogo com o piloto especialista no controle. A
partida usa uma semente fixa (`DEMO_SEED`), então a demonstração é
reproduzível e sobrevive por dezenas de minutos; ao morrer, ela recomeça
sozinha. O modo demo não grava ranking nem o último jogador.

O `--demo-bench` roda o mesmo piloto sem janela por 10 minutos e imprime
mortes por causa, melhor vida, melhor pontuação e parries. A semente pode ser
trocada com a variável de ambiente `DEMO_SEED`.

Qualquer outro argumento é ignorado com aviso em `stderr`.

---

## Créditos

- Sprite do pássaro: `Passaro/sprite_sheet.png` do projeto original.
- Fonte bitmap 8x8: domínio público.
- Mecânicas e inspiração: projeto `Projeto Final/` (Flappy Parry em console).
- Este projeto usa apenas SDL2, OpenGL e `stb_image.h`.
