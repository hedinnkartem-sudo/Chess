FROM python:3.11-slim

RUN apt-get update && apt-get install -y --no-install-recommends \
    git \
    ca-certificates \
    stockfish \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app

RUN git clone --depth 1 https://github.com . && \
    pip install --no-cache-dir -r requirements.txt

RUN printf 'token: "ENV_TOKEN"\n\
url: "https://lichess.org"\n\
engine:\n\
  dir: "/usr/games/"\n\
  name: "stockfish"\n\
  protocol: "uci"\n\
  uci_options:\n\
    Move Overhead: 1500\n\
    Threads: 1\n\
    Hash: 128\n\
    Ponder: false\n\
challenge:\n\
  concurrency: 1\n\
  sort_by: "best"\n\
  accept_bot: true\n\
  only_bot: false\n\
  variants:\n\
    - standard\n\
  time_controls:\n\
    - bullet\n\
    - blitz\n\
    - rapid\n\
  modes:\n\
    - casual\n\
    - rated\n' > config.yml

CMD sed -i "s/ENV_TOKEN/$LICHESS_BOT_TOKEN/g" config.yml && python3 -m http.server 10000 & python3 lichess-bot.py
