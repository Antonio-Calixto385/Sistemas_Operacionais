import csv
import json
import subprocess
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
IMAGEM_PADRAO = "grupo4-sistemas-operacionais"
NOME_CONTAINER = "grupo4_containerizacao"
COMANDO = ["./justica", "--estrategia", "semaforo", "--threads", "20", "--unidades", "1", "--duracao", "10"]


def container_rodando():
    estado = subprocess.run(
        ["docker", "inspect", "-f", "{{.State.Running}}", NOME_CONTAINER],
        capture_output=True, text=True,
    )
    return estado.returncode == 0 and estado.stdout.strip() == "true"


def rodar(cpus, repeticao, imagem, writer, arquivo_stats):
    subprocess.run(["docker", "rm", "-f", NOME_CONTAINER], capture_output=True)

    resultados_host = str(ROOT / "resultados")
    subprocess.run(
        [
            "docker", "run", "-d", "--name", NOME_CONTAINER,
            f"--cpus={cpus}", "-v", f"{resultados_host}:/app/resultados",
            imagem, *COMANDO,
        ],
        check=True, capture_output=True,
    )

    inspect = subprocess.run(
        ["docker", "inspect", NOME_CONTAINER], capture_output=True, text=True, check=True,
    )
    nano_cpus = json.loads(inspect.stdout)[0]["HostConfig"]["NanoCpus"]

    while container_rodando():
        stats = subprocess.run(
            ["docker", "stats", "--no-stream", "--format", "{{json .}}", NOME_CONTAINER],
            capture_output=True, text=True,
        )
        if stats.returncode == 0 and stats.stdout.strip():
            writer.writerow([cpus, repeticao, nano_cpus, int(time.time() * 1000), stats.stdout.strip()])
            arquivo_stats.flush()
        time.sleep(1)

    subprocess.run(["docker", "wait", NOME_CONTAINER], capture_output=True)
    subprocess.run(["docker", "rm", NOME_CONTAINER], capture_output=True)


def main():
    imagem = sys.argv[1] if len(sys.argv) > 1 else IMAGEM_PADRAO
    repeticoes = int(sys.argv[2]) if len(sys.argv) > 2 else 5

    (ROOT / "resultados").mkdir(parents=True, exist_ok=True)
    caminho_stats = ROOT / "resultados" / "docker_stats_containerizacao.csv"
    escrever_cabecalho = not caminho_stats.exists() or caminho_stats.stat().st_size == 0

    with caminho_stats.open("a", newline="", encoding="utf-8") as f:
        writer = csv.writer(f)
        if escrever_cabecalho:
            writer.writerow(["cpus", "repeticao", "nanocpus", "timestamp_ms", "stats_json"])
        for cpus in (1, 2):
            for repeticao in range(1, repeticoes + 1):
                print(f"--cpus={cpus} repeticao {repeticao}/{repeticoes}")
                rodar(cpus, repeticao, imagem, writer, f)


if __name__ == "__main__":
    main()
