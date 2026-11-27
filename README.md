# Estudo Comparativo de Versões do Quicksort (PAA)

Repositório da entrega prática da disciplina **Projeto e Análise de Algoritmos (Prof. João Pedro Santos)** — estudo empírico e teórico comparando três versões do algoritmo **Quicksort** implementadas em **C11**.

---

## 1. Estrutura do Projeto

```text
quicksort-estudo-comparativo/
├── README.md                     # Este documento
├── Makefile                      # Compilação e execução em Linux/macOS/MinGW
├── build.ps1                     # Script PowerShell para compilar e rodar no Windows
├── src/
│   ├── metrics.h                 # Struct de métricas, convenções e timer de alta resolução
│   ├── quicksort.h / .c          # As 3 versões do Quicksort, Insertion Sort e validação
│   ├── generator.h / .c          # PRNG determinístico (xorshift64*), 5 perfis e I/O de arquivos
│   └── main.c                    # CLI completo (calibrate, benchmark, file, generate, demo)
├── scripts/
│   └── gerar_graficos.py         # Gera gráficos (300 DPI) e tabelas resumo a partir dos CSVs
├── dados/
│   ├── calibracao_M.csv          # Dados experimentais da busca de M (conjunto independente)
│   ├── resultados_benchmark.csv  # Resultados agregados (média e desvio-padrão) do benchmark final
│   ├── resultados_brutos.csv     # Dados de cada repetição individual (10 repetições)
│   ├── resumo_tabelas.md         # Tabelas em Markdown prontas para consulta e artigo
│   └── entradas_exemplo/         # Arquivos texto de exemplo para testar o modo --mode file
└── graficos/
    ├── calibracao_M.png          # Tempo médio e agregado em função de M
    ├── tempo_por_perfil.png      # Tempo médio vs N nos perfis aleatório, ordenado, inverso e repetidos
    ├── pior_caso_tempo.png       # Comparação no pior caso (escala linear e logarítmica)
    ├── operacoes_comparativo.png # Comparações e movimentações médias por perfil (escala log)
    └── profundidade_pior_caso.png# Profundidade máxima de recursão no pior caso
```

---

## 2. Implementações Obrigatórias (Comparação Controlada)

Todas as versões ordenam vetores de `int` em **ordem crescente** e utilizam o **particionamento de Hoare**, que além de realizar menos trocas que Lomuto, mantém partições equilibradas na presença de muitos elementos repetidos:

1. **Quicksort tradicional (`tradicional`)**: implementação recursiva utilizando como pivô o **elemento central** do subvetor (`arr[low + (high - low) / 2]`).
2. **Quicksort híbrido (`hibrido`)**: mantém **exatamente a mesma política de escolha de pivô** da versão tradicional (elemento central) para garantir comparação controlada, delegando subvetores com tamanho `< M` ao **Insertion Sort**.
3. **Quicksort híbrido com mediana de três (`hibrido_mediana3`)**: mantém a estratégia híbrida (`tamanho < M` usa Insertion Sort), alterando apenas a política de escolha do pivô para a **mediana entre o primeiro (`arr[low]`), o central (`arr[mid]`) e o último (`arr[high]`) elemento** do subvetor.

---

## 3. Perfis de Massa de Teste

O gerador utiliza um PRNG próprio determinístico (`xorshift64*`), garantindo reprodutibilidade idêntica entre Windows, Linux e macOS:

- **`aleatorio`**: inteiros uniformemente distribuídos em `[0, 10*N - 1]`.
- **`ordenado`**: sequência já ordenada `0, 1, ..., N - 1`.
- **`inverso`**: sequência em ordem decrescente `N - 1, N - 2, ..., 0`.
- **`repetidos`**: muitos valores repetidos (apenas 10 valores distintos em `[0, 9]`).
- **`pior_caso`**: entrada determinística construída especificamente para provocar o **pior caso da versão tradicional (pivô central)**. Partindo de `[0, 1, ..., N - 1]`, o gerador realiza as trocas reversas `swap(arr[k], arr[mid(k, N-1)])` para `k = N - 2` até `0`. Assim, a cada chamada recursiva do particionamento de Hoare com pivô central, `arr[mid]` é sempre o menor elemento do subvetor restante, forçando partições degeneradas `(1, k - 1)`, profundidade de recursão $N$ e complexidade $\Theta(N^2)$ tanto em `tradicional` quanto em `hibrido`. A versão `hibrido_mediana3` evita esse pior caso e mantém comportamento $O(N \log N)$.

---

## 4. Métricas, Convenções e Procedimentos

- **Tempo de execução (`ms`)**: medido exclusivamente durante a chamada de ordenação (excluindo geração de dados, cópia de vetores e validação), usando `QueryPerformanceCounter` no Windows e `clock_gettime(CLOCK_MONOTONIC)` em sistemas POSIX.
- **Comparações (`comparacoes`)**: contabiliza toda comparação entre valores de elementos do vetor (`arr[i] < pivo`, `arr[j] > pivo`, comparações da mediana de três e `arr[j] > chave` no Insertion Sort). Comparações apenas de índices não são contadas.
- **Movimentações (`movimentacoes`)**: contabiliza escritas/atribuições de elementos do vetor:
  - Cada troca (`swap`) contabiliza **3 movimentações** (`tmp = a; a = b; b = tmp`).
  - No Insertion Sort, cada iteração externa contabiliza **1 movimentação** ao salvar a chave, **1 movimentação** por deslocamento e **1 movimentação** na inserção final.
