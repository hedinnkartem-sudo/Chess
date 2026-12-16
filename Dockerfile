FROM python:3.11-slim

RUN apt-get update && apt-get install -y --no-install-recommends \
    git \
    stockfish \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app

ENV REPO="github.com"
RUN git clone --depth 1 "https://${REPO}" . && \
    pip install --no-cache-dir -r requirements.txt

RUN cp config.yml.default config.yml && \
    sed -i 's|dir: "./engines/"|dir: "/usr/games/"|g' config.yml && \
    sed -i 's|name: "engine_name"|name: "stockfish"|g' config.yml && \
    sed -i 's|move_overhead: 1000|move_overhead: 1500|g' config.yml && \
    sed -i 's|ponder: true|ponder: false|g' config.yml && \
    sed -i 's|# Hash: 256|Hash: 128|g' config.yml && \
    sed -i 's|# Threads: 2|Threads: 1|g' config.yml

CMD python3 -m http.server 10000 & python3 lichess-bot.py
