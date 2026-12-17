FROM python:3.11-slim

RUN apt-get update && apt-get install -y --no-install-recommends \
    stockfish \
    && rm -rf /var/lib/apt/lists/*

RUN pip install --no-cache-dir berserk chess requests

WORKDIR /app

RUN printf 'import os, time, random, threading, http.server, socketserver, requests, berserk, chess, chess.engine\n\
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
TB_HOST = "tablebase." + "lichess.ovh"\n\
EXP_HOST = "explorer." + "lichess.ovh"\n\
\n\
def get_book_move(board):\n\
    if board.ply() >= 14:\n\
        return None\n\
    try:\n\
        r = requests.get(f"https://{EXP_HOST}/masters", params={"fen": board.fen(), "topGames": 0, "recentGames": 0}, timeout=1.2)\n\
        if r.status_code == 200:\n\
            moves = [m for m in r.json().get("moves", []) if (m.get("white", 0) + m.get("draws", 0) + m.get("black", 0)) >= 5]\n\
            if moves:\n\
                weights = [m["white"] + m["draws"] + m["black"] for m in moves[:4]]\n\
                chosen = random.choices(moves[:4], weights=weights, k=1)[0]\n\
                return chosen["uci"]\n\
    except Exception:\n\
        pass\n\
    return None\n\
\n\
def get_syzygy_move(board):\n\
    if len(board.piece_map()) > 7:\n\
        return None\n\
    try:\n\
        r = requests.get(f"https://{TB_HOST}/standard", params={"fen": board.fen()}, timeout=1.5)\n\
        if r.status_code == 200:\n\
            moves = r.json().get("moves", [])\n\
            if moves:\n\
                return moves[0]["uci"]\n\
    except Exception:\n\
        pass\n\
    return None\n\
\n\
def play_game(game_id):\n\
    if game_id in active_games:\n\
        return\n\
    active_games.add(game_id)\n\
    engine = chess.engine.SimpleEngine.popen_uci("/usr/games/stockfish")\n\
    engine.configure({"Threads": 1, "Hash": 32, "Move Overhead": 1000})\n\
    is_white = None\n\
    try:\n\
        while True:\n\
            try:\n\
                for event in client.bots.stream_game_state(game_id):\n\
                    if event["type"] == "gameFull":\n\
                        is_white = (event["white"].get("id") == my_id)\n\
                        state = event["state"]\n\
                    elif event["type"] == "gameState":\n\
                        state = event\n\
                    else:\n\
                        continue\n\
                    if state.get("status") != "started":\n\
                        return\n\
                    board = chess.Board()\n\
                    for m in state["moves"].split():\n\
                        board.push_uci(m)\n\
                    if not board.is_game_over() and board.turn == is_white:\n\
                        move_uci = get_book_move(board) or get_syzygy_move(board)\n\
                        if not move_uci:\n\
                            wtime = state.get("wtime", 30000) / 1000.0\n\
                            btime = state.get("btime", 30000) / 1000.0\n\
                            my_time = wtime if is_white else btime\n\
                            pieces = len(board.piece_map())\n\
                            if pieces > 14 and my_time > 45:\n\
                                think = min(my_time / 18.0, 4.0)\n\
                            else:\n\
                                think = min(max(my_time / 25.0, 0.15), 2.2)\n\
                            res = engine.play(board, chess.engine.Limit(time=think))\n\
                            move_uci = res.move.uci()\n\
                        client.bots.make_move(game_id, move_uci)\n\
                break\n\
            except Exception:\n\
                time.sleep(1)\n\
    finally:\n\
        engine.quit()\n\
        active_games.discard(game_id)\n\
\n\
while True:\n\
    try:\n\
        for event in client.bots.stream_incoming_events():\n\
            if event["type"] == "challenge":\n\
                ch = event["challenge"]\n\
                if ch["variant"]["key"] == "standard" and ch["speed"] in ["bullet", "blitz", "rapid"]:\n\
                    client.bots.accept_challenge(ch["id"])\n\
            elif event["type"] == "gameStart":\n\
                threading.Thread(target=play_game, args=(event["game"]["id"],), daemon=True).start()\n\
    except Exception:\n\
        time.sleep(2)\n' > bot.py

CMD ["python3", "-u", "bot.py"]
