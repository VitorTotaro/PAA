#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <math.h>
#include "metrics.h"
#include "quicksort.h"
#include "generator.h"

#define MAX_LIST_ITEMS 64

typedef struct {
    const char *mode;
    int M;
    int reps;
    uint64_t seed;
    int max_depth;
    int sizes[MAX_LIST_ITEMS];
    int num_sizes;
    int m_list[MAX_LIST_ITEMS];
    int num_m;
    const char *profile_filter;
    const char *input_path;
    const char *output_path;
    const char *csv_out;
    const char *raw_csv_out;
    int gen_size;
} Config;

static int parse_int_list(const char *str, int *out, int max_items) {
    int count = 0;
    const char *p = str;
    while (*p && count < max_items) {
        char *end = NULL;
        long val = strtol(p, &end, 10);
        if (end == p) break;
        if (val > 0) {
            out[count++] = (int)val;
        }
        p = end;
        if (*p == ',') p++;
    }
    return count;
}

static void print_usage(const char *prog) {
    printf("Estudo Comparativo de Versoes do Quicksort (PAA)\n\n");
    printf("Uso: %s --mode <modo> [opcoes]\n\n", prog);
    printf("Modos disponiveis:\n");
    printf("  calibrate   Busca empirica do limiar M em conjunto independente de calibracao.\n");
    printf("  benchmark   Executa o experimento comparativo completo das 3 versoes.\n");
    printf("  file        Ordena uma massa de teste externa fornecida em arquivo texto.\n");
    printf("  generate    Gera e salva um arquivo de massa de teste para um perfil/tamanho.\n");
    printf("  demo        Demonstracao rapida das 3 versoes (ideal para a defesa pratica).\n\n");
    printf("Opcoes principais:\n");
    printf("  --m <int>             Limiar M do Insertion Sort (padrao: 50)\n");
    printf("  --m-list <a,b,c>      Lista de valores de M para calibracao (padrao: 5,10,15,20,30,50,75,100)\n");
    printf("  --sizes <a,b,c>       Tamanhos de entrada (padrao benchmark: 1000,5000,10000,50000)\n");
    printf("  --reps <int>          Numero de repeticoes por combinacao (padrao: 10; minimo recomendado: 5)\n");
    printf("  --seed <uint64>       Semente base do gerador PRNG (padrao: 42)\n");
    printf("  --max-depth <int>     Limite de seguranca de profundidade recursiva (0 = sem limite; padrao: 0)\n");
    printf("  --profile <nome>      Filtra um perfil: aleatorio|ordenado|inverso|repetidos|pior_caso\n");
    printf("  --input <caminho>     Arquivo de entrada (para --mode file)\n");
    printf("  --output <caminho>    Arquivo de saida (para --mode generate ou --mode file)\n");
    printf("  --csv <caminho>       Arquivo CSV agregado de saida\n");
    printf("  --raw-csv <caminho>   Arquivo CSV com cada repeticao individual (para --mode benchmark)\n");
    printf("  --size <int>          Tamanho do vetor (para --mode generate, padrao: 1000)\n");
    printf("  --help                Exibe esta ajuda\n");
}

static double compute_mean(const double *vals, int n) {
    if (n <= 0) return 0.0;
    double sum = 0.0;
    for (int i = 0; i < n; i++) sum += vals[i];
    return sum / (double)n;
}

static double compute_std(const double *vals, int n, double mean) {
    if (n <= 1) return 0.0;
    double sq = 0.0;
    for (int i = 0; i < n; i++) {
        double d = vals[i] - mean;
        sq += d * d;
    }
    return sqrt(sq / (double)(n - 1));
}