- **Profundidade máxima (`profundidade_max`)**: maior profundidade atingida pela pilha de recursão.
- **Cópias idênticas e validação**: em cada repetição, um único vetor original é gerado e as três versões recebem cópias idênticas via `memcpy`. Após cada execução, o programa verifica automaticamente se a saída está ordenada (`is_sorted_asc`) e se a soma e o XOR dos elementos foram preservados (`array_checksum`).

---

## 5. Compilação e Execução

### Pré-requisitos
- Compilador C11 (`gcc`, `clang` ou `python -m ziglang cc`).
- Python 3 com `pandas` e `matplotlib` (apenas para regenerar os gráficos).

### Compilando no Linux / macOS / MinGW
```bash
make
# ou diretamente:
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic src/main.c src/quicksort.c src/generator.c -o quicksort_exp -lm
```

### Compilando no Windows (PowerShell)
O script `build.ps1` detecta automaticamente `gcc`, `clang` ou `ziglang`:
```powershell
.\build.ps1 -Action build
```

---

## 6. Reprodução Completa dos Experimentos

O programa permite reproduzir todos os testes via linha de comando **sem nenhuma alteração no código-fonte**:

### 1) Calibração empírica do limiar $M$ (conjunto independente)
Usa tamanhos (`2000, 15000, 30000`) e sementes (`90042+`) independentes do benchmark final:
```bash
./quicksort_exp --mode calibrate --reps 10 --m-list 5,10,15,20,30,50,75,100 --sizes 2000,15000,30000 --csv dados/calibracao_M.csv
```
*(No Windows: `.\build.ps1 -Action calibrate`)*

### 2) Benchmark comparativo final ($M = 50$, 10 repetições)
```bash
./quicksort_exp --mode benchmark --m 50 --reps 10 --sizes 1000,5000,10000,50000 --seed 42 --csv dados/resultados_benchmark.csv --raw-csv dados/resultados_brutos.csv
```
*(No Windows: `.\build.ps1 -Action benchmark`)*

### 3) Gerar gráficos e tabelas resumo
```bash
python scripts/gerar_graficos.py
```

*(Para executar tudo de uma vez no Windows: `.\build.ps1 -Action all`)*

---

## 7. Guia Rápido para a Defesa Prática

### Demonstração ao vivo das 3 versões
```bash
./quicksort_exp --mode demo --m 50
```

### Executar uma massa de teste fornecida pelo professor
Aceita qualquer arquivo texto contendo inteiros separados por espaço, quebra de linha ou vírgula:
```bash
./quicksort_exp --mode file --input caminho/para/arquivo.txt --m 50 --reps 5
```
Para salvar também o vetor ordenado em disco:
```bash
./quicksort_exp --mode file --input dados/entradas_exemplo/pior_caso_1000.txt --output saida_ordenada.txt --m 50 --reps 5
```

### Gerar um arquivo de teste avulso
```bash
./quicksort_exp --mode generate --profile pior_caso --size 5000 --seed 123 --output dados/entradas_exemplo/pior_caso_5000.txt
```

---

## 8. Ambiente Experimental e Síntese dos Resultados

- **Sistema Operacional**: Windows 11 (x86_64)
- **Processador**: Intel64 Family 6 Model 186 Stepping 3 (GenuineIntel)
- **Compilador**: Clang 22.1.8 (`zig cc`, target `x86_64-unknown-windows-gnu`)
- **Flags de compilação**: `-std=c11 -O2 -Wall -Wextra -Wpedantic -lm`

### Principais achados (dados completos em `dados/resumo_tabelas.md`)
1. **Calibração de $M$**: entre os valores avaliados (`5, 10, 15, 20, 30, 50, 75, 100`), o tempo agregado caiu de **3,47 ms** ($M=5$) até **2,70 ms** ($M=50$) e **2,66 ms** ($M=75$), voltando a subir em $M=100$ (**2,67 ms**) com forte aumento de comparações. Adotou-se **$M = 50$**, que entrega ganho consistente de tempo (melhor entre o conjunto sugerido `{5, 10, 20, 30, 50}`) sem inflar excessivamente as comparações do Insertion Sort.
2. **Perfis regulares ($N = 50\,000$)**:
   - `aleatorio`: `hibrido` (**1,96 ms**) foi **~25% mais rápido** que `tradicional` (**2,60 ms**); `hibrido_mediana3` (**1,99 ms**) reduziu comparações em ~4,4% sobre `hibrido`, com tempo equivalente.
   - `ordenado` e `inverso`: `hibrido` e `hibrido_mediana3` foram **~2,3× mais rápidos** que `tradicional` (~0,15 ms vs ~0,37 ms em `ordenado`), pois o Insertion Sort em subvetores pequenos já ordenados atua em $O(M)$.
   - `repetidos`: graças ao particionamento de Hoare, todas as versões permaneceram $O(N \log N)$, com `hibrido` reduzindo o tempo em **~22%** (0,75 ms vs 0,97 ms).
3. **Pior caso (`pior_caso`, $N = 50\,000$)**:
   - `tradicional`: **239,95 ms**, **1.250.124.996 comparações** ($\approx N^2/2$), profundidade **50.000**.
   - `hibrido`: **227,96 ms**, **1.250.124.109 comparações**, profundidade **49.952** — comprovando que a hibridização sozinha **não corrige** uma escolha ruim de pivô.
   - `hibrido_mediana3`: **0,51 ms** (**~470× mais rápido**), **738.579 comparações** (**~1.693× menos comparações**) e profundidade máxima **29** ($O(\log N)$).
