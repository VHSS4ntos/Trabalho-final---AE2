#include <math.h>
#include <string.h>

#include <SDL.h>

#include "audio.h"

#define AUDIO_FREQ    22050
#define AUDIO_VOZES   16

typedef enum { ONDA_QUADRADA, ONDA_SENO, ONDA_RUIDO } Onda;

typedef struct {
    int    ativa;
    Onda   onda;
    float  fase;
    float  f0, f1;
    float  duracao;
    float  tempo;
    float  volume;
    float  pan;         /* nao usado no mono, reservado */
    unsigned int semente;
} Voz;

static SDL_AudioDeviceID dispositivo = 0;
static Voz vozes[AUDIO_VOZES];
static int mudo = 0;
static int disponivel = 0;
static int simulando = 0;

static float ruido(unsigned int *s) {
    unsigned int x = *s ? *s : 0x1234567u;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *s = x;
    return (float)(x & 0xFFFF) / 32768.0f - 1.0f;
}

static void callback(void *userdata, Uint8 *stream, int len) {
    Sint16 *out = (Sint16 *)stream;
    int amostras = len / (int)sizeof(Sint16);
    int i, v;
    (void)userdata;

    for (i = 0; i < amostras; i++) {
        float soma = 0.0f;
        for (v = 0; v < AUDIO_VOZES; v++) {
            Voz *z = &vozes[v];
            float t, env, f, amostra;
            if (!z->ativa) continue;
            t = z->tempo / z->duracao;
            if (t >= 1.0f) { z->ativa = 0; continue; }
            env = (t < 0.04f) ? (t / 0.04f) : (1.0f - (t - 0.04f) / 0.96f);
            if (env < 0.0f) env = 0.0f;
            f = z->f0 + (z->f1 - z->f0) * t;
            z->fase += f / (float)AUDIO_FREQ;
            if (z->fase >= 1.0f) z->fase -= floorf(z->fase);
            switch (z->onda) {
                case ONDA_QUADRADA: amostra = (z->fase < 0.5f) ? 1.0f : -1.0f; break;
                case ONDA_RUIDO:    amostra = ruido(&z->semente); break;
                default:            amostra = sinf(z->fase * 6.2831853f); break;
            }
            soma += amostra * env * z->volume;
            z->tempo += 1.0f / (float)AUDIO_FREQ;
        }
        if (soma > 1.0f) soma = 1.0f;
        if (soma < -1.0f) soma = -1.0f;
        out[i] = (Sint16)(soma * 32767.0f * 0.55f);
    }
}

static void adicionar(Onda onda, float f0, float f1, float dur, float vol) {
    int i, escolha = -1;
    if (!disponivel || mudo) return;
    SDL_LockAudioDevice(dispositivo);
    for (i = 0; i < AUDIO_VOZES; i++) {
        if (!vozes[i].ativa) { escolha = i; break; }
    }
    if (escolha < 0) {
        /* toma a voz mais avancada */
        float maior = -1.0f;
        for (i = 0; i < AUDIO_VOZES; i++) {
            float t = vozes[i].tempo / vozes[i].duracao;
            if (t > maior) { maior = t; escolha = i; }
        }
    }
    if (escolha >= 0) {
        Voz *z = &vozes[escolha];
        memset(z, 0, sizeof *z);
        z->ativa = 1;
        z->onda = onda;
        z->f0 = f0;
        z->f1 = f1;
        z->duracao = dur;
        z->volume = vol;
        z->semente = 0x9E3779B9u + (unsigned int)(f0 * 13.0f);
    }
    SDL_UnlockAudioDevice(dispositivo);
}

int audio_iniciar(void) {
    SDL_AudioSpec desejado, obtido;
    memset(&desejado, 0, sizeof desejado);
    desejado.freq = AUDIO_FREQ;
    desejado.format = AUDIO_S16SYS;
    desejado.channels = 1;
    desejado.samples = 512;
    desejado.callback = callback;

    memset(vozes, 0, sizeof vozes);
    if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) return 0;
    dispositivo = SDL_OpenAudioDevice(NULL, 0, &desejado, &obtido, 0);
    if (!dispositivo) return 0;
    disponivel = 1;
    SDL_PauseAudioDevice(dispositivo, 0);
    return 1;
}

void audio_encerrar(void) {
    if (dispositivo) {
        SDL_CloseAudioDevice(dispositivo);
        dispositivo = 0;
    }
    disponivel = 0;
}

void audio_modo_simulacao(int ativo) {
    simulando = ativo;
}

void audio_tocar(SomJogo s) {
    if (!disponivel || mudo || simulando) return;
    switch (s) {
        case SOM_PULO:
            adicionar(ONDA_QUADRADA, 540.0f, 300.0f, 0.09f, 0.16f);
            break;
        case SOM_PARRY:
            adicionar(ONDA_SENO, 320.0f, 980.0f, 0.22f, 0.22f);
            adicionar(ONDA_SENO, 640.0f, 1600.0f, 0.18f, 0.10f);
            break;
        case SOM_REBATE:
            adicionar(ONDA_SENO, 1200.0f, 520.0f, 0.16f, 0.20f);
            adicionar(ONDA_RUIDO, 1.0f, 1.0f, 0.10f, 0.16f);
            break;
        case SOM_MORTE:
            adicionar(ONDA_QUADRADA, 230.0f, 48.0f, 0.72f, 0.24f);
            adicionar(ONDA_RUIDO, 1.0f, 1.0f, 0.28f, 0.12f);
            break;
        case SOM_UI:
            adicionar(ONDA_SENO, 900.0f, 700.0f, 0.05f, 0.12f);
            break;
        case SOM_RECORDE:
            adicionar(ONDA_SENO, 660.0f, 660.0f, 0.16f, 0.18f);
            adicionar(ONDA_SENO, 880.0f, 880.0f, 0.22f, 0.18f);
            adicionar(ONDA_SENO, 1320.0f, 1320.0f, 0.30f, 0.16f);
            break;
    }
}

void audio_alternar_mudo(void) {
    mudo = !mudo;
    if (mudo && disponivel) {
        SDL_LockAudioDevice(dispositivo);
        memset(vozes, 0, sizeof vozes);
        SDL_UnlockAudioDevice(dispositivo);
    }
}

int audio_ativo(void) {
    return disponivel && !mudo;
}

int audio_disponivel(void) {
    return disponivel;
}