/* Executa uma repeticao controlada: copia fora do timer, ordena, valida */
static int run_single_trial(QuicksortAlgo algo, const int *base, int *work, int n,
                            int M, int max_depth, int64_t base_sum, uint32_t base_xor,
                            double *out_time_ms, Metrics *out_metrics) {
    /* Copia do vetor original FORA da medicao de tempo */
    memcpy(work, base, (size_t)n * sizeof(int));

    double t0 = timer_now_ms();
    quicksort_run(algo, work, n, M, max_depth, out_metrics);
    double t1 = timer_now_ms();

    *out_time_ms = t1 - t0;

    if (out_metrics->limite_profundidade_atingido) {
        return 0; /* Falha registrada: limite de profundidade atingido */
    }

    /* Validacao automatica de ordenacao e integridade dos elementos */
    int64_t sum = 0;
    uint32_t xr = 0;
    array_checksum(work, n, &sum, &xr);
    int ok = is_sorted_asc(work, n) && (sum == base_sum) && (xr == base_xor);
    return ok;
}

/* --- MODO: CALIBRATE (Busca empirica de M em entradas independentes) --- */
static int run_calibrate(const Config *cfg) {
    const char *csv_path = cfg->csv_out ? cfg->csv_out : "dados/calibracao_M.csv";
    FILE *fcsv = fopen(csv_path, "w");
    if (!fcsv) {
        fprintf(stderr, "Erro ao abrir arquivo CSV para escrita: %s\n", csv_path);
        return 1;
    }
    fprintf(fcsv, "perfil,tamanho,M,repeticoes,tempo_medio_ms,tempo_desvio_ms,comparacoes_media,movimentacoes_media,profundidade_max,valido\n");

    /* Conjunto independente de calibracao: sementes distintas (offset 90000) */
    const uint64_t cal_seed_base = 90000ULL + cfg->seed;
    const InputProfile cal_profiles[] = {
        PROFILE_ALEATORIO,
        PROFILE_ORDENADO,
        PROFILE_INVERSO,
        PROFILE_REPETIDOS
    };
    const int num_cal_profiles = 4;

    /* Acumulador de tempo total medio por valor de M para sintese */
    double total_time_by_m[MAX_LIST_ITEMS] = {0};

    printf("===================================================================================\n");
    printf(" CALIBRACAO DO LIMIAR M (Conjunto Independente - Quicksort Hibrido)\n");
    printf(" Semente base: %llu | Repeticoes: %d | Saida CSV: %s\n",
           (unsigned long long)cal_seed_base, cfg->reps, csv_path);
    printf("===================================================================================\n");
    printf("%-10s %8s %4s %12s %10s %14s %14s %6s\n",
           "Perfil", "Tamanho", "M", "Tempo(ms)", "Desvio", "Comparacoes", "Movimentacoes", "Status");
    printf("-----------------------------------------------------------------------------------\n");

    double *times = (double *)malloc((size_t)cfg->reps * sizeof(double));
    if (!times) {
        fclose(fcsv);
        return 1;
    }

    for (int p_idx = 0; p_idx < num_cal_profiles; p_idx++) {
        InputProfile prof = cal_profiles[p_idx];
        for (int s_idx = 0; s_idx < cfg->num_sizes; s_idx++) {
            int n = cfg->sizes[s_idx];
            int *base = (int *)malloc((size_t)n * sizeof(int));
            int *work = (int *)malloc((size_t)n * sizeof(int));
            if (!base || !work) {
                fprintf(stderr, "Erro de alocacao de memoria para n=%d\n", n);
                free(base); free(work); free(times); fclose(fcsv);
                return 1;
            }

            /* Pre-gera os vetores das repeticoes para que todos os valores de M recebam entradas identicas */
            int **bases = (int **)malloc((size_t)cfg->reps * sizeof(int *));
            int64_t *sums = (int64_t *)malloc((size_t)cfg->reps * sizeof(int64_t));
            uint32_t *xors = (uint32_t *)malloc((size_t)cfg->reps * sizeof(uint32_t));
            for (int r = 0; r < cfg->reps; r++) {
                bases[r] = (int *)malloc((size_t)n * sizeof(int));
                uint64_t rep_seed = cal_seed_base + (uint64_t)p_idx * 10000ULL + (uint64_t)n * 100ULL + (uint64_t)r;
                generate_array(bases[r], n, prof, rep_seed);
                array_checksum(bases[r], n, &sums[r], &xors[r]);
            }

            for (int m_idx = 0; m_idx < cfg->num_m; m_idx++) {
                int M = cfg->m_list[m_idx];
                double sum_comp = 0.0;
                double sum_mov = 0.0;
                int max_depth = 0;
                int all_ok = 1;

                for (int r = 0; r < cfg->reps; r++) {
                    Metrics met;
                    double elapsed = 0.0;
                    int ok = run_single_trial(ALGO_HIBRIDO, bases[r], work, n, M, cfg->max_depth,
                                              sums[r], xors[r], &elapsed, &met);
                    times[r] = elapsed;
                    sum_comp += (double)met.comparacoes;
                    sum_mov += (double)met.movimentacoes;
                    if (met.profundidade_max > max_depth) max_depth = met.profundidade_max;
                    if (!ok) all_ok = 0;
                }

                double mean_t = compute_mean(times, cfg->reps);
                double std_t = compute_std(times, cfg->reps, mean_t);
                double mean_comp = sum_comp / (double)cfg->reps;
                double mean_mov = sum_mov / (double)cfg->reps;

                total_time_by_m[m_idx] += mean_t;

                printf("%-10s %8d %4d %12.4f %10.4f %14.1f %14.1f %6s\n",
                       input_profile_name(prof), n, M, mean_t, std_t, mean_comp, mean_mov,
                       all_ok ? "OK" : "FALHA");

                fprintf(fcsv, "%s,%d,%d,%d,%.6f,%.6f,%.2f,%.2f,%d,%s\n",
                        input_profile_name(prof), n, M, cfg->reps,
                        mean_t, std_t, mean_comp, mean_mov, max_depth,
                        all_ok ? "OK" : "FALHA");
            }

            for (int r = 0; r < cfg->reps; r++) free(bases[r]);
            free(bases); free(sums); free(xors);
            free(base); free(work);
        }
    }

    int best_idx = 0;
    for (int i = 1; i < cfg->num_m; i++) {
        if (total_time_by_m[i] < total_time_by_m[best_idx]) {
            best_idx = i;
        }
    }

    printf("===================================================================================\n");
    printf("Resumo da Calibracao (soma dos tempos medios em todos os cenarios de calibracao):\n");
    for (int i = 0; i < cfg->num_m; i++) {
        printf("  M = %2d -> Tempo agregado: %10.4f ms %s\n",
               cfg->m_list[i], total_time_by_m[i],
               (i == best_idx) ? "<-- MELHOR EMPIRICO" : "");
    }
    printf("===================================================================================\n");

    free(times);
    fclose(fcsv);
    return 0;
}

