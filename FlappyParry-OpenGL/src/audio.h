/* =====================================================================
 *  audio.h - Efeitos sonoros sintetizados (sem arquivos externos)
 * ===================================================================== */
#ifndef AUDIO_H
#define AUDIO_H

typedef enum {
    SOM_PULO,
    SOM_PARRY,
    SOM_REBATE,
    SOM_MORTE,
    SOM_UI,
    SOM_RECORDE
} SomJogo;

/* Abre o dispositivo de audio. Falha silenciosamente se nao houver. */
int  audio_iniciar(void);
void audio_encerrar(void);
void audio_tocar(SomJogo s);
void audio_alternar_mudo(void);
int  audio_ativo(void);
int  audio_disponivel(void);
/* Silencia efeitos durante simulacoes de previsao (nao afeta o jogo). */
void audio_modo_simulacao(int ativo);

#endif /* AUDIO_H */
