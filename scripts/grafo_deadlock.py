import csv
import math
import os
import sys

import matplotlib.pyplot as plt


def ler_tabela(path):
    tarefas = []
    recursos = set()
    with open(path, newline="", encoding="utf-8") as f:
        for row in csv.DictReader(f):
            possui = [r for r in row["possui"].split(";") if r]
            aguarda = row["aguarda"] or None
            tarefas.append((row["tarefa"], possui, aguarda))
            recursos.update(possui)
            if aguarda:
                recursos.add(aguarda)
    return tarefas, sorted(recursos)


def posicionar(nomes, y):
    n = len(nomes)
    posicoes = {}
    for i, nome in enumerate(nomes):
        x = (i - (n - 1) / 2) * 2.5
        posicoes[nome] = (x, y)
    return posicoes


def desenhar_seta(ax, origem, destino, estilo):
    (x1, y1), (x2, y2) = origem, destino
    dx, dy = x2 - x1, y2 - y1
    comprimento = math.hypot(dx, dy)
    if comprimento == 0:
        return
    encolhe = 0.35
    x1e = x1 + dx / comprimento * encolhe
    y1e = y1 + dy / comprimento * encolhe
    x2e = x2 - dx / comprimento * encolhe
    y2e = y2 - dy / comprimento * encolhe
    ax.annotate(
        "",
        xy=(x2e, y2e),
        xytext=(x1e, y1e),
        arrowprops=dict(arrowstyle="->", color=estilo["cor"], lw=2, linestyle=estilo["linha"]),
    )


def desenhar(path_entrada, path_saida):
    tarefas, recursos = ler_tabela(path_entrada)
    nomes_tarefas = [t[0] for t in tarefas]
    pos_tarefas = posicionar(nomes_tarefas, y=1)
    pos_recursos = posicionar(recursos, y=0)

    fig, ax = plt.subplots(figsize=(8, 5))

    for nome, (x, y) in pos_tarefas.items():
        ax.scatter([x], [y], s=1800, marker="o", color="#4C72B0", zorder=3)
        ax.text(x, y, nome, ha="center", va="center", color="white", fontweight="bold", zorder=4)

    for nome, (x, y) in pos_recursos.items():
        ax.scatter([x], [y], s=1800, marker="s", color="#DD8452", zorder=3)
        ax.text(x, y, nome, ha="center", va="center", color="white", fontweight="bold", zorder=4)

    for tarefa, possui, aguarda in tarefas:
        for recurso in possui:
            desenhar_seta(ax, pos_recursos[recurso], pos_tarefas[tarefa], {"cor": "#2E7D32", "linha": "solid"})
        if aguarda:
            desenhar_seta(ax, pos_tarefas[tarefa], pos_recursos[aguarda], {"cor": "#C62828", "linha": "dashed"})

    ax.set_title("Grafo de alocação de recursos (cenário A, no timeout)")
    ax.set_xlim(-6, 6)
    ax.set_ylim(-0.6, 1.6)
    ax.axis("off")
    ax.plot([], [], color="#2E7D32", label="possui (recurso aloca tarefa)")
    ax.plot([], [], color="#C62828", linestyle="dashed", label="aguarda (tarefa solicita recurso)")
    ax.legend(loc="lower center", ncol=2, frameon=False)
    plt.tight_layout()
    plt.savefig(path_saida)
    plt.close()


if __name__ == "__main__":
    entrada = sys.argv[1] if len(sys.argv) > 1 else "resultados/tabela_estado.csv"
    saida = sys.argv[2] if len(sys.argv) > 2 else "resultados/grafo_alocacao_cenario_a.png"
    os.makedirs(os.path.dirname(saida) or ".", exist_ok=True)
    desenhar(entrada, saida)
