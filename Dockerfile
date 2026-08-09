FROM ubuntu:22.04

RUN apt-get update \
    && apt-get install -y --no-install-recommends gcc libc6-dev \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app
COPY tcp/server.c tcp/client.c ./

RUN gcc -Wall -Wextra -std=gnu11 server.c -o server \
    && gcc -Wall -Wextra -std=gnu11 client.c -o client

EXPOSE 1738

CMD ["./server"]