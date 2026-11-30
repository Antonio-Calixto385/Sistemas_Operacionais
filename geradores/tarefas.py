import csv
import random
import sys


def arg(name, default=None):
    if name not in sys.argv:
        return default
    return sys.argv[sys.argv.index(name) + 1]


cenario = arg("--cenario")
n = int(arg("--n", "10"))
random.seed(4)

if cenario == "A":
    tarefas = [("T1", ["A", "B"], 100), ("T2", ["B", "A"], 150)]
elif cenario == "B":
    tarefas = [("T1", ["A", "B"], 100), ("T2", ["B", "A"], 150)]
else:
    recursos = ["A", "B", "C"]
    tarefas = []
    for i in range(n):
        quantidade = random.randint(1, 3)
        escolhidos = random.sample(recursos, quantidade)
        tarefas.append((f"T{i+1}", escolhidos, random.randint(10, 100)))

with open("entradas/tarefas.csv", "w", newline="", encoding="utf-8") as f:
    writer = csv.writer(f)
    writer.writerow(["id", "recursos", "tempo_uso_ms"])
    for id_, recursos, uso in tarefas:
        writer.writerow([id_, ";".join(recursos), uso])

with open("entradas/recursos.csv", "w", newline="", encoding="utf-8") as f:
    writer = csv.writer(f)
    writer.writerow(["recurso", "quantidade"])
    writer.writerow(["A", 1])
    writer.writerow(["B", 1])
    writer.writerow(["C", 2])
