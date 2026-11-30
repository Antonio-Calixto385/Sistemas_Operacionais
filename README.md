# Sistemas Operacionais II - Grupo 4

## Integrantes

- Amanda Barbosa Ferreira Agapito
- Arthur Cardoso Marques
- Matheus Silva Pains
- Antonio Calixto da Silva
- Jennifer Vitória da Silva Peixoto

## Construção

```bash
docker build -t grupo4-sistemas-operacionais .
docker run --rm --cpus=2 -v "${PWD}/entradas:/app/entradas" -v "${PWD}/resultados:/app/resultados" grupo4-sistemas-operacionais
```

Dentro do container:

```bash
python3 geradores/tarefas.py --cenario A
./deadlock entradas/recursos.csv entradas/tarefas.csv --estrategia solicitacao --barreira --timeout 5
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

Cada configuração da Parte B deve repetir a execução cinco vezes. Use os scripts de automação fornecidos em `scripts/` para coletar médias e desvio padrão.
