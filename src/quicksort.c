#include "quicksort.h"

const char *quicksort_algo_name(QuicksortAlgo algo) {
    switch (algo) {
        case ALGO_TRADICIONAL:      return "tradicional";
        case ALGO_HIBRIDO:          return "hibrido";
        case ALGO_HIBRIDO_MEDIANA3: return "hibrido_mediana3";
        default:                    return "desconhecido";
    }
}

static inline void swap_elem(int *a, int *b, Metrics *m) {
    int tmp = *a;
    *a = *b;
    *b = tmp;
    m->movimentacoes += 3;
}

void insertion_sort_range(int *arr, int low, int high, Metrics *m) {
    for (int i = low + 1; i <= high; i++) {
        int chave = arr[i];
        m->movimentacoes += 1; /* leitura/salvamento da chave */
        int j = i - 1;

        while (j >= low) {
            m->comparacoes += 1;
            if (arr[j] > chave) {
                arr[j + 1] = arr[j];
                m->movimentacoes += 1; /* deslocamento */
                j--;
            } else {
                break;
            }
        }
        arr[j + 1] = chave;
        m->movimentacoes += 1; /* inserção final */
    }
}

/*
 * Retorna o valor do pivô escolhido pela mediana entre:
 * arr[low], arr[mid] e arr[high].
 * Contabiliza explicitamente cada comparação entre elementos.
 */
static int median_of_three_value(const int *arr, int low, int mid, int high, Metrics *m) {
    int a = arr[low];
    int b = arr[mid];
    int c = arr[high];

    m->comparacoes += 1;
    if (a < b) {
        m->comparacoes += 1;
        if (b < c) {
            return b; /* a < b < c */
        }
        m->comparacoes += 1;
        if (a < c) {
            return c; /* a < c <= b */
        }
        return a;     /* c <= a < b */
    } else {
        m->comparacoes += 1;
        if (a < c) {
            return a; /* b <= a < c */
        }
        m->comparacoes += 1;
        if (b < c) {
            return c; /* b < c <= a */
        }
        return b;     /* c <= b <= a */
    }
}

/*
 * Particionamento de Hoare com valor de pivô fornecido.
 * Garante que todos os elementos em arr[low..j] <= pivo e arr[j+1..high] >= pivo.
 * O esquema de Hoare também mantém partições equilibradas na presença de muitos
 * elementos repetidos (pois ambos os ponteiros param em elementos iguais ao pivô).
 */
static int hoare_partition(int *arr, int low, int high, int pivo, Metrics *m) {
    int i = low - 1;
    int j = high + 1;

    while (1) {
        do {
            i++;
            m->comparacoes += 1;
        } while (arr[i] < pivo);

        do {
            j--;
            m->comparacoes += 1;
        } while (arr[j] > pivo);

        if (i >= j) {
            return j;
        }
        swap_elem(&arr[i], &arr[j], m);
    }
}

/* --- Implementação (a): Quicksort tradicional (pivô = elemento central) --- */
static void qs_tradicional_rec(int *arr, int low, int high, int depth, int max_depth_limit, Metrics *m) {
    if (depth > m->profundidade_max) {
        m->profundidade_max = depth;
    }
    if (max_depth_limit > 0 && depth >= max_depth_limit) {
        m->limite_profundidade_atingido = 1;
        return;
    }
    if (low < high) {
        int mid = low + (high - low) / 2;
        int pivo = arr[mid];
        int p = hoare_partition(arr, low, high, pivo, m);
        qs_tradicional_rec(arr, low, p, depth + 1, max_depth_limit, m);
        if (m->limite_profundidade_atingido) return;
        qs_tradicional_rec(arr, p + 1, high, depth + 1, max_depth_limit, m);
    }
}

void quicksort_tradicional(int *arr, int n, int max_depth_limit, Metrics *m) {
    metrics_reset(m);
    if (n <= 1) return;
    qs_tradicional_rec(arr, 0, n - 1, 1, max_depth_limit, m);
}

/* --- Implementação (b): Quicksort híbrido (pivô = elemento central + Insertion Sort para tamanho < M) --- */
static void qs_hibrido_rec(int *arr, int low, int high, int M, int depth, int max_depth_limit, Metrics *m) {
    if (depth > m->profundidade_max) {
        m->profundidade_max = depth;
    }
    if (max_depth_limit > 0 && depth >= max_depth_limit) {
        m->limite_profundidade_atingido = 1;
        return;
    }
    if (low < high) {
        int tamanho = high - low + 1;
        if (tamanho < M) {
            insertion_sort_range(arr, low, high, m);
            return;
        }
        int mid = low + (high - low) / 2;
        int pivo = arr[mid];
        int p = hoare_partition(arr, low, high, pivo, m);
        qs_hibrido_rec(arr, low, p, M, depth + 1, max_depth_limit, m);
        if (m->limite_profundidade_atingido) return;
        qs_hibrido_rec(arr, p + 1, high, M, depth + 1, max_depth_limit, m);
    }
}

void quicksort_hibrido(int *arr, int n, int M, int max_depth_limit, Metrics *m) {
    metrics_reset(m);
    if (n <= 1) return;
    qs_hibrido_rec(arr, 0, n - 1, M, 1, max_depth_limit, m);
}

/* --- Implementação (c): Quicksort híbrido com mediana de três --- */
static void qs_hibrido_med3_rec(int *arr, int low, int high, int M, int depth, int max_depth_limit, Metrics *m) {
    if (depth > m->profundidade_max) {
        m->profundidade_max = depth;
    }
    if (max_depth_limit > 0 && depth >= max_depth_limit) {
        m->limite_profundidade_atingido = 1;
        return;
    }
    if (low < high) {
        int tamanho = high - low + 1;
        if (tamanho < M) {
            insertion_sort_range(arr, low, high, m);
            return;
        }
        int mid = low + (high - low) / 2;
        int pivo = median_of_three_value(arr, low, mid, high, m);
        int p = hoare_partition(arr, low, high, pivo, m);
        qs_hibrido_med3_rec(arr, low, p, M, depth + 1, max_depth_limit, m);
        if (m->limite_profundidade_atingido) return;
        qs_hibrido_med3_rec(arr, p + 1, high, M, depth + 1, max_depth_limit, m);
    }
}

void quicksort_hibrido_mediana3(int *arr, int n, int M, int max_depth_limit, Metrics *m) {
    metrics_reset(m);
    if (n <= 1) return;
    qs_hibrido_med3_rec(arr, 0, n - 1, M, 1, max_depth_limit, m);
}

void quicksort_run(QuicksortAlgo algo, int *arr, int n, int M, int max_depth_limit, Metrics *m) {
    switch (algo) {
        case ALGO_TRADICIONAL:
            quicksort_tradicional(arr, n, max_depth_limit, m);
            break;
        case ALGO_HIBRIDO:
            quicksort_hibrido(arr, n, M, max_depth_limit, m);
            break;
        case ALGO_HIBRIDO_MEDIANA3:
            quicksort_hibrido_mediana3(arr, n, M, max_depth_limit, m);
            break;
    }
}

int is_sorted_asc(const int *arr, int n) {
    for (int i = 1; i < n; i++) {
        if (arr[i - 1] > arr[i]) {
            return 0;
        }
    }
    return 1;
}

void array_checksum(const int *arr, int n, int64_t *out_sum, uint32_t *out_xor) {
    int64_t s = 0;
    uint32_t x = 0;
    for (int i = 0; i < n; i++) {
        s += (int64_t)arr[i];
        x ^= (uint32_t)arr[i];
    }
    *out_sum = s;
    *out_xor = x;
}