/* --- MODO: BENCHMARK (Comparacao controlada das 3 versoes) --- */
static int run_benchmark(const Config *cfg) {
    const char *csv_path = cfg->csv_out ? cfg->csv_out : "dados/resultados_benchmark.csv";
    const char *raw_path = cfg->raw_csv_out ? cfg->raw_csv_out : "dados/resultados_brutos.csv";

    FILE *fcsv = fopen(csv_path, "w");
    if (!fcsv) {
        fprintf(stderr, "Erro ao abrir CSV agregado: %s\n", csv_path);
        return 1;
    }
    FILE *fraw = fopen(raw_path, "w");
    if (!fraw) {
        fprintf(stderr, "Erro ao abrir CSV bruto: %s\n", raw_path);
        fclose(fcsv);
        return 1;
    }

    fprintf(fcsv, "perfil,tamanho,algoritmo,M,repeticoes,tempo_medio_ms,tempo_desvio_ms,comparacoes_media,movimentacoes_media,profundidade_max,status\n");
    fprintf(fraw, "perfil,tamanho,repeticao,algoritmo,M,tempo_ms,comparacoes,movimentacoes,profundidade_max,status\n");

    printf("=====================================================================================================\n");
    printf(" BENCHMARK COMPARATIVO: TRADICIONAL vs HIBRIDO (M=%d) vs HIBRIDO + MEDIANA DE TRES (M=%d)\n", cfg->M, cfg->M);
    printf(" Semente base: %llu | Repeticoes: %d | MaxDepth: %d | CSV: %s\n",
           (unsigned long long)cfg->seed, cfg->reps, cfg->max_depth, csv_path);
    printf("=====================================================================================================\n");
    printf("%-10s %7s %-17s %11s %9s %14s %14s %6s %8s\n",
           "Perfil", "N", "Algoritmo", "Tempo(ms)", "Desvio", "Comparacoes", "Movimentacoes", "Prof.", "Status");
    printf("-----------------------------------------------------------------------------------------------------\n");

    double *times_by_algo[3];
    for (int a = 0; a < 3; a++) {
        times_by_algo[a] = (double *)malloc((size_t)cfg->reps * sizeof(double));
    }

    int filter_prof = -1;
    if (cfg->profile_filter) {
        filter_prof = input_profile_from_name(cfg->profile_filter);
        if (filter_prof < 0) {
            fprintf(stderr, "Perfil invalido: %s\n", cfg->profile_filter);
            for (int a = 0; a < 3; a++) free(times_by_algo[a]);
            fclose(fcsv); fclose(fraw);
            return 1;
        }
    }

    for (int p = 0; p < PROFILE_COUNT; p++) {
        if (filter_prof >= 0 && p != filter_prof) continue;
        InputProfile prof = (InputProfile)p;

        for (int s_idx = 0; s_idx < cfg->num_sizes; s_idx++) {
            int n = cfg->sizes[s_idx];
            int *base = (int *)malloc((size_t)n * sizeof(int));
            int *work = (int *)malloc((size_t)n * sizeof(int));
            if (!base || !work) {
                fprintf(stderr, "Erro de memoria para n=%d\n", n);
                free(base); free(work);
                continue;
            }

            double sum_comp[3] = {0, 0, 0};
            double sum_mov[3]  = {0, 0, 0};
            int max_depth[3]   = {0, 0, 0};
            int ok_count[3]    = {0, 0, 0};
            int depth_hit[3]   = {0, 0, 0};

            for (int r = 0; r < cfg->reps; r++) {
                uint64_t rep_seed = cfg->seed + (uint64_t)p * 100000ULL + (uint64_t)n * 100ULL + (uint64_t)r;
                generate_array(base, n, prof, rep_seed);

                int64_t base_sum = 0;
                uint32_t base_xor = 0;
                array_checksum(base, n, &base_sum, &base_xor);

                /* As 3 versoes recebem copias IDENTICAS do mesmo vetor 'base' */
                for (int a = 0; a < 3; a++) {
                    QuicksortAlgo algo = (QuicksortAlgo)a;
                    Metrics met;
                    double elapsed = 0.0;
                    int ok = run_single_trial(algo, base, work, n, cfg->M, cfg->max_depth,
                                              base_sum, base_xor, &elapsed, &met);
                    times_by_algo[a][r] = elapsed;
                    sum_comp[a] += (double)met.comparacoes;
                    sum_mov[a] += (double)met.movimentacoes;
                    if (met.profundidade_max > max_depth[a]) max_depth[a] = met.profundidade_max;
                    if (met.limite_profundidade_atingido) depth_hit[a] = 1;
                    if (ok) ok_count[a]++;

                    const char *st = ok ? "OK" : (met.limite_profundidade_atingido ? "STACK_LIMIT" : "FALHA");
                    fprintf(fraw, "%s,%d,%d,%s,%d,%.6f,%llu,%llu,%d,%s\n",
                            input_profile_name(prof), n, r + 1, quicksort_algo_name(algo),
                            (algo == ALGO_TRADICIONAL) ? 0 : cfg->M,
                            elapsed,
                            (unsigned long long)met.comparacoes,
                            (unsigned long long)met.movimentacoes,
                            met.profundidade_max,
                            st);
                }
            }

            for (int a = 0; a < 3; a++) {
                QuicksortAlgo algo = (QuicksortAlgo)a;
                double mean_t = compute_mean(times_by_algo[a], cfg->reps);
                double std_t  = compute_std(times_by_algo[a], cfg->reps, mean_t);
                double mean_c = sum_comp[a] / (double)cfg->reps;
                double mean_m = sum_mov[a] / (double)cfg->reps;
                const char *status = (ok_count[a] == cfg->reps)
                                     ? "OK"
                                     : (depth_hit[a] ? "STACK_LIMIT" : "FALHA");

                printf("%-10s %7d %-17s %11.4f %9.4f %14.1f %14.1f %6d %8s\n",
                       input_profile_name(prof), n, quicksort_algo_name(algo),
                       mean_t, std_t, mean_c, mean_m, max_depth[a], status);

                fprintf(fcsv, "%s,%d,%s,%d,%d,%.6f,%.6f,%.2f,%.2f,%d,%s\n",
                        input_profile_name(prof), n, quicksort_algo_name(algo),
                        (algo == ALGO_TRADICIONAL) ? 0 : cfg->M,
                        cfg->reps, mean_t, std_t, mean_c, mean_m, max_depth[a], status);
            }
            printf("-----------------------------------------------------------------------------------------------------\n");

            free(base);
            free(work);
        }
    }

    for (int a = 0; a < 3; a++) free(times_by_algo[a]);
    fclose(fcsv);
    fclose(fraw);
    return 0;
}

