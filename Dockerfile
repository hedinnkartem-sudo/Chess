FROM python:3.11-slim

RUN apt-get update && apt-get install -y --no-install-recommends \
    stockfish \
    && rm -rf /var/lib/apt/lists/*

RUN pip install --no-cache-dir berserk chess

WORKDIR /app

RUN printf 'import os, threading, http.server, socketserver, berserk, chess, chess.engine\n\
\n\
def web():\n\
    with socketserver.TCPServer(("", 10000), http.server.SimpleHTTPRequestHandler) as httpd:\n\
        httpd.serve_forever()\n\
threading.Thread(target=web, daemon=True).start()\n\
\n\
token = os.environ["LICHESS_BOT_TOKEN"]\n\
session = berserk.TokenSession(token)\n\
client = berserk.Client(session=session)\n\
print("Connected to Lichess!")\n\
\n\
def play_game(game_id):\n\
    engine = chess.engine.SimpleEngine.popen_uci("/usr/games/stockfish")\n\
    engine.configure({"Threads": 1, "Hash": 128, "Move Overhead": 1500})\n\
    board = chess.Board()\n\
    my_id = client.account.get()["id"]\n\
    is_white = None\n\
    for event in client.bots.stream_game_state(game_id):\n\
        if event["type"] == "gameFull":\n\
            is_white = (event["white"].get("id") == my_id)\n\
            moves = event["state"]["moves"].split()\n\
        elif event["type"] == "gameState":\n\
            moves = event["moves"].split()\n\
        else:\n\
            continue\n\
        board = chess.Board()\n\
        for m in moves:\n\
            board.push_uci(m)\n\
        if not board.is_game_over() and board.turn == is_white:\n\
            res = engine.play(board, chess.engine.Limit(time=0.4))\n\
            try:\n\
                client.bots.make_move(game_id, res.move.uci())\n\
            except Exception:\n\
                pass\n\
    engine.quit()\n\
\n\
for event in client.bots.stream_incoming_events():\n\
    if event["type"] == "challenge":\n\
        ch = event["challenge"]\n\
        if ch["variant"]["key"] == "standard" and ch["speed"] in ["bullet", "blitz", "rapid"]:\n\
            client.bots.accept_challenge(ch["id"])\n\
    elif event["type"] == "gameStart":\n\
        threading.Thread(target=play_game, args=(event["game"]["id"],), daemon=True).start()\n' > bot.py

CMD ["python3", "-u", "bot.py"]
