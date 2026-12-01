import csv
import statistics
import subprocess
import sys
import time
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]


def run(cmd, repetitions=5):
    times = []
    failures = []
    for repetition in range(1, repetitions + 1):
        started = time.monotonic()
        proc = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True)
        elapsed = time.monotonic() - started
        if proc.returncode not in (0, 2):
            failures.append((repetition, proc.returncode, proc.stderr.strip()))
            continue
        times.append(elapsed)
    if times:
        print(f"{' '.join(map(str, cmd))}: media={statistics.mean(times):.3f}s "
              f"dp={statistics.stdev(times) if len(times)>1 else 0:.3f}s")
    return times, failures


def registrar_falhas(failures):
    path = ROOT / "resultados" / "falhas_execucao.csv"
    exists = path.exists()
    with path.open("a", newline="", encoding="utf-8") as f:
        writer = csv.writer(f)
        if not exists:
            writer.writerow(["repeticao", "codigo", "motivo"])
        for repetition, code, reason in failures:
            writer.writerow([repetition, code, reason])


def main():
    repetitions = int(sys.argv[1]) if len(sys.argv) > 1 else 5
    configs = [
        ["./deadlock", "entradas/recursos.csv", "entradas/tarefas.csv",
         "--estrategia", "solicitacao", "--barreira", "--timeout", "5"],
        ["./deadlock", "entradas/recursos.csv", "entradas/tarefas.csv",
         "--estrategia", "global", "--timeout", "5"],
        ["./justica", "--estrategia", "semaforo", "--threads", "5",
         "--unidades", "1", "--duracao", "10"],
        ["./justica", "--estrategia", "fifo", "--threads", "5",
         "--unidades", "1", "--duracao", "10"],
        ["./justica", "--estrategia", "semaforo", "--threads", "20",
         "--unidades", "1", "--duracao", "10"],
        ["./justica", "--estrategia", "fifo", "--threads", "20",
         "--unidades", "1", "--duracao", "10"],
        ["./justica", "--estrategia", "semaforo", "--threads", "20",
         "--unidades", "2", "--duracao", "10"],
        ["./justica", "--estrategia", "fifo", "--threads", "20",
         "--unidades", "2", "--duracao", "10"],
    ]
    all_failures = []
    for cmd in configs:
        times, failures = run(cmd, repetitions)
        all_failures += failures
    registrar_falhas(all_failures)


if __name__ == "__main__":
    main()
