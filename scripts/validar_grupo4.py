import csv
import os
import sys


def carregar_capacidades(path):
    capacidades = {}
    with open(path, newline="", encoding="utf-8") as f:
        for row in csv.DictReader(f):
            capacidades[row["recurso"]] = int(row["quantidade"])
    return capacidades


def validar_eventos(path, recursos_path="entradas/recursos.csv"):
    recursos = carregar_capacidades(recursos_path)
    ativos = {}
    with open(path, newline="", encoding="utf-8") as f:
        rows = list(csv.DictReader(f))
    for row in rows:
        if row["evento"] == "adquiriu":
            r = row["recurso"]
            chave = (r, row["tarefa"])
            ativos[chave] = True
        elif row["evento"] == "liberou":
            r = row["recurso"]
            chave = (r, row["tarefa"])
            ativos.pop(chave, None)
        alocados = {}
        for r, _ in ativos:
            alocados[r] = alocados.get(r, 0) + 1
        for r, quantidade in alocados.items():
            if quantidade > recursos[r]:
                raise RuntimeError(
                    f"Capacidade excedida: {r} tem {quantidade}/{recursos[r]} unidades"
                )
    print(f"Eventos válidos; nenhuma capacidade excedida: {path}")


def validar_fifo(path):
    solicitacoes = []
    aquisicoes = []
    with open(path, newline="", encoding="utf-8") as f:
        for row in csv.DictReader(f):
            if row["tipo"] == "solicitacao":
                solicitacoes.append(int(row["sequencia"]))
            else:
                aquisicoes.append(int(row["sequencia"]))
    if aquisicoes != sorted(aquisicoes):
        raise RuntimeError("Aquisições não seguem a ordem das solicitações")
    print("FIFO válido")


if __name__ == "__main__":
    if len(sys.argv) < 2:
        raise SystemExit("Uso: validar_grupo4.py eventos.csv [ordem.csv]")
    validar_eventos(sys.argv[1])
    if len(sys.argv) > 2:
        validar_fifo(sys.argv[2])
