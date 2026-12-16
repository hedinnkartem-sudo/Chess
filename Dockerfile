FROM python:3.11-slim

RUN apt-get update && apt-get install -y --no-install-recommends \
    stockfish \
    && rm -rf /var/lib/apt/lists/*

RUN pip install --no-cache-dir berserk chess requests

WORKDIR /app

RUN printf 'import os, time, json, random, threading, http.server, socketserver, requests, berserk, chess, chess.engine\n\
\n\
def web():\n\
    with socketserver.TCPServer(("", 10000), http.server.SimpleHTTPRequestHandler) as httpd:\n\
        httpd.serve_forever()\n\
threading.Thread(target=web, daemon=True).start()\n\
\n\
token = os.environ["LICHESS_BOT_TOKEN"]\n\
session = berserk.TokenSession(token)\n\
client = berserk.Client(session=session)\n\
my_id = client.account.get()["id"]\n\
active_games = set()\n\
print(f"Connected to Lichess as {my_id}!")\n\
\n\
def play_game(game_id):\n\
    if game_id in active_games:\n\
        return\n\
    active_games.add(game_id)\n\
    engine = None\n\
    try:\n\
        engine = chess.engine.SimpleEngine.popen_uci("/usr/games/stockfish")\n\
        engine.configure({"Threads": 1, "Hash": 32, "Move Overhead": 1500})\n\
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
    except Exception as e:\n\
        print(f"Game {game_id} error: {e}")\n\
    finally:\n\
        active_games.discard(game_id)\n\
        if engine:\n\
            try:\n\
                engine.quit()\n\
            except Exception:\n\
                pass\n\
\n\
def get_bots():\n\
    bots = []\n\
    try:\n\
        with requests.get("https://lichess.org", stream=True, timeout=10) as r:\n\
            for line in r.iter_lines():\n\
                if line:\n\
                    data = json.loads(line.decode("utf-8"))\n\
                    if data.get("id") and data["id"] != my_id:\n\
                        bots.append(data["id"])\n\
                    if len(bots) >= 35:\n\
                        break\n\
    except Exception as e:\n\
        print(f"Fetch bots error: {e}")\n\
    return bots\n\
\n\
def matchmaking():\n\
    time.sleep(10)\n\
    while True:\n\
        if len(active_games) == 0:\n\
            bots = get_bots()\n\
            if bots:\n\
                target = random.choice(bots)\n\
                try:\n\
                    client.challenges.create(target, rated=True, clock_limit=180, clock_increment=0, variant="standard")\n\
                    print(f"Challenged {target}")\n\
                except Exception as e:\n\
                    print(f"Challenge error: {e}")\n\
        time.sleep(25)\n\
\n\
threading.Thread(target=matchmaking, daemon=True).start()\n\
\n\
while True:\n\
    try:\n\
        for event in client.bots.stream_incoming_events():\n\
            if event["type"] == "challenge":\n\
                ch = event["challenge"]\n\
                if ch["variant"]["key"] == "standard" and ch["speed"] in ["bullet", "blitz", "rapid"] and len(active_games) < 2:\n\
                    try:\n\
                        client.bots.accept_challenge(ch["id"])\n\
                    except Exception:\n\
                        pass\n\
            elif event["type"] == "gameStart":\n\
                threading.Thread(target=play_game, args=(event["game"]["id"],), daemon=True).start()\n\
    except Exception as e:\n\
        print(f"Stream disconnected, reconnecting: {e}")\n\
        time.sleep(5)\n' > bot.py

CMD ["python3", "-u", "bot.py"]