/* --- MODO: FILE (Executa sobre massa de teste fornecida pelo professor) --- */
static int run_file_mode(const Config *cfg) {
    if (!cfg->input_path) {
        fprintf(stderr, "Erro: informe --input <arquivo.txt> no modo file.\n");
        return 1;
    }

    int *base = NULL;
    int n = 0;
    if (load_array_from_file(cfg->input_path, &base, &n) != 0 || n <= 0) {
        fprintf(stderr, "Erro ao ler inteiros de '%s' (arquivo inexistente ou vazio).\n", cfg->input_path);
        free(base);
        return 1;
    }

    int *work = (int *)malloc((size_t)n * sizeof(int));
    double *times = (double *)malloc((size_t)cfg->reps * sizeof(double));
    if (!work || !times) {
        fprintf(stderr, "Erro de alocacao de memoria.\n");
        free(base); free(work); free(times);
        return 1;
    }

    int64_t base_sum = 0;
    uint32_t base_xor = 0;
    array_checksum(base, n, &base_sum, &base_xor);

    printf("=========================================================================================\n");
    printf(" EXECUCAO EM MASSA DE TESTE EXTERNA: %s\n", cfg->input_path);
    printf(" Elementos lidos: %d | Limiar M: %d | Repeticoes: %d\n", n, cfg->M, cfg->reps);
    printf("=========================================================================================\n");
    printf("%-18s %12s %10s %14s %14s %6s %8s\n",
           "Algoritmo", "Tempo(ms)", "Desvio", "Comparacoes", "Movimentacoes", "Prof.", "Status");
    printf("-----------------------------------------------------------------------------------------\n");

    for (int a = 0; a < 3; a++) {
        QuicksortAlgo algo = (QuicksortAlgo)a;
        double sum_comp = 0.0, sum_mov = 0.0;
        int max_d = 0, ok_cnt = 0, depth_hit = 0;

        for (int r = 0; r < cfg->reps; r++) {
            Metrics met;
            double elapsed = 0.0;
            int ok = run_single_trial(algo, base, work, n, cfg->M, cfg->max_depth,
                                      base_sum, base_xor, &elapsed, &met);
            times[r] = elapsed;
            sum_comp += (double)met.comparacoes;
            sum_mov += (double)met.movimentacoes;
            if (met.profundidade_max > max_d) max_d = met.profundidade_max;
            if (met.limite_profundidade_atingido) depth_hit = 1;
            if (ok) ok_cnt++;
        }

        double mean_t = compute_mean(times, cfg->reps);
        double std_t  = compute_std(times, cfg->reps, mean_t);
        const char *st = (ok_cnt == cfg->reps) ? "OK" : (depth_hit ? "STACK_LIMIT" : "FALHA");

        printf("%-18s %12.4f %10.4f %14.1f %14.1f %6d %8s\n",
               quicksort_algo_name(algo), mean_t, std_t,
               sum_comp / (double)cfg->reps, sum_mov / (double)cfg->reps, max_d, st);
    }
    printf("=========================================================================================\n");

    if (cfg->output_path) {
        if (save_array_to_file(cfg->output_path, work, n) == 0) {
            printf("Vetor ordenado salvo em: %s\n", cfg->output_path);
        } else {
            fprintf(stderr, "Aviso: nao foi possivel salvar saida em %s\n", cfg->output_path);
        }
    }

    free(base);
    free(work);
    free(times);
    return 0;
}

