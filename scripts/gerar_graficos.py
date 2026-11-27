"""
Script para gerar graficos de alta resolucao (300 DPI) e tabelas resumo
a partir dos arquivos CSV produzidos pelo experimento em C.

Uso:
    python scripts/gerar_graficos.py
"""

from pathlib import Path
import pandas as pd
import matplotlib.pyplot as plt
import numpy as np

ROOT = Path(__file__).resolve().parent.parent
DADOS_DIR = ROOT / "dados"
GRAFICOS_DIR = ROOT / "graficos"
GRAFICOS_DIR.mkdir(parents=True, exist_ok=True)

plt.rcParams.update({
    "figure.dpi": 150,
    "savefig.dpi": 300,
    "font.size": 10,
    "axes.titlesize": 11,
    "axes.labelsize": 10,
    "legend.fontsize": 9,
    "axes.grid": True,
    "grid.alpha": 0.3,
})

ALGO_LABELS = {
    "tradicional": "Tradicional (pivô central)",
    "hibrido": "Híbrido (pivô central + Insertion)",
    "hibrido_mediana3": "Híbrido + Mediana de Três",
}

ALGO_COLORS = {
    "tradicional": "#d62728",
    "hibrido": "#1f77b4",
    "hibrido_mediana3": "#2ca02c",
}

ALGO_MARKERS = {
    "tradicional": "o",
    "hibrido": "s",
    "hibrido_mediana3": "^",
}

PERFIL_LABELS = {
    "aleatorio": "Aleatório",
    "ordenado": "Já ordenado",
    "inverso": "Ordem inversa",
    "repetidos": "Muitos repetidos",
    "pior_caso": "Pior caso (pivô central)",
}


def plot_calibracao():
    csv_path = DADOS_DIR / "calibracao_M.csv"
    if not csv_path.exists():
        print(f"Aviso: {csv_path} nao encontrado, pulando grafico de calibracao.")
        return

    df = pd.read_csv(csv_path)
    max_n = df["tamanho"].max()
    sub = df[df["tamanho"] == max_n]

    fig, axes = plt.subplots(1, 2, figsize=(12, 4.5))

    # Painel esquerdo: tempo por perfil para o maior tamanho de calibracao
    ax = axes[0]
    for perfil, grp in sub.groupby("perfil"):
        grp = grp.sort_values("M")
        ax.errorbar(
            grp["M"],
            grp["tempo_medio_ms"],
            yerr=grp["tempo_desvio_ms"],
            marker="o",
            capsize=3,
            label=PERFIL_LABELS.get(perfil, perfil),
        )
    ax.set_title(f"Tempo médio por valor de M (N = {max_n:,})".replace(",", "."))
    ax.set_xlabel("Limiar M (Insertion Sort)")
    ax.set_ylabel("Tempo médio (ms)")
    ax.set_xticks(sorted(df["M"].unique()))
    ax.legend()

    # Painel direito: tempo agregado em todos os cenarios de calibracao
    ax2 = axes[1]
    agg = df.groupby("M", as_index=False)["tempo_medio_ms"].sum().sort_values("M")
    bars = ax2.bar(agg["M"].astype(str), agg["tempo_medio_ms"], color="#1f77b4", alpha=0.85)
    best_idx = agg["tempo_medio_ms"].idxmin()
    best_m = agg.loc[best_idx, "M"]
    for bar, m_val in zip(bars, agg["M"]):
        if m_val == best_m:
            bar.set_color("#2ca02c")
        ax2.text(
            bar.get_x() + bar.get_width() / 2,
            bar.get_height(),
            f"{bar.get_height():.2f}",
            ha="center",
            va="bottom",
            fontsize=8,
        )
    ax2.set_title(f"Tempo agregado na calibração (melhor: M = {best_m})")
    ax2.set_xlabel("Limiar M (Insertion Sort)")
    ax2.set_ylabel("Soma dos tempos médios (ms)")

    fig.tight_layout()
    out = GRAFICOS_DIR / "calibracao_M.png"
    fig.savefig(out, bbox_inches="tight")
    plt.close(fig)
    print(f"Gerado: {out}")


