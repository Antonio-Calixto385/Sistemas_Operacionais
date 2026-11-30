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


os.makedirs("resultados", exist_ok=True)
for path in glob.glob("resultados/threads.csv"):
    names, acquisitions = aquisicoes_por_thread(path)
    plt.figure(figsize=(8, 4))
    plt.bar(names, acquisitions)
    plt.xlabel("Thread")
    plt.ylabel("Aquisições")
    plt.title("Aquisições por thread")
    plt.tight_layout()
    plt.savefig("resultados/aquisicoes_por_thread.png")

    waits = []
    with open(path, newline="", encoding="utf-8") as f:
        for row in csv.DictReader(f):
            waits.append(float(row["espera_max_ms"]))
    plt.figure(figsize=(8, 4))
    plt.bar(names, waits)
    plt.xlabel("Thread")
    plt.ylabel("Máxima espera (ms)")
    plt.title("Máxima espera por thread")
    plt.tight_layout()
    plt.savefig("resultados/espera_max_por_thread.png")
