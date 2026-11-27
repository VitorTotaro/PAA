param(
    [ValidateSet("build", "calibrate", "benchmark", "demo", "all")]
    [string]$Action = "build",
    [int]$M = 50,
    [int]$Reps = 10
)

$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent $MyInvocation.MyCommand.Path
Set-Location $Root

$Srcs = @("src/main.c", "src/quicksort.c", "src/generator.c")
$OutExe = "quicksort_exp.exe"

function Build-Project {
    New-Item -ItemType Directory -Force -Path "dados", "dados/entradas_exemplo", "graficos" | Out-Null

    if (Get-Command gcc -ErrorAction SilentlyContinue) {
        Write-Host "[Compilando com gcc -O2]" -ForegroundColor Cyan
        & gcc -std=c11 -O2 -Wall -Wextra -Wpedantic @Srcs -o $OutExe -lm
    } elseif (Get-Command clang -ErrorAction SilentlyContinue) {
        Write-Host "[Compilando com clang -O2]" -ForegroundColor Cyan
        & clang -std=c11 -O2 -Wall -Wextra -Wpedantic @Srcs -o $OutExe -lm
    } elseif (python -c "import ziglang" 2>$null; $LASTEXITCODE -eq 0) {
        Write-Host "[Compilando com zig cc (Clang) -O2]" -ForegroundColor Cyan
        & python -m ziglang cc -std=c11 -O2 -Wall -Wextra -Wpedantic @Srcs -o $OutExe -lm
    } else {
        throw "Nenhum compilador C encontrado (gcc, clang ou ziglang). Instale MinGW/GCC ou execute 'pip install ziglang'."
    }
    Write-Host "Compilacao concluida: $OutExe" -ForegroundColor Green
}

Build-Project

switch ($Action) {
    "calibrate" {
        & ".\$OutExe" --mode calibrate --reps $Reps --m-list 5,10,15,20,30,50,75,100 --sizes 2000,15000,30000 --csv dados/calibracao_M.csv
    }
    "benchmark" {
        & ".\$OutExe" --mode benchmark --m $M --reps $Reps --sizes 1000,5000,10000,50000 --seed 42 --csv dados/resultados_benchmark.csv --raw-csv dados/resultados_brutos.csv
    }
    "demo" {
        & ".\$OutExe" --mode demo --m $M
    }
    "all" {
        & ".\$OutExe" --mode calibrate --reps $Reps --m-list 5,10,15,20,30,50,75,100 --sizes 2000,15000,30000 --csv dados/calibracao_M.csv
        & ".\$OutExe" --mode benchmark --m $M --reps $Reps --sizes 1000,5000,10000,50000 --seed 42 --csv dados/resultados_benchmark.csv --raw-csv dados/resultados_brutos.csv
        if (Get-Command python -ErrorAction SilentlyContinue) {
            & python scripts/gerar_graficos.py
        }
    }
}
