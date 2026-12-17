FROM python:3.11-slim

RUN apt-get update && apt-get install -y --no-install-recommends \
    stockfish \
    && rm -rf /var/lib/apt/lists/*

RUN pip install --no-cache-dir berserk chess requests

WORKDIR /app

RUN cat << 'EOF' > bot.py
import os, time, json, random, threading, http.server, socketserver, requests, berserk, chess, chess.engine

def web():
    with socketserver.TCPServer(("", 10000), http.server.SimpleHTTPRequestHandler) as httpd:
        httpd.serve_forever()

threading.Thread(target=web, daemon=True).start()

token = os.environ["LICHESS_BOT_TOKEN"]
session = berserk.TokenSession(token)
client = berserk.Client(session=session)
my_id = client.account.get()["id"]
active_games = set()
recent_opponents = []

http = requests.Session()
TB_HOST = "tablebase.lichess.ovh"
EXP_HOST = "explorer.lichess.ovh"

def get_book_move(board):
    if board.ply() >= 14:
        return None
    try:
        r = http.get(
            f"https://{EXP_HOST}/masters",
            params={"fen": board.fen(), "topGames": 0, "recentGames": 0},
            timeout=0.4
        )
        if r.status_code == 200:
            moves = [
                m for m in r.json().get("moves", [])
                if (m.get("white", 0) + m.get("draws", 0) + m.get("black", 0)) >= 5
            ]
            if moves:
                weights = [m["white"] + m["draws"] + m["black"] for m in moves[:4]]
                chosen = random.choices(moves[:4], weights=weights, k=1)[0]
                return chosen["uci"]
    except Exception:
        pass
    return None

def get_syzygy_move(board):
    if len(board.piece_map()) > 7:
        return None
    try:
        r = http.get(
            f"https://{TB_HOST}/standard",
            params={"fen": board.fen()},
            timeout=0.4
        )
        if r.status_code == 200:
            moves = r.json().get("moves", [])
            if moves:
                return moves[0]["uci"]
    except Exception:
        pass
    return None

def play_game(game_id):
    if game_id in active_games:
        return
    active_games.add(game_id)
    engine = chess.engine.SimpleEngine.popen_uci("/usr/games/stockfish")
    engine.configure({"Threads": 1, "Hash": 32, "Move Overhead": 350})
    is_white = None
    greeted = False
    try:
        while True:
            try:
                for event in client.bots.stream_game_state(game_id):
                    if event["type"] == "gameFull":
                        is_white = (event["white"].get("id") == my_id)
                        state = event["state"]
                        if not greeted:
                            greeted = True
                            try:
                                client.bots.post_message(game_id, "Привет! Удачи в игре! 🤖")
                            except Exception:
                                pass
                    elif event["type"] == "gameState":
                        state = event
                    else:
                        continue

                    if state.get("status") != "started":
                        return

                    board = chess.Board()
                    for m in state["moves"].split():
                        board.push_uci(m)

                    if not board.is_game_over() and board.turn == is_white:
                        move_uci = get_book_move(board) or get_syzygy_move(board)
                        if not move_uci:
                            wtime = state.get("wtime", 30000) / 1000.0
                            btime = state.get("btime", 30000) / 1000.0
                            winc = state.get("winc", 0) / 1000.0
                            binc = state.get("binc", 0) / 1000.0

                            my_time = wtime if is_white else btime
                            my_inc = winc if is_white else binc
                            pieces = len(board.piece_map())

                            if pieces > 14 and my_time > 45:
                                think = min(my_time / 16.0 + my_inc * 0.5, 5.0)
                            else:
                                think = min(max(my_time / 25.0 + my_inc * 0.5, 0.1), 2.5)

                            res = engine.play(board, chess.engine.Limit(time=think))
                            move_uci = res.move.uci()
                        client.bots.make_move(game_id, move_uci)
                break
            except Exception:
                time.sleep(1)
    finally:
        engine.quit()
        active_games.discard(game_id)

def auto_matchmaker():
    time.sleep(20)
    time_controls = [(60, 0), (180, 0), (180, 1), (300, 0)]
    while True:
        try:
            if len(active_games) == 0:
                r = http.get(
                    "https://lichess.org",
                    params={"nb": 50},
                    headers={"Authorization": f"Bearer {token}"},
                    timeout=5
                )
                if r.status_code == 200:
                    bots = []
                    for line in r.text.strip().splitlines():
                        if not line:
                            continue
                        b = json.loads(line)
                        bid = b.get("id")
                        if bid and bid != my_id and bid not in recent_opponents:
                            bots.append(bid)
                    if bots:
                        target = random.choice(bots)
                        recent_opponents.append(target)
                        if len(recent_opponents) > 15:
                            recent_opponents.pop(0)
                        limit, inc = random.choice(time_controls)
                        ch = client.challenges.create(
                            target,
                            rated=True,
                            clock_limit=limit,
                            clock_increment=inc,
                            variant="standard"
                        )
                        ch_id = ch.get("challenge", {}).get("id") or ch.get("id")
                        time.sleep(15)
                        if ch_id and len(active_games) == 0:
                            try:
                                client.challenges.cancel(ch_id)
                            except Exception:
                                pass
        except Exception:
            pass
        time.sleep(random.randint(60, 90))

threading.Thread(target=auto_matchmaker, daemon=True).start()

while True:
    try:
        for event in client.bots.stream_incoming_events():
            if event["type"] == "challenge":
                ch = event["challenge"]
                if (
                    ch["variant"]["key"] == "standard"
                    and ch["speed"] in ["bullet", "blitz", "rapid"]
                    and ch.get("rated") is True
                    and len(active_games) == 0
                ):
                    client.bots.accept_challenge(ch["id"])
                else:
                    try:
                        client.bots.decline_challenge(ch["id"])
                    except Exception:
                        pass
            elif event["type"] == "gameStart":
                threading.Thread(target=play_game, args=(event["game"]["id"],), daemon=True).start()
    except Exception:
        time.sleep(2)
EOF

CMD ["python3", "-u", "bot.py"]
