#ifndef QUICKSORT_H
#define QUICKSORT_H

#include <stddef.h>
#include <stdint.h>
#include "metrics.h"

typedef enum {
    ALGO_TRADICIONAL = 0,
    ALGO_HIBRIDO = 1,
    ALGO_HIBRIDO_MEDIANA3 = 2
} QuicksortAlgo;

/* Nome legível do algoritmo (para CSV e saída no terminal) */
const char *quicksort_algo_name(QuicksortAlgo algo);

/* Insertion Sort em subvetor arr[low..high] (ordem crescente) */
void insertion_sort_range(int *arr, int low, int high, Metrics *m);

/*
 * Versão (a): Quicksort tradicional recursivo.
 * Política de pivô: elemento central do subvetor arr[low + (high - low) / 2].
 * Particionamento: esquema de Hoare.
 */
void quicksort_tradicional(int *arr, int n, int max_depth_limit, Metrics *m);

/*
 * Versão (b): Quicksort híbrido recursivo.
 * Mesma política de pivô da versão (a) (elemento central) para comparação controlada.
 * Utiliza Insertion Sort para subvetores com menos de M elementos (tamanho < M).
 */
void quicksort_hibrido(int *arr, int n, int M, int max_depth_limit, Metrics *m);

/*
 * Versão (c): Quicksort híbrido com mediana de três.
 * Mantém a estratégia híbrida (Insertion Sort para tamanho < M) e escolhe
 * o pivô pela mediana entre arr[low], arr[mid] e arr[high].
 */
void quicksort_hibrido_mediana3(int *arr, int n, int M, int max_depth_limit, Metrics *m);

/* Despachante unificado para facilitar os experimentos */
void quicksort_run(QuicksortAlgo algo, int *arr, int n, int M, int max_depth_limit, Metrics *m);

/* Validação: verifica se o vetor está em ordem crescente não-decrescente */
int is_sorted_asc(const int *arr, int n);

/* Assinatura simples (soma e XOR) para garantir preservação dos elementos */
void array_checksum(const int *arr, int n, int64_t *out_sum, uint32_t *out_xor);

#endif /* QUICKSORT_H */
