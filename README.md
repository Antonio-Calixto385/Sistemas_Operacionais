# Sistemas Operacionais II - Grupo 4

## Integrantes

- Amanda Barbosa Ferreira Agapito
- Arthur Cardoso Marques
- Matheus Silva Pains
- Antonio Calixto da Silva
- Jennifer Vitória da Silva Peixoto

## Construção

Baixando a imagem já publicada no [Docker Hub](https://hub.docker.com/r/arthurmarques0/so2):

```bash
docker pull arthurmarques0/so2:latest
docker run --rm -it --cpus=2 -v "${PWD}/entradas:/app/entradas" -v "${PWD}/resultados:/app/resultados" arthurmarques0/so2:latest
```

Ou construindo localmente:

```bash
docker build -t grupo4-sistemas-operacionais .
docker run --rm -it --cpus=2 -v "${PWD}/entradas:/app/entradas" -v "${PWD}/resultados:/app/resultados" grupo4-sistemas-operacionais
```

O `-it` abre um shell interativo dentro do container (o `CMD` da imagem é `/bin/bash`).

Dentro do container:

```bash
python3 geradores/tarefas.py --cenario A
./deadlock entradas/recursos.csv entradas/tarefas.csv --estrategia solicitacao --barreira --timeout 5
python3 scripts/grafo_deadlock.py
python3 geradores/tarefas.py --cenario B
./deadlock entradas/recursos.csv entradas/tarefas.csv --estrategia global --timeout 5
python3 geradores/tarefas.py --cenario C --n 10
./deadlock entradas/recursos.csv entradas/tarefas.csv --estrategia global --timeout 5
python3 geradores/tarefas.py --cenario D --n 50
./deadlock entradas/recursos.csv entradas/tarefas.csv --estrategia global --timeout 5

./justica --estrategia semaforo --threads 5 --unidades 1 --duracao 10
./justica --estrategia fifo --threads 5 --unidades 1 --duracao 10
./justica --estrategia semaforo --threads 20 --unidades 1 --duracao 10
./justica --estrategia fifo --threads 20 --unidades 1 --duracao 10
./justica --estrategia semaforo --threads 20 --unidades 2 --duracao 10
./justica --estrategia fifo --threads 20 --unidades 2 --duracao 10

python3 scripts/validar_grupo4.py resultados/eventos.csv resultados/ordem.csv
python3 scripts/graficos.py
```

`scripts/grafo_deadlock.py` lê `resultados/tabela_estado.csv` (gravado pelo `deadlock` no momento do timeout do cenário A) e desenha o grafo de alocação de recursos. `scripts/graficos.py` gera os dois gráficos de barras (aquisições e espera máxima) para cada uma das seis configurações da Parte B, já que cada execução do `justica` grava também um `threads.csv` identificado pelos seus parâmetros.

Cada configuração da Parte B deve repetir a execução cinco vezes. Use os scripts de automação fornecidos em `scripts/` para coletar médias e desvio padrão (`scripts/experimentos.py`).

## Experimento de containerização

Executado no host (fora do container), com a imagem já construída ou baixada:

```bash
python3 scripts/experimento_containerizacao.py grupo4-sistemas-operacionais
```

Roda `./justica --estrategia semaforo --threads 20 --unidades 1 --duracao 10` cinco vezes sob `--cpus=1` e cinco vezes sob `--cpus=2`, capturando `docker stats` a cada execução e o `HostConfig.NanoCpus` de cada container em `resultados/docker_stats_containerizacao.csv`.
