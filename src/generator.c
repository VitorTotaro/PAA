#include "generator.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/* PRNG determinístico e portável (xorshift64*) */
static uint64_t prng_next(uint64_t *state) {
    uint64_t x = *state;
    if (x == 0) x = 0x9E3779B97F4A7C15ULL;
    x ^= x >> 12;
    x ^= x << 25;
    x ^= x >> 27;
    *state = x;
    return x * 0x2545F4914F6CDD1DULL;
}

const char *input_profile_name(InputProfile profile) {
    switch (profile) {
        case PROFILE_ALEATORIO: return "aleatorio";
        case PROFILE_ORDENADO:  return "ordenado";
        case PROFILE_INVERSO:   return "inverso";
        case PROFILE_REPETIDOS: return "repetidos";
        case PROFILE_PIOR_CASO: return "pior_caso";
        default:                return "desconhecido";
    }
}

int input_profile_from_name(const char *name) {
    for (int i = 0; i < PROFILE_COUNT; i++) {
        if (strcmp(name, input_profile_name((InputProfile)i)) == 0) {
            return i;
        }
    }
    return -1;
}

void generate_array(int *arr, int n, InputProfile profile, uint64_t seed) {
    uint64_t rng = seed ? seed : 1ULL;

    switch (profile) {
        case PROFILE_ALEATORIO:
            /* Inteiros aleatórios distribuídos uniformemente em [0, 10*n - 1] */
            for (int i = 0; i < n; i++) {
                arr[i] = (int)(prng_next(&rng) % (uint64_t)(n > 0 ? 10 * n : 1));
            }
            break;

        case PROFILE_ORDENADO:
            /* Elementos já ordenados em ordem crescente: 0, 1, ..., n-1 */
            for (int i = 0; i < n; i++) {
                arr[i] = i;
            }
            break;

        case PROFILE_INVERSO:
            /* Elementos em ordem estritamente decrescente: n-1, n-2, ..., 0 */
            for (int i = 0; i < n; i++) {
                arr[i] = n - 1 - i;
            }
            break;

        case PROFILE_REPETIDOS:
            /* Muitos elementos repetidos: apenas 10 valores distintos em [0, 9] */
            for (int i = 0; i < n; i++) {
                arr[i] = (int)(prng_next(&rng) % 10ULL);
            }
            break;

        case PROFILE_PIOR_CASO:
            /*
             * Anti-Quicksort determinístico para pivô no elemento central (Hoare):
             * Constrói de trás para frente a permutação exata tal que, em toda chamada
             * recursiva sobre arr[k..n-1], o elemento central arr[mid] é o menor
             * elemento do subvetor. Isso força partições (1, tamanho-1) em todos os
             * níveis, resultando em profundidade de recursão O(n) e tempo O(n^2)
             * nas versões tradicional e híbrida (pivô central), enquanto a mediana de
             * três escolhe pivôs melhores e mantém comportamento O(n log n).
             */
            for (int i = 0; i < n; i++) {
                arr[i] = i;
            }
            for (int k = n - 2; k >= 0; k--) {
                int mid = k + (n - 1 - k) / 2;
                int tmp = arr[k];
                arr[k] = arr[mid];
                arr[mid] = tmp;
            }
            break;

        default:
            break;
    }
}

int save_array_to_file(const char *path, const int *arr, int n) {
    FILE *f = fopen(path, "w");
    if (!f) {
        return -1;
    }
    for (int i = 0; i < n; i++) {
        fprintf(f, "%d\n", arr[i]);
    }
    fclose(f);
    return 0;
}

int load_array_from_file(const char *path, int **out_arr, int *out_n) {
    FILE *f = fopen(path, "r");
    if (!f) {
        return -1;
    }

    int cap = 1024;
    int len = 0;
    int *arr = (int *)malloc((size_t)cap * sizeof(int));
    if (!arr) {
        fclose(f);
        return -1;
    }

    int c;
    while ((c = fgetc(f)) != EOF) {
        if (isspace(c) || c == ',' || c == ';') {
            continue;
        }
        ungetc(c, f);
        int val;
        if (fscanf(f, "%d", &val) == 1) {
            if (len >= cap) {
                cap *= 2;
                int *tmp = (int *)realloc(arr, (size_t)cap * sizeof(int));
                if (!tmp) {
                    free(arr);
                    fclose(f);
                    return -1;
                }
                arr = tmp;
            }
            arr[len++] = val;
        } else {
            /* Ignora caractere não numérico (ex.: cabeçalho ou comentário) */
            (void)fgetc(f);
        }
    }

    fclose(f);
    *out_arr = arr;
    *out_n = len;
    return 0;
}
