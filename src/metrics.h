#ifndef METRICS_H
#define METRICS_H

#include <stdint.h>
#include <stddef.h>

/*
 * Convenção de contabilização de operações:
 *
 * 1. comparacoes:
 *    Toda comparação envolvendo valores de elementos do vetor
 *    (ex.: arr[i] < pivo, arr[j] > pivo, comparações da mediana de três
 *    entre arr[low], arr[mid] e arr[high], e arr[j] > chave no Insertion Sort).
 *    Comparações apenas de índices (ex.: i < j, low < high, j >= low) NÃO são contadas.
 *
 * 2. movimentacoes:
 *    Total de escritas/atribuições de elementos do vetor (ou para variável auxiliar):
 *    - Cada troca (swap) entre dois elementos contabiliza 3 movimentações
 *      (tmp = a; a = b; b = tmp).
 *    - No Insertion Sort, cada iteração externa contabiliza 1 movimentação
 *      ao salvar a chave (chave = arr[i]), 1 movimentação por deslocamento
 *      (arr[j + 1] = arr[j]) e 1 movimentação na inserção final (arr[j + 1] = chave).
 *
 * 3. profundidade_max:
 *    Profundidade máxima atingida pela pilha de recursão do Quicksort.
 */
typedef struct {
    uint64_t comparacoes;
    uint64_t movimentacoes;
    int profundidade_max;
    int limite_profundidade_atingido;
} Metrics;

static inline void metrics_reset(Metrics *m) {
    m->comparacoes = 0;
    m->movimentacoes = 0;
    m->profundidade_max = 0;
    m->limite_profundidade_atingido = 0;
}

/* Temporizador de alta resolução multiplataforma (retorna tempo em milissegundos) */
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
static inline double timer_now_ms(void) {
    static LARGE_INTEGER freq = {0};
    if (freq.QuadPart == 0) {
        QueryPerformanceFrequency(&freq);
    }
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    return (double)now.QuadPart * 1000.0 / (double)freq.QuadPart;
}
#else
#include <time.h>
static inline double timer_now_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec / 1e6;
}
#endif

#endif /* METRICS_H */
