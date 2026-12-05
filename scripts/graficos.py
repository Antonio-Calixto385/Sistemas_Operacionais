import csv
import glob
import os

import matplotlib.pyplot as plt


def aquisicoes_por_thread(path):
    names, values = [], []
    with open(path, newline="", encoding="utf-8") as f:
        for row in csv.DictReader(f):
            names.append(row["thread"])
            values.append(int(row["aquisicoes"]))
    return names, values


def espera_max_por_thread(path):
    names, values = [], []
    with open(path, newline="", encoding="utf-8") as f:
        for row in csv.DictReader(f):
            names.append(row["thread"])
            values.append(float(row["espera_max_ms"]))
    return names, values


os.makedirs("resultados", exist_ok=True)
for path in sorted(glob.glob("resultados/threads_*.csv")):
    tag = os.path.splitext(os.path.basename(path))[0].replace("threads_", "")

    names, acquisitions = aquisicoes_por_thread(path)
    plt.figure(figsize=(8, 4))
    plt.bar(names, acquisitions)
    plt.xlabel("Thread")
    plt.ylabel("Aquisições")
    plt.title(f"Aquisições por thread ({tag})")
    plt.tight_layout()
    plt.savefig(f"resultados/aquisicoes_por_thread_{tag}.png")
    plt.close()

    names, waits = espera_max_por_thread(path)
    plt.figure(figsize=(8, 4))
    plt.bar(names, waits)
    plt.xlabel("Thread")
    plt.ylabel("Máxima espera (ms)")
    plt.title(f"Máxima espera por thread ({tag})")
    plt.tight_layout()
    plt.savefig(f"resultados/espera_max_por_thread_{tag}.png")
    plt.close()
