#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include "arquivos.h"

int arquivos_salvar_resultado(const char *nome, int pontuacao, int tempo) {
    FILE *f = fopen(ARQ_RANKING, "a");
    if (!f) return 0;
    fprintf(f, "%s;%d;%d\n", nome, pontuacao, tempo);
    fclose(f);
    return 1;
}

int arquivos_salvar_partida(const Passaro *p) {
    return arquivos_salvar_resultado(p->nome, p->pontos, p->tempo_s);
}

void arquivos_salvar_ultimo(const char *nome) {
    FILE *f = fopen(ARQ_ULTIMO, "w");
    if (!f) return;
    fprintf(f, "%s\n", nome);
    fclose(f);
}

int arquivos_carregar_ultimo(char *dest) {
    int ok;
    FILE *f = fopen(ARQ_ULTIMO, "r");
    if (!f) return 0;
    ok = (fscanf(f, " %20[^\n]", dest) == 1);
    fclose(f);
    return ok;
}

/* Converte "Nome;Pontuacao;Tempo" em Registro (strtok). */
static int parse_linha(char *linha, Registro *r) {
    char *tok = strtok(linha, ";");
    if (!tok) return 0;
    strncpy(r->nome, tok, MAX_NOME - 1);
    r->nome[MAX_NOME - 1] = '\0';
    tok = strtok(NULL, ";");
    if (!tok) return 0;
    r->pontuacao = atoi(tok);
    tok = strtok(NULL, ";\r\n");
    if (!tok) return 0;
    r->tempo = atoi(tok);
    return 1;
}

int arquivos_carregar_ranking(Registro **vetor) {
    FILE *f;
    int cap = 8, n = 0;
    Registro *v;
    char linha[160];

    if (!vetor) return 0;
    *vetor = NULL;
    f = fopen(ARQ_RANKING, "r");
    if (!f) return 0;

    v = (Registro *)malloc((size_t)cap * sizeof(Registro));
    if (!v) { fclose(f); return 0; }

    while (fgets(linha, sizeof linha, f)) {
        Registro r;
        if (!parse_linha(linha, &r)) continue;
        if (n == cap) {
            Registro *tmp;
            cap *= 2;
            tmp = (Registro *)realloc(v, (size_t)cap * sizeof(Registro));
            if (!tmp) break;
            v = tmp;
        }
        v[n++] = r;
    }
    fclose(f);
    *vetor = v;
    return n;
}

void arquivos_sanitizar_nome(char *s) {
    size_t i, n, ini;
    for (i = 0; s[i] != '\0'; i++) {
        unsigned char c = (unsigned char)s[i];
        if (c >= 127) s[i] = '_';
        else if (s[i] == ';' || iscntrl(c)) s[i] = '_';
    }
    n = strlen(s);
    while (n > 0 && isspace((unsigned char)s[n - 1])) s[--n] = '\0';
    ini = 0;
    while (s[ini] != '\0' && isspace((unsigned char)s[ini])) ini++;
    if (ini > 0) memmove(s, s + ini, strlen(s + ini) + 1);
    if (s[0] == '\0') strcpy(s, "Anonimo");
}