/* --- MODO: GENERATE (Gera arquivo de massa de teste em disco) --- */
static int run_generate_mode(const Config *cfg) {
    if (!cfg->profile_filter || !cfg->output_path) {
        fprintf(stderr, "Erro: informe --profile <perfil> --size <N> --output <arquivo.txt>\n");
        return 1;
    }
    int p = input_profile_from_name(cfg->profile_filter);
    if (p < 0) {
        fprintf(stderr, "Perfil invalido: %s\n", cfg->profile_filter);
        return 1;
    }
    int n = cfg->gen_size;
    int *arr = (int *)malloc((size_t)n * sizeof(int));
    if (!arr) {
        fprintf(stderr, "Erro de alocacao para n=%d\n", n);
        return 1;
    }
    generate_array(arr, n, (InputProfile)p, cfg->seed);
    int res = save_array_to_file(cfg->output_path, arr, n);
    free(arr);
    if (res != 0) {
        fprintf(stderr, "Erro ao escrever arquivo: %s\n", cfg->output_path);
        return 1;
    }
    printf("Arquivo gerado com sucesso: %s (perfil=%s, n=%d, seed=%llu)\n",
           cfg->output_path, cfg->profile_filter, n, (unsigned long long)cfg->seed);
    return 0;
}

/* --- MODO: DEMO (Demonstracao rapida para defesa pratica) --- */
static int run_demo_mode(const Config *cfg) {
    const int demo_n = 5000;
    const int demo_reps = 5;
    int *base = (int *)malloc((size_t)demo_n * sizeof(int));
    int *work = (int *)malloc((size_t)demo_n * sizeof(int));
    double times[5];

    printf("===========================================================================================\n");
    printf(" DEMONSTRACAO PRATICA (N = %d, M = %d, %d repeticoes por perfil)\n", demo_n, cfg->M, demo_reps);
    printf("===========================================================================================\n");
    printf("%-10s %-18s %11s %14s %14s %6s %7s\n",
           "Perfil", "Algoritmo", "Tempo(ms)", "Comparacoes", "Movimentacoes", "Prof.", "Status");
    printf("-------------------------------------------------------------------------------------------\n");

    for (int p = 0; p < PROFILE_COUNT; p++) {
        InputProfile prof = (InputProfile)p;
        for (int a = 0; a < 3; a++) {
            QuicksortAlgo algo = (QuicksortAlgo)a;
            double sc = 0.0, sm = 0.0;
            int md = 0, ok_all = 1;

            for (int r = 0; r < demo_reps; r++) {
                generate_array(base, demo_n, prof, cfg->seed + (uint64_t)p * 100ULL + (uint64_t)r);
                int64_t bs = 0; uint32_t bx = 0;
                array_checksum(base, demo_n, &bs, &bx);
                Metrics met;
                double t = 0.0;
                int ok = run_single_trial(algo, base, work, demo_n, cfg->M, cfg->max_depth,
                                          bs, bx, &t, &met);
                times[r] = t;
                sc += (double)met.comparacoes;
                sm += (double)met.movimentacoes;
                if (met.profundidade_max > md) md = met.profundidade_max;
                if (!ok) ok_all = 0;
            }

            printf("%-10s %-18s %11.4f %14.1f %14.1f %6d %7s\n",
                   input_profile_name(prof), quicksort_algo_name(algo),
                   compute_mean(times, demo_reps), sc / demo_reps, sm / demo_reps,
                   md, ok_all ? "OK" : "FALHA");
        }
        printf("-------------------------------------------------------------------------------------------\n");
    }

    free(base);
    free(work);
    return 0;
}

