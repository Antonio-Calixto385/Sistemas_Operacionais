import json
import subprocess
import time
import csv
import sys
from pathlib import Path


container = sys.argv[1] if len(sys.argv) > 1 else "grupo4"
duration = int(sys.argv[2]) if len(sys.argv) > 2 else 10
path = Path("resultados") / "docker_stats.csv"
path.parent.mkdir(parents=True, exist_ok=True)

inspect = subprocess.run(
    ["docker", "inspect", container],
    capture_output=True, text=True, check=True
)
info = json.loads(inspect.stdout)[0]
nano_cpus = info["HostConfig"]["NanoCpus"]

with path.open("a", newline="", encoding="utf-8") as f:
    writer = csv.writer(f)
    writer.writerow(["container", "nanocpus", "timestamp_ms", "stats_json"])
    end = time.time() + duration
    while time.time() < end:
        proc = subprocess.run(
            ["docker", "stats", "--no-stream", "--format", "{{json .}}", container],
            capture_output=True, text=True
        )
        writer.writerow([container, nano_cpus, int(time.time()*1000), proc.stdout.strip()])
        f.flush()
        time.sleep(1)
