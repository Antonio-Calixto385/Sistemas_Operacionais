FROM gcc:14
WORKDIR /app
RUN apt-get update && apt-get install -y python3 python3-pip && \
    pip3 install --break-system-packages matplotlib
COPY . /app
RUN mkdir -p entradas resultados tests geradores scripts && \
    gcc -O2 -Wall -Wextra -pthread src/deadlock.c -o deadlock && \
    gcc -O2 -Wall -Wextra -pthread src/justica.c -o justica
CMD ["/bin/bash"]
