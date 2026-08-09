# Beej TCP Networking in Docker

A minimal TCP client/server example based on [Beej's Guide to Network Programming](https://beej.us/guide/bgnet/). The programs run in separate Docker containers and communicate over a user-defined Docker bridge network.

## Files

- `tcp/server.c` — listens on TCP port `1738` and sends a greeting to each client.
- `tcp/client.c` — resolves the server container name, connects, and prints the greeting.
- `Dockerfile` — compiles both C programs into one reusable image.

## Build

Start Docker Desktop, then run:

```bash
docker network create beej-net 2>/dev/null || true
docker build -t beej-network .
```

## Run

Start the server in the background:

```bash
docker run -d --rm \
  --name beej-server \
  --network beej-net \
  beej-network
```

Run the client on the same network. Docker DNS resolves `beej-server` to the server container's IP address:

```bash
docker run --rm \
  --network beej-net \
  beej-network \
  ./client beej-server
```

Expected client output:

```text
client: connecting to <server-container-ip>
client: connected to <server-container-ip>
client: received 'Hello from the Beej TCP server running in Docker!'
```

View the server output:

```bash
docker logs beej-server
```

Stop the server:

```bash
docker stop beej-server
```

Optionally remove the network after the demonstration:

```bash
docker network rm beej-net
```