int main(int argc, char **argv) {
    Config cfg;
    memset(&cfg, 0, sizeof(cfg));
    cfg.mode = "demo";
    cfg.M = 50;
    cfg.reps = 10;
    cfg.seed = 42ULL;
    cfg.max_depth = 0;
    cfg.gen_size = 1000;

    int sizes_provided = 0;
    int m_list_provided = 0;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
            print_usage(argv[0]);
            return 0;
        } else if (strcmp(argv[i], "--mode") == 0 && i + 1 < argc) {
            cfg.mode = argv[++i];
        } else if (strcmp(argv[i], "--m") == 0 && i + 1 < argc) {
            cfg.M = atoi(argv[++i]);
        } else if (strcmp(argv[i], "--m-list") == 0 && i + 1 < argc) {
            cfg.num_m = parse_int_list(argv[++i], cfg.m_list, MAX_LIST_ITEMS);
            m_list_provided = 1;
        } else if (strcmp(argv[i], "--sizes") == 0 && i + 1 < argc) {
            cfg.num_sizes = parse_int_list(argv[++i], cfg.sizes, MAX_LIST_ITEMS);
            sizes_provided = 1;
        } else if (strcmp(argv[i], "--reps") == 0 && i + 1 < argc) {
            cfg.reps = atoi(argv[++i]);
        } else if (strcmp(argv[i], "--seed") == 0 && i + 1 < argc) {
            cfg.seed = strtoull(argv[++i], NULL, 10);
        } else if (strcmp(argv[i], "--max-depth") == 0 && i + 1 < argc) {
            cfg.max_depth = atoi(argv[++i]);
        } else if (strcmp(argv[i], "--profile") == 0 && i + 1 < argc) {
            cfg.profile_filter = argv[++i];
        } else if (strcmp(argv[i], "--input") == 0 && i + 1 < argc) {
            cfg.input_path = argv[++i];
        } else if (strcmp(argv[i], "--output") == 0 && i + 1 < argc) {
            cfg.output_path = argv[++i];
        } else if (strcmp(argv[i], "--csv") == 0 && i + 1 < argc) {
            cfg.csv_out = argv[++i];
        } else if (strcmp(argv[i], "--raw-csv") == 0 && i + 1 < argc) {
            cfg.raw_csv_out = argv[++i];
        } else if (strcmp(argv[i], "--size") == 0 && i + 1 < argc) {
            cfg.gen_size = atoi(argv[++i]);
        } else {
            fprintf(stderr, "Opcao desconhecida: %s\n", argv[i]);
            print_usage(argv[0]);
            return 1;
        }
    }

    if (cfg.reps < 1) cfg.reps = 1;
    if (cfg.M < 2) cfg.M = 2;

    if (!sizes_provided) {
        if (strcmp(cfg.mode, "calibrate") == 0) {
            /* Tamanhos independentes para calibracao */
            int def_cal[] = {2000, 15000, 30000};
            cfg.num_sizes = 3;
            for (int i = 0; i < 3; i++) cfg.sizes[i] = def_cal[i];
        } else {
            /* Tamanhos sugeridos no enunciado para o benchmark final */
            int def_bench[] = {1000, 5000, 10000, 50000};
            cfg.num_sizes = 4;
            for (int i = 0; i < 4; i++) cfg.sizes[i] = def_bench[i];
        }
    }

    if (!m_list_provided) {
        int def_m[] = {5, 10, 15, 20, 30, 50, 75, 100};
        cfg.num_m = 8;
        for (int i = 0; i < 8; i++) cfg.m_list[i] = def_m[i];
    }

    if (strcmp(cfg.mode, "calibrate") == 0) {
        return run_calibrate(&cfg);
    } else if (strcmp(cfg.mode, "benchmark") == 0) {
        return run_benchmark(&cfg);
    } else if (strcmp(cfg.mode, "file") == 0) {
        return run_file_mode(&cfg);
    } else if (strcmp(cfg.mode, "generate") == 0) {
        return run_generate_mode(&cfg);
    } else if (strcmp(cfg.mode, "demo") == 0) {
        return run_demo_mode(&cfg);
    } else {
        fprintf(stderr, "Modo desconhecido: %s\n", cfg.mode);
        print_usage(argv[0]);
        return 1;
    }
}
