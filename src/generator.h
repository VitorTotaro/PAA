#ifndef GENERATOR_H
#define GENERATOR_H

#include <stdint.h>

typedef enum {
    PROFILE_ALEATORIO = 0,
    PROFILE_ORDENADO  = 1,
    PROFILE_INVERSO   = 2,
    PROFILE_REPETIDOS = 3,
    PROFILE_PIOR_CASO = 4,
    PROFILE_COUNT     = 5
} InputProfile;

/* Nome do perfil para CLI e CSV */
const char *input_profile_name(InputProfile profile);

/* Converte string para InputProfile (retorna -1 se inválido) */
int input_profile_from_name(const char *name);

/*
 * Gera um vetor de tamanho n conforme o perfil especificado.
 * Utiliza PRNG determinístico próprio (xorshift64*) para garantir
 * reprodutibilidade exata entre Windows, Linux e macOS.
 */
void generate_array(int *arr, int n, InputProfile profile, uint64_t seed);

/* Salva vetor em arquivo texto (um inteiro por linha) */
int save_array_to_file(const char *path, const int *arr, int n);

/*
 * Lê inteiros de um arquivo texto (separados por espaços, quebras de linha
 * ou vírgulas). Aloca o vetor dinamicamente; o chamador deve liberar com free().
 * Retorna 0 em sucesso, -1 em erro.
 */
int load_array_from_file(const char *path, int **out_arr, int *out_n);

#endif /* GENERATOR_H */