def plot_benchmark():
    csv_path = DADOS_DIR / "resultados_benchmark.csv"
    if not csv_path.exists():
        print(f"Aviso: {csv_path} nao encontrado, pulando graficos de benchmark.")
        return

    df = pd.read_csv(csv_path)
    df_ok = df[df["status"] == "OK"].copy()

    # 1. Grid 2x2 para os 4 perfis regulares
    perfis_reg = ["aleatorio", "ordenado", "inverso", "repetidos"]
    fig, axes = plt.subplots(2, 2, figsize=(12, 8.5))
    for ax, perfil in zip(axes.flat, perfis_reg):
        sub = df_ok[df_ok["perfil"] == perfil]
        for algo in ["tradicional", "hibrido", "hibrido_mediana3"]:
            g = sub[sub["algoritmo"] == algo].sort_values("tamanho")
            if g.empty:
                continue
            ax.errorbar(
                g["tamanho"],
                g["tempo_medio_ms"],
                yerr=g["tempo_desvio_ms"],
                label=ALGO_LABELS[algo],
                color=ALGO_COLORS[algo],
                marker=ALGO_MARKERS[algo],
                capsize=3,
                linewidth=1.8,
            )
        ax.set_title(PERFIL_LABELS[perfil])
        ax.set_xlabel("Tamanho do vetor (N)")
        ax.set_ylabel("Tempo médio (ms)")
        ax.legend()

    fig.suptitle("Comparação de Tempo de Execução por Perfil de Entrada", fontsize=13, y=1.01)
    fig.tight_layout()
    out1 = GRAFICOS_DIR / "tempo_por_perfil.png"
    fig.savefig(out1, bbox_inches="tight")
    plt.close(fig)
    print(f"Gerado: {out1}")

    # 2. Pior caso: escala linear e logaritmica
    sub_pc = df_ok[df_ok["perfil"] == "pior_caso"]
    if not sub_pc.empty:
        fig, axes = plt.subplots(1, 2, figsize=(12, 4.6))
        for idx, scale in enumerate(["linear", "log"]):
            ax = axes[idx]
            for algo in ["tradicional", "hibrido", "hibrido_mediana3"]:
                g = sub_pc[sub_pc["algoritmo"] == algo].sort_values("tamanho")
                if g.empty:
                    continue
                ax.plot(
                    g["tamanho"],
                    g["tempo_medio_ms"],
                    label=ALGO_LABELS[algo],
                    color=ALGO_COLORS[algo],
                    marker=ALGO_MARKERS[algo],
                    linewidth=2.0,
                )
            ax.set_yscale(scale)
            ax.set_title(f"Pior caso (pivô central) — escala {'linear' if scale == 'linear' else 'logarítmica'}")
            ax.set_xlabel("Tamanho do vetor (N)")
            ax.set_ylabel("Tempo médio (ms)")
            ax.legend()
        fig.tight_layout()
        out2 = GRAFICOS_DIR / "pior_caso_tempo.png"
        fig.savefig(out2, bbox_inches="tight")
        plt.close(fig)
        print(f"Gerado: {out2}")

    # 3. Comparacoes e Movimentacoes para N=10000 (onde todos os perfis completam sem stack overflow)
    target_n = 10000 if 10000 in df_ok["tamanho"].values else df_ok["tamanho"].max()
    sub_n = df_ok[df_ok["tamanho"] == target_n]
    perfis_all = ["aleatorio", "ordenado", "inverso", "repetidos", "pior_caso"]
    algos = ["tradicional", "hibrido", "hibrido_mediana3"]

    fig, axes = plt.subplots(1, 2, figsize=(13, 4.8))
    x = np.arange(len(perfis_all))
    width = 0.25

    for metric_idx, (col, titulo) in enumerate([
        ("comparacoes_media", f"Comparações médias (N = {target_n:,}, escala log)".replace(",", ".")),
        ("movimentacoes_media", f"Movimentações médias (N = {target_n:,}, escala log)".replace(",", ".")),
    ]):
        ax = axes[metric_idx]
        for i, algo in enumerate(algos):
            vals = []
            for p in perfis_all:
                row = sub_n[(sub_n["perfil"] == p) & (sub_n["algoritmo"] == algo)]
                vals.append(row[col].values[0] if not row.empty else np.nan)
            ax.bar(
                x + (i - 1) * width,
                vals,
                width=width,
                label=ALGO_LABELS[algo],
                color=ALGO_COLORS[algo],
                alpha=0.88,
            )
        ax.set_yscale("log")
        ax.set_xticks(x)
        ax.set_xticklabels([PERFIL_LABELS[p] for p in perfis_all], rotation=18, ha="right")
        ax.set_title(titulo)
        ax.set_ylabel("Quantidade de operações (log)")
        ax.legend()

    fig.tight_layout()
    out3 = GRAFICOS_DIR / "operacoes_comparativo.png"
    fig.savefig(out3, bbox_inches="tight")
    plt.close(fig)
    print(f"Gerado: {out3}")

    # 4. Profundidade maxima de recursao no pior caso
    if not sub_pc.empty:
        fig, ax = plt.subplots(figsize=(7.5, 4.5))
        for algo in algos:
            g = sub_pc[sub_pc["algoritmo"] == algo].sort_values("tamanho")
            if g.empty:
                continue
            ax.plot(
                g["tamanho"],
                g["profundidade_max"],
                label=ALGO_LABELS[algo],
                color=ALGO_COLORS[algo],
                marker=ALGO_MARKERS[algo],
                linewidth=2.0,
            )
        ax.set_yscale("log")
        ax.set_title("Profundidade Máxima de Recursão no Pior Caso (escala log)")
        ax.set_xlabel("Tamanho do vetor (N)")
        ax.set_ylabel("Profundidade máxima da pilha (chamadas)")
        ax.legend()
        fig.tight_layout()
        out4 = GRAFICOS_DIR / "profundidade_pior_caso.png"
        fig.savefig(out4, bbox_inches="tight")
        plt.close(fig)
        print(f"Gerado: {out4}")

    # 5. Tabela resumo em Markdown
    md_lines = [
        "# Resumo dos Resultados Experimentais\n",
        "## Benchmark Comparativo (média das repetições)\n",
        "| Perfil | N | Algoritmo | M | Tempo médio (ms) | Desvio (ms) | Comparações | Movimentações | Prof. Máx | Status |",
        "|---|---:|---|---:|---:|---:|---:|---:|---:|---|",
    ]
    for _, r in df.iterrows():
        md_lines.append(
            f"| {r['perfil']} | {int(r['tamanho'])} | {r['algoritmo']} | {int(r['M'])} | "
            f"{r['tempo_medio_ms']:.4f} | {r['tempo_desvio_ms']:.4f} | "
            f"{r['comparacoes_media']:,.1f} | {r['movimentacoes_media']:,.1f} | "
            f"{int(r['profundidade_max'])} | {r['status']} |"
        )
    resumo_path = DADOS_DIR / "resumo_tabelas.md"
    resumo_path.write_text("\n".join(md_lines) + "\n", encoding="utf-8")
    print(f"Gerado: {resumo_path}")


if __name__ == "__main__":
    plot_calibracao()
    plot_benchmark()
