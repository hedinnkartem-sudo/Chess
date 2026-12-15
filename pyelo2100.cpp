#include <iostream>
#include <vector>
#include <string>
#include <sstream>
#include <algorithm>
#include <chrono>
#include <cstring>
#include <cstdint>
#include <random>

using namespace std;

// Константы оценки и поиска
constexpr int INF = 999999;
constexpr int MATE_SCORE = 900000;
constexpr int MATE_THRESHOLD = 890000;
constexpr int MAX_PLY = 64;

enum Piece {
    EMPTY = 0,
    WP = 1, WN = 2, WB = 3, WR = 4, WQ = 5, WK = 6,
    BP = 7, BN = 8, BB = 9, BR = 10, BQ = 11, BK = 12
};

enum PieceType {
    NO_TYPE = 0, PAWN = 1, KNIGHT = 2, BISHOP = 3, ROOK = 4, QUEEN = 5, KING = 6
};

enum Color { WHITE = 0, BLACK = 1 };

inline PieceType piece_type(int p) {
    if (p == EMPTY) return NO_TYPE;
    return static_cast<PieceType>((p - 1) % 6 + 1);
}

inline Color piece_color(int p) {
    return (p >= BP) ? BLACK : WHITE;
}

inline int make_piece(PieceType pt, Color c) {
    return pt + (c == BLACK ? 6 : 0);
}

// Базовая стоимость фигур PeSTO
constexpr int MG_VALUE[7] = {0, 82, 337, 365, 477, 1025, 0};
constexpr int EG_VALUE[7] = {0, 94, 281, 297, 512, 936, 0};
constexpr int PHASE_WEIGHT[7] = {0, 0, 1, 1, 2, 4, 0};
constexpr int TOTAL_PHASE = 24;

// Таблицы PeSTO (A1=0 .. H8=63)
constexpr int MG_PAWN_PST[64] = {
      0,   0,   0,   0,   0,   0,   0,   0,
    -35,  -1, -20, -23, -15,  24,  38, -22,
    -26,  -4,  -4, -10,   3,   3,  33, -12,
    -27,  -2,  -5,  12,  17,   6,  10, -25,
    -14,  13,   6,  21,  23,  12,  17, -23,
     -6,   7,  26,  31,  65,  56,  25, -20,
     98, 134,  61,  95,  68, 126,  34, -11,
      0,   0,   0,   0,   0,   0,   0,   0
};

constexpr int EG_PAWN_PST[64] = {
      0,   0,   0,   0,   0,   0,   0,   0,
     13,   8,   8,  10,  13,   0,   2,  -7,
      4,   7,  -6,  1,   0,  -5,  -1,  -8,
     13,   9,  -3,  -7,  -7,  -8,   3,  -1,
     32,  24,  13,   5,  -2,   4,  17,  17,
     94, 100,  85,  67,  56,  53,  82,  84,
    178, 173, 158, 134, 147, 132, 165, 187,
      0,   0,   0,   0,   0,   0,   0,   0
};

constexpr int MG_KNIGHT_PST[64] = {
   -105, -21, -58, -33, -17, -28, -19, -23,
    -29, -53, -12,  -3,  -1,  18, -14, -19,
    -23,  -9,  12,  10,  19,  17,  25, -16,
    -13,   4,  16,  13,  28,  19,  21,  -8,
     -9,  17,  19,  53,  37,  69,  18,  22,
    -47,  60,  37,  65,  84, 129,  73,  44,
    -73, -41,  72,  36,  23,  62,   7, -17,
   -167, -89, -34, -49,  61, -97, -15,-107
};

constexpr int EG_KNIGHT_PST[64] = {
    -29, -51, -23, -15, -22, -18, -50, -64,
    -42, -20, -10,  -5,  -2, -20, -23, -44,
    -23,  -3,  -1,  15,  10,  -3, -20, -22,
    -18,  -6,  16,  25,  16,  17,   4, -18,
    -17,   3,  22,  22,  22,  11,   8, -18,
    -24, -20,  10,   9,  -1,  -9, -19, -41,
    -25,  -8, -25,  -2,  -9, -25, -24, -52,
    -58, -38, -13, -28, -31, -27, -63, -99
};

constexpr int MG_BISHOP_PST[64] = {
    -33,  -3, -14, -21, -13, -12, -39, -21,
      4,  15,  16,   0,   7,  21,  33,   1,
      0,  15,  15,  15,  14,  27,  18,  10,
     -6,  13,  13,  26,  34,  12,  10,   4,
     -4,   5,  19,  50,  37,  37,   7,  -2,
    -16,  37,  43,  40,  35,  50,  37,  -2,
    -26,  16, -18, -13,  30,  59,  18, -47,
    -29,   4, -82, -37, -25, -42,   7,  -8
};

constexpr int EG_BISHOP_PST[64] = {
    -23,  -9, -23,  -5,  -9, -16,  -5, -17,
    -14, -18,  -7,  -1,   4,  -9, -15, -27,
    -12,  -3,   8,  10,  13,   3,  -7, -15,
     -6,   3,  13,  19,   7,  10,  -3,  -9,
     -3,   9,  12,   9,  14,  10,   3,   2,
      2,  -8,   0,  -1,  -2,   6,   0,   4,
     -8,  -4,   7, -12,  -3, -13,  -4, -14,
    -14, -21, -11,  -8,  -7,  -9, -17, -24
};

constexpr int MG_ROOK_PST[64] = {
    -19, -13,   1,  17,  16,   7, -37, -26,
    -44, -16, -20,  -9,  -1,  11,  -6, -71,
    -45, -25, -16, -17,   3,   0,  -5, -33,
    -36, -26, -12,  -1,   9,  -7,   6, -23,
    -24, -11,   7,  26,  24,  35,  -8, -20,
     -5,  19,  26,  36,  17,  45,  61,  16,
     27,  32,  58,  62,  80,  67,  26,  44,
     32,  42,  32,  51,  63,   9,  31,  43
};

constexpr int EG_ROOK_PST[64] = {
     -9,   2,   3,  -1,  -5, -13,   4, -20,
     -6,  -6,   0,   2,  -9,  -9, -11,  -3,
     -4,   0,  -5,  -1,  -7, -12,  -8, -16,
      3,   5,   8,   4,  -5,  -6,  -8, -11,
      4,   3,  13,   1,   2,   1,  -1,   2,
      7,   7,   7,   5,   4,  -3,  -5,  -3,
     11,  13,  13,  11,  -3,   3,   8,   3,
     13,  10,  18,  15,  12,  12,   8,   5
};

constexpr int MG_QUEEN_PST[64] = {
     -1, -18,  -9,  10, -15, -25, -31, -50,
    -35,  -8,  11,   2,   8,  15,  -3,   1,
    -14,   2, -11,  -2,  -5,   2,  14,   5,
     -9, -26,  -9, -10,  -2,  -4,   3,  -3,
    -27, -27, -16, -16,  -1,  17,  -2,   1,
    -13, -17,   7,   8,  29,  56,  47,  57,
    -24, -39,  -5,   1, -16,  57,  28,  54,
    -28,   0,  29,  12,  59,  44,  43,  45
};

constexpr int EG_QUEEN_PST[64] = {
    -33, -28, -22, -43,  -5, -32, -20, -41,
    -22, -23, -30, -16, -16, -23, -36, -32,
    -16, -27,  15,   6,   9,  17,  10,   5,
    -18,  28,  19,  47,  31,  34,  39,  23,
      3,  22,  24,  45,  57,  40,  57,  36,
    -20,   6,   9,  49,  47,  35,  19,   9,
    -17,  20,  32,  41,  58,  25,  30,   0,
     -9,  22,  22,  27,  27,  19,  10,  20
};

constexpr int MG_KING_PST[64] = {
    -15,  36,  12, -54,   8, -28,  24,  14,
      1,   7,  -8, -64, -43, -16,   9,   8,
    -14, -14, -22, -46, -44, -30, -15, -27,
    -49,  -1, -27, -39, -46, -44, -33, -51,
    -17, -20, -12, -27, -30, -25, -14, -36,
     -9,  24,   2, -16, -20,   6,  22, -22,
     29,  -1, -20,  -7,  -8,  -4, -38, -29,
    -65,  23,  16, -15, -56, -34,   2,  13
};

constexpr int EG_KING_PST[64] = {
    -53, -34, -21, -11, -28, -14, -24, -43,
    -27, -11,   4,  13,  14,   4,  -5, -17,
    -19,  -3,  11,  21,  23,  16,   7,  -9,
    -18,  -4,  21,  24,  27,  23,   9, -11,
     -8,  22,  24,  27,  26,  33,  26,   3,
     10,  17,  23,  15,  20,  45,  44,  13,
    -12,  17,  14,  17,  17,  38,  23,  11,
    -74, -35, -18, -18, -11,  15,   4, -17
};

const int* MG_PST[7] = {nullptr, MG_PAWN_PST, MG_KNIGHT_PST, MG_BISHOP_PST, MG_ROOK_PST, MG_QUEEN_PST, MG_KING_PST};
const int* EG_PST[7] = {nullptr, EG_PAWN_PST, EG_KNIGHT_PST, EG_BISHOP_PST, EG_ROOK_PST, EG_QUEEN_PST, EG_KING_PST};

// Zobrist ключи
uint64_t ZOBRIST_PIECE[13][64];
uint64_t ZOBRIST_CASTLE[16];
uint64_t ZOBRIST_EP[65];
uint64_t ZOBRIST_SIDE;

void init_zobrist() {
    mt19937_64 rng(21002100ULL);
    for (int p = 0; p < 13; ++p)
        for (int s = 0; s < 64; ++s)
            ZOBRIST_PIECE[p][s] = rng();
    for (int c = 0; c < 16; ++c)
        ZOBRIST_CASTLE[c] = rng();
    for (int e = 0; e < 65; ++e)
        ZOBRIST_EP[e] = rng();
    ZOBRIST_SIDE = rng();
}

// Представление хода
struct Move {
    uint8_t from = 0;
    uint8_t to = 0;
    uint8_t promo = 0; // PieceType
    uint8_t flags = 0; // 1 = capture, 2 = ep, 4 = castle
    int score = 0;

    bool operator==(const Move& o) const {
        return from == o.from && to == o.to && promo == o.promo;
    }
    bool operator!=(const Move& o) const { return !(*this == o); }
    bool is_null() const { return from == 0 && to == 0; }

    string uci() const {
        if (is_null()) return "0000";
        string s;
        s += char('a' + (from % 8));
        s += char('1' + (from / 8));
        s += char('a' + (to % 8));
        s += char('1' + (to / 8));
        if (promo) {
            const char pchars[] = "  nbrq ";
            s += pchars[promo];
        }
        return s;
    }
};

struct UndoInfo {
    int captured;
    int castling;
    int ep_square;
    int halfmove;
    uint64_t hash;
};

// Права на рокировку: 1=WK, 2=WQ, 4=BK, 8=BQ
constexpr int CASTLE_MASK[64] = {
    13, 15, 15, 15, 12, 15, 15, 14,
    15, 15, 15, 15, 15, 15, 15, 15,
    15, 15, 15, 15, 15, 15, 15, 15,
    15, 15, 15, 15, 15, 15, 15, 15,
    15, 15, 15, 15, 15, 15, 15, 15,
    15, 15, 15, 15, 15, 15, 15, 15,
    15, 15, 15, 15, 15, 15, 15, 15,
     7, 15, 15, 15,  3, 15, 15, 11
};

class Board {
public:
    int sq[64];
    Color turn = WHITE;
    int castling = 0;
    int ep_square = -1;
    int halfmove = 0;
    int king_sq[2] = {4, 60};
    uint64_t hash = 0;
    vector<uint64_t> history_hashes;

    Board() { reset(); }

    void compute_hash() {
        hash = 0;
        for (int i = 0; i < 64; ++i) {
            if (sq[i] != EMPTY) hash ^= ZOBRIST_PIECE[sq[i]][i];
        }
        hash ^= ZOBRIST_CASTLE[castling];
        hash ^= ZOBRIST_EP[ep_square == -1 ? 64 : ep_square];
        if (turn == BLACK) hash ^= ZOBRIST_SIDE;
    }

    void set_fen(const string& fen) {
        memset(sq, 0, sizeof(sq));
        history_hashes.clear();
        istringstream ss(fen);
        string placement, active, castle_str, ep_str;
        ss >> placement >> active >> castle_str >> ep_str >> halfmove;

        int r = 7, f = 0;
        for (char c : placement) {
            if (c == '/') { r--; f = 0; }
            else if (isdigit(c)) { f += c - '0'; }
            else {
                int s = r * 8 + f;
                int p = EMPTY;
                switch (c) {
                    case 'P': p = WP; break; case 'N': p = WN; break; case 'B': p = WB; break;
                    case 'R': p = WR; break; case 'Q': p = WQ; break; case 'K': p = WK; king_sq[WHITE] = s; break;
                    case 'p': p = BP; break; case 'n': p = BN; break; case 'b': p = BB; break;
                    case 'r': p = BR; break; case 'q': p = BQ; break; case 'k': p = BK; king_sq[BLACK] = s; break;
                }
                sq[s] = p;
                f++;
            }
        }
        turn = (active == "w") ? WHITE : BLACK;
        castling = 0;
        for (char c : castle_str) {
            if (c == 'K') castling |= 1;
            if (c == 'Q') castling |= 2;
            if (c == 'k') castling |= 4;
            if (c == 'q') castling |= 8;
        }
        if (ep_str != "-" && ep_str.size() >= 2) {
            ep_square = (ep_str[1] - '1') * 8 + (ep_str[0] - 'a');
        } else {
            ep_square = -1;
        }
        compute_hash();
    }

    void reset() {
        set_fen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
    }

    bool is_square_attacked(int s, Color by_color) const {
        int r = s / 8, f = s % 8;
        // Пешки
        if (by_color == WHITE) {
            if (r > 0 && f > 0 && sq[s - 9] == WP) return true;
            if (r > 0 && f < 7 && sq[s - 7] == WP) return true;
        } else {
            if (r < 7 && f > 0 && sq[s + 7] == BP) return true;
            if (r < 7 && f < 7 && sq[s + 9] == BP) return true;
        }
        // Кони
        constexpr int kn_dr[8] = {-2,-2,-1,-1,1,1,2,2};
        constexpr int kn_df[8] = {-1,1,-2,2,-2,2,-1,1};
        int enemy_knight = make_piece(KNIGHT, by_color);
        for (int i = 0; i < 8; ++i) {
            int nr = r + kn_dr[i], nf = f + kn_df[i];
            if (nr >= 0 && nr < 8 && nf >= 0 && nf < 8 && sq[nr * 8 + nf] == enemy_knight) return true;
        }
        // Король
        int enemy_king = make_piece(KING, by_color);
        for (int dr = -1; dr <= 1; ++dr) {
            for (int df = -1; df <= 1; ++df) {
                if (!dr && !df) continue;
                int nr = r + dr, nf = f + df;
                if (nr >= 0 && nr < 8 && nf >= 0 && nf < 8 && sq[nr * 8 + nf] == enemy_king) return true;
            }
        }
        // Ладья / Ферзь (прямые)
        constexpr int r_dr[4] = {-1, 1, 0, 0};
        constexpr int r_df[4] = {0, 0, -1, 1};
        int enemy_rook = make_piece(ROOK, by_color);
        int enemy_queen = make_piece(QUEEN, by_color);
        for (int d = 0; d < 4; ++d) {
            int nr = r + r_dr[d], nf = f + r_df[d];
            while (nr >= 0 && nr < 8 && nf >= 0 && nf < 8) {
                int p = sq[nr * 8 + nf];
                if (p != EMPTY) {
                    if (p == enemy_rook || p == enemy_queen) return true;
                    break;
                }
                nr += r_dr[d]; nf += r_df[d];
            }
        }
        // Слон / Ферзь (диагонали)
        constexpr int b_dr[4] = {-1, -1, 1, 1};
        constexpr int b_df[4] = {-1, 1, -1, 1};
        int enemy_bishop = make_piece(BISHOP, by_color);
        for (int d = 0; d < 4; ++d) {
            int nr = r + b_dr[d], nf = f + b_df[d];
            while (nr >= 0 && nr < 8 && nf >= 0 && nf < 8) {
                int p = sq[nr * 8 + nf];
                if (p != EMPTY) {
                    if (p == enemy_bishop || p == enemy_queen) return true;
                    break;
                }
                nr += b_dr[d]; nf += b_df[d];
            }
        }
        return false;
    }

    bool in_check() const {
        return is_square_attacked(king_sq[turn], turn == WHITE ? BLACK : WHITE);
    }

    bool make_move(const Move& m, UndoInfo& u) {
        u.captured = sq[m.to];
        u.castling = castling;
        u.ep_square = ep_square;
        u.halfmove = halfmove;
        u.hash = hash;
        history_hashes.push_back(hash);

        Color opp = (turn == WHITE) ? BLACK : WHITE;
        hash ^= ZOBRIST_CASTLE[castling];
        hash ^= ZOBRIST_EP[ep_square == -1 ? 64 : ep_square];

        if (m.is_null()) {
            ep_square = -1;
            halfmove++;
            turn = opp;
            hash ^= ZOBRIST_CASTLE[castling];
            hash ^= ZOBRIST_EP[64];
            hash ^= ZOBRIST_SIDE;
            return true;
        }

        int p = sq[m.from];
        PieceType pt = piece_type(p);

        if (pt == PAWN || u.captured != EMPTY) halfmove = 0;
        else halfmove++;

        // Убираем фигуру с from
        hash ^= ZOBRIST_PIECE[p][m.from];
        sq[m.from] = EMPTY;

        // Взятие на проходе
        if (m.flags & 2) {
            int cap_sq = (turn == WHITE) ? (m.to - 8) : (m.to + 8);
            hash ^= ZOBRIST_PIECE[sq[cap_sq]][cap_sq];
            sq[cap_sq] = EMPTY;
        } else if (u.captured != EMPTY) {
            hash ^= ZOBRIST_PIECE[u.captured][m.to];
        }

        // Ставим фигуру на to (или превращенную)
        int placed = m.promo ? make_piece(static_cast<PieceType>(m.promo), turn) : p;
        sq[m.to] = placed;
        hash ^= ZOBRIST_PIECE[placed][m.to];

        if (pt == KING) {
            king_sq[turn] = m.to;
            // Рокировка: двигаем ладью
            if (m.flags & 4) {
                int r_from, r_to;
                if (m.to == 6) { r_from = 7; r_to = 5; }
                else if (m.to == 2) { r_from = 0; r_to = 3; }
                else if (m.to == 62) { r_from = 63; r_to = 61; }
                else { r_from = 56; r_to = 59; }
                int rook = sq[r_from];
                hash ^= ZOBRIST_PIECE[rook][r_from];
                hash ^= ZOBRIST_PIECE[rook][r_to];
                sq[r_to] = rook;
                sq[r_from] = EMPTY;
            }
        }

        // Обновление взятия на проходе
        if (pt == PAWN && abs(int(m.to) - int(m.from)) == 16) {
            ep_square = (m.from + m.to) / 2;
        } else {
            ep_square = -1;
        }

        castling &= CASTLE_MASK[m.from] & CASTLE_MASK[m.to];
        turn = opp;

        hash ^= ZOBRIST_CASTLE[castling];
        hash ^= ZOBRIST_EP[ep_square == -1 ? 64 : ep_square];
        hash ^= ZOBRIST_SIDE;

        // Проверка легальности (не оставили ли своего короля под шахом)
        Color moved_color = (turn == WHITE) ? BLACK : WHITE;
        if (is_square_attacked(king_sq[moved_color], turn)) {
            unmake_move(m, u);
            return false;
        }
        return true;
    }

    void unmake_move(const Move& m, const UndoInfo& u) {
        turn = (turn == WHITE) ? BLACK : WHITE;
        castling = u.castling;
        ep_square = u.ep_square;
        halfmove = u.halfmove;
        hash = u.hash;
        history_hashes.pop_back();

        if (m.is_null()) return;

        int p = m.promo ? make_piece(PAWN, turn) : sq[m.to];
        sq[m.from] = p;
        sq[m.to] = u.captured;

        if (piece_type(p) == KING) {
            king_sq[turn] = m.from;
            if (m.flags & 4) {
                int r_from, r_to;
                if (m.to == 6) { r_from = 7; r_to = 5; }
                else if (m.to == 2) { r_from = 0; r_to = 3; }
                else if (m.to == 62) { r_from = 63; r_to = 61; }
                else { r_from = 56; r_to = 59; }
                sq[r_from] = sq[r_to];
                sq[r_to] = EMPTY;
            }
        }
        if (m.flags & 2) {
            int cap_sq = (turn == WHITE) ? (m.to - 8) : (m.to + 8);
            sq[cap_sq] = make_piece(PAWN, turn == WHITE ? BLACK : WHITE);
        }
    }

    bool is_repetition() const {
        int limit = max(0, (int)history_hashes.size() - halfmove);
        for (int i = (int)history_hashes.size() - 2; i >= limit; i -= 2) {
            if (history_hashes[i] == hash) return true;
        }
        return false;
    }

    void generate_pseudo_moves(vector<Move>& moves, bool captures_only = false) const {
        moves.clear();
        Color opp = (turn == WHITE) ? BLACK : WHITE;

        auto add_move = [&](int from, int to, uint8_t flags = 0) {
            int p = sq[from];
            int r_to = to / 8;
            if (piece_type(p) == PAWN && (r_to == 7 || r_to == 0)) {
                for (uint8_t pr : {QUEEN, ROOK, BISHOP, KNIGHT}) {
                    moves.push_back({(uint8_t)from, (uint8_t)to, pr, flags, 0});
                }
            } else {
                moves.push_back({(uint8_t)from, (uint8_t)to, 0, flags, 0});
            }
        };

        for (int s = 0; s < 64; ++s) {
            int p = sq[s];
            if (p == EMPTY || piece_color(p) != turn) continue;
            PieceType pt = piece_type(p);
            int r = s / 8, f = s % 8;

            if (pt == PAWN) {
                int dir = (turn == WHITE) ? 8 : -8;
                int start_rank = (turn == WHITE) ? 1 : 6;
                int promo_rank = (turn == WHITE) ? 6 : 1;

                // Тихий ход вперед (или превращение)
                int fwd = s + dir;
                if (sq[fwd] == EMPTY) {
                    if (!captures_only || r == promo_rank) {
                        add_move(s, fwd, 0);
                    }
                    if (!captures_only && r == start_rank && sq[fwd + dir] == EMPTY) {
                        add_move(s, fwd + dir, 0);
                    }
                }
                // Взятия пешкой
                for (int df : {-1, 1}) {
                    int nf = f + df;
                    if (nf >= 0 && nf < 8) {
                        int cap_sq = fwd + df;
                        if (sq[cap_sq] != EMPTY && piece_color(sq[cap_sq]) == opp) {
                            add_move(s, cap_sq, 1);
                        } else if (cap_sq == ep_square) {
                            add_move(s, cap_sq, 3); // capture + ep
                        }
                    }
                }
            } else if (pt == KNIGHT) {
                constexpr int dr[8] = {-2,-2,-1,-1,1,1,2,2};
                constexpr int df[8] = {-1,1,-2,2,-2,2,-1,1};
                for (int i = 0; i < 8; ++i) {
                    int nr = r + dr[i], nf = f + df[i];
                    if (nr >= 0 && nr < 8 && nf >= 0 && nf < 8) {
                        int to = nr * 8 + nf;
                        if (sq[to] == EMPTY) { if (!captures_only) add_move(s, to, 0); }
                        else if (piece_color(sq[to]) == opp) add_move(s, to, 1);
                    }
                }
            } else if (pt == KING) {
                for (int dr = -1; dr <= 1; ++dr) {
                    for (int df = -1; df <= 1; ++df) {
                        if (!dr && !df) continue;
                        int nr = r + dr, nf = f + df;
                        if (nr >= 0 && nr < 8 && nf >= 0 && nf < 8) {
                            int to = nr * 8 + nf;
                            if (sq[to] == EMPTY) { if (!captures_only) add_move(s, to, 0); }
                            else if (piece_color(sq[to]) == opp) add_move(s, to, 1);
                        }
                    }
                }
                // Рокировки
                if (!captures_only && !in_check()) {
                    if (turn == WHITE) {
                        if ((castling & 1) && sq[5] == EMPTY && sq[6] == EMPTY &&
                            !is_square_attacked(5, BLACK) && !is_square_attacked(6, BLACK))
                            add_move(4, 6, 4);
                        if ((castling & 2) && sq[3] == EMPTY && sq[2] == EMPTY && sq[1] == EMPTY &&
                            !is_square_attacked(3, BLACK) && !is_square_attacked(2, BLACK))
                            add_move(4, 2, 4);
                    } else {
                        if ((castling & 4) && sq[61] == EMPTY && sq[62] == EMPTY &&
                            !is_square_attacked(61, WHITE) && !is_square_attacked(62, WHITE))
                            add_move(60, 62, 4);
                        if ((castling & 8) && sq[59] == EMPTY && sq[58] == EMPTY && sq[57] == EMPTY &&
                            !is_square_attacked(59, WHITE) && !is_square_attacked(58, WHITE))
                            add_move(60, 58, 4);
                    }
                }
            } else {
                // Скользящие фигуры (Слон, Ладья, Ферзь)
                constexpr int dr[8] = {-1, 1, 0, 0, -1, -1, 1, 1};
                constexpr int df[8] = {0, 0, -1, 1, -1, 1, -1, 1};
                int start_d = (pt == BISHOP) ? 4 : 0;
                int end_d = (pt == ROOK) ? 4 : 8;
                for (int d = start_d; d < end_d; ++d) {
                    int nr = r + dr[d], nf = f + df[d];
                    while (nr >= 0 && nr < 8 && nf >= 0 && nf < 8) {
                        int to = nr * 8 + nf;
                        if (sq[to] == EMPTY) {
                            if (!captures_only) add_move(s, to, 0);
                        } else {
                            if (piece_color(sq[to]) == opp) add_move(s, to, 1);
                            break;
                        }
                        nr += dr[d]; nf += df[d];
                    }
                }
            }
        }
    }

    bool has_non_pawn_material() const {
        for (int s = 0; s < 64; ++s) {
            int p = sq[s];
            if (p != EMPTY && piece_color(p) == turn) {
                PieceType pt = piece_type(p);
                if (pt == KNIGHT || pt == BISHOP || pt == ROOK || pt == QUEEN) return true;
            }
        }
        return false;
    }

    bool is_insufficient_material() const {
        int knights = 0, bishops = 0;
        for (int s = 0; s < 64; ++s) {
            PieceType pt = piece_type(sq[s]);
            if (pt == PAWN || pt == ROOK || pt == QUEEN) return false;
            if (pt == KNIGHT) knights++;
            if (pt == BISHOP) bishops++;
        }
        return (knights + bishops) <= 1;
    }
};

// Таблица транспозиций
constexpr uint8_t TT_EXACT = 0;
constexpr uint8_t TT_ALPHA = 1;
constexpr uint8_t TT_BETA = 2;

struct TTEntry {
    uint64_t key = 0;
    int score = 0;
    Move move;
    uint8_t depth = 0;
    uint8_t flag = 0;
};

struct SearchTimeout {};

class Engine {
public:
    Board board;
    vector<TTEntry> tt;
    Move killers[MAX_PLY][2];
    int history[2][64][64];
    uint64_t nodes = 0;
    chrono::steady_clock::time_point start_time;
    double time_limit_ms = -1.0;
    bool stop_search = false;
    Move root_best_move;

    Engine(size_t tt_mb = 64) {
        size_t count = (tt_mb * 1024 * 1024) / sizeof(TTEntry);
        tt.resize(count);
        clear_all();
    }

    void clear_all() {
        fill(tt.begin(), tt.end(), TTEntry{});
        memset(killers, 0, sizeof(killers));
        memset(history, 0, sizeof(history));
    }

    void decay_search_data() {
        memset(killers, 0, sizeof(killers));
        for (int c = 0; c < 2; ++c)
            for (int f = 0; f < 64; ++f)
                for (int t = 0; t < 64; ++t)
                    history[c][f][t] /= 2;
    }

    int evaluate() const {
        if (board.is_insufficient_material()) return 0;

        int mg_white = 0, mg_black = 0;
        int eg_white = 0, eg_black = 0;
        int phase = 0;
        int white_bishops = 0, black_bishops = 0;

        for (int s = 0; s < 64; ++s) {
            int p = board.sq[s];
            if (p == EMPTY) continue;
            PieceType pt = piece_type(p);
            Color c = piece_color(p);
            phase += PHASE_WEIGHT[pt];

            if (c == WHITE) {
                if (pt == BISHOP) white_bishops++;
                mg_white += MG_VALUE[pt] + MG_PST[pt][s];
                eg_white += EG_VALUE[pt] + EG_PST[pt][s];
            } else {
                if (pt == BISHOP) black_bishops++;
                int mirror_s = s ^ 56; // Вертикальное отражение (chess.square_mirror)
                mg_black += MG_VALUE[pt] + MG_PST[pt][mirror_s];
                eg_black += EG_VALUE[pt] + EG_PST[pt][mirror_s];
            }
        }

        if (white_bishops >= 2) { mg_white += 28; eg_white += 42; }
        if (black_bishops >= 2) { mg_black += 28; eg_black += 42; }

        int mg_score = mg_white - mg_black;
        int eg_score = eg_white - eg_black;

        if (phase > TOTAL_PHASE) phase = TOTAL_PHASE;
        int score = (mg_score * phase + eg_score * (TOTAL_PHASE - phase)) / TOTAL_PHASE;

        return (board.turn == WHITE) ? score : -score;
    }

    void score_moves(vector<Move>& moves, const Move& tt_move, int ply) const {
        for (auto& m : moves) {
            if (m == tt_move) {
                m.score = 1000000;
                continue;
            }
            int s = 0;
            if (m.flags & 1) {
                PieceType victim = (m.flags & 2) ? PAWN : piece_type(board.sq[m.to]);
                PieceType attacker = piece_type(board.sq[m.from]);
                s = 100000 + (victim * 100) - attacker;
            } else if (ply < MAX_PLY) {
                if (m == killers[ply][0]) s = 90000;
                else if (m == killers[ply][1]) s = 80000;
                else s = history[board.turn][m.from][m.to];
            }
            if (m.promo) s += 50000 + (m.promo * 100);
            m.score = s;
        }
    }

    void check_time() {
        if (stop_search) throw SearchTimeout();
        if (time_limit_ms > 0 && (nodes & 2047) == 0) {
            auto now = chrono::steady_clock::now();
            double elapsed = chrono::duration<double, milli>(now - start_time).count();
            if (elapsed >= time_limit_ms) {
                stop_search = true;
                throw SearchTimeout();
            }
        }
    }

    int quiescence(int alpha, int beta) {
        nodes++;
        check_time();

        bool in_chk = board.in_check();
        if (!in_chk) {
            int stand_pat = evaluate();
            if (stand_pat >= beta) return beta;
            if (stand_pat > alpha) alpha = stand_pat;
        }

        vector<Move> moves;
        board.generate_pseudo_moves(moves, !in_chk);
        score_moves(moves, Move{}, MAX_PLY);
        sort(moves.begin(), moves.end(), [](const Move& a, const Move& b) { return a.score > b.score; });

        int legal_count = 0;
        UndoInfo u;
        for (const auto& m : moves) {
            if (!board.make_move(m, u)) continue;
            legal_count++;
            int score = -quiescence(-beta, -alpha);
            board.unmake_move(m, u);

            if (score >= beta) return beta;
            if (score > alpha) alpha = score;
        }

        if (in_chk && legal_count == 0) return -MATE_SCORE;
        return alpha;
    }

    int negamax(int depth, int alpha, int beta, int ply, bool allow_null = true) {
        nodes++;
        check_time();

        if (ply > 0 && (board.is_repetition() || board.halfmove >= 100)) {
            return 0;
        }

        int alpha_orig = alpha;
        size_t tt_idx = board.hash % tt.size();
        TTEntry& entry = tt[tt_idx];
        Move tt_move;

        if (entry.key == board.hash) {
            tt_move = entry.move;
            if (entry.depth >= depth && ply > 0) {
                int tt_score = entry.score;
                if (tt_score > MATE_THRESHOLD) tt_score -= ply;
                else if (tt_score < -MATE_THRESHOLD) tt_score += ply;

                if (entry.flag == TT_EXACT) return tt_score;
                if (entry.flag == TT_ALPHA && tt_score <= alpha) return alpha;
                if (entry.flag == TT_BETA && tt_score >= beta) return beta;
            }
        }

        bool in_chk = board.in_check();
        if (in_chk) depth++;

        if (depth <= 0 || ply >= MAX_PLY - 1) {
            return quiescence(alpha, beta);
        }

        // Null Move Pruning
        if (allow_null && !in_chk && depth >= 3 && ply > 0 && board.has_non_pawn_material()) {
            int R = (depth <= 6) ? 2 : 3;
            UndoInfo u;
            board.make_move(Move{}, u);
            int null_score = -negamax(depth - 1 - R, -beta, -beta + 1, ply + 1, false);
            board.unmake_move(Move{}, u);
            if (null_score >= beta) return beta;
        }

        vector<Move> moves;
        board.generate_pseudo_moves(moves, false);
        score_moves(moves, tt_move, ply);
        sort(moves.begin(), moves.end(), [](const Move& a, const Move& b) { return a.score > b.score; });

        int best_score = -INF;
        Move best_move;
        int legal_count = 0;
        UndoInfo u;

        for (const auto& m : moves) {
            if (!board.make_move(m, u)) continue;
            bool is_capture = (m.flags & 1) != 0;
            bool gives_check = board.in_check();
            int score;

            if (legal_count == 0) {
                score = -negamax(depth - 1, -beta, -alpha, ply + 1, true);
            } else {
                int reduction = 0;
                if (depth >= 3 && legal_count >= 3 && !in_chk && !is_capture && !m.promo && !gives_check) {
                    reduction = (legal_count < 8) ? 1 : 2;
                }

                score = -negamax(depth - 1 - reduction, -alpha - 1, -alpha, ply + 1, true);
                if (reduction > 0 && score > alpha) {
                    score = -negamax(depth - 1, -alpha - 1, -alpha, ply + 1, true);
                }
                if (alpha < score && score < beta) {
                    score = -negamax(depth - 1, -beta, -alpha, ply + 1, true);
                }
            }

            board.unmake_move(m, u);
            legal_count++;

            if (score > best_score) {
                best_score = score;
                best_move = m;
                if (ply == 0) root_best_move = m;
            }

            if (score > alpha) {
                alpha = score;
                if (alpha >= beta) {
                    if (!is_capture && ply < MAX_PLY) {
                        if (killers[ply][0] != m) {
                            killers[ply][1] = killers[ply][0];
                            killers[ply][0] = m;
                        }
                        history[board.turn][m.from][m.to] += depth * depth;
                    }
                    break;
                }
            }
        }

        if (legal_count == 0) {
            return in_chk ? (-MATE_SCORE + ply) : 0;
        }

        int store_score = best_score;
        if (store_score > MATE_THRESHOLD) store_score += ply;
        else if (store_score < -MATE_THRESHOLD) store_score -= ply;

        uint8_t flag = (best_score <= alpha_orig) ? TT_ALPHA : (best_score >= beta ? TT_BETA : TT_EXACT);
        entry = {board.hash, store_score, best_move, (uint8_t)depth, flag};

        return best_score;
    }

    string extract_pv(int max_len) {
        string pv_str;
        vector<UndoInfo> undos;
        vector<Move> pv_moves;
        vector<uint64_t> seen;

        for (int i = 0; i < max_len; ++i) {
            if (find(seen.begin(), seen.end(), board.hash) != seen.end()) break;
            seen.push_back(board.hash);

            const TTEntry& entry = tt[board.hash % tt.size()];
            if (entry.key != board.hash || entry.move.is_null()) break;

            vector<Move> legal;
            board.generate_pseudo_moves(legal, false);
            if (find(legal.begin(), legal.end(), entry.move) == legal.end()) break;

            UndoInfo u;
            if (!board.make_move(entry.move, u)) break;
            undos.push_back(u);
            pv_moves.push_back(entry.move);
            if (!pv_str.empty()) pv_str += " ";
            pv_str += entry.move.uci();
        }

        for (int i = (int)pv_moves.size() - 1; i >= 0; --i) {
            board.unmake_move(pv_moves[i], undos[i]);
        }
        return pv_str;
    }

    Move search(int max_depth, double limit_ms) {
        nodes = 0;
        start_time = chrono::steady_clock::now();
        time_limit_ms = limit_ms;
        stop_search = false;
        decay_search_data();

        vector<Move> moves;
        board.generate_pseudo_moves(moves, false);
        UndoInfo u;
        Move first_legal;
        int legal_cnt = 0;
        for (const auto& m : moves) {
            if (board.make_move(m, u)) {
                board.unmake_move(m, u);
                if (legal_cnt == 0) first_legal = m;
                legal_cnt++;
            }
        }
        if (legal_cnt == 0) return Move{};
        if (legal_cnt == 1) return first_legal;

        root_best_move = first_legal;
        Move best_completed_move = first_legal;

        for (int depth = 1; depth <= max_depth; ++depth) {
            try {
                int score = negamax(depth, -INF, INF, 0, true);
                best_completed_move = root_best_move;

                auto now = chrono::steady_clock::now();
                double elapsed_ms = max(1.0, chrono::duration<double, milli>(now - start_time).count());
                uint64_t nps = (uint64_t)(nodes * 1000.0 / elapsed_ms);
                string pv = extract_pv(depth);
                if (pv.empty()) pv = best_completed_move.uci();

                cout << "info depth " << depth << " score ";
                if (abs(score) > MATE_THRESHOLD) {
                    int mate_in = (MATE_SCORE - abs(score) + 1) / 2;
                    if (score < 0) mate_in = -mate_in;
                    cout << "mate " << mate_in;
                } else {
                    cout << "cp " << score;
                }
                cout << " nodes " << nodes << " nps " << nps << " time " << (int)elapsed_ms << " pv " << pv << endl;

                if (abs(score) > MATE_THRESHOLD) break;
                if (time_limit_ms > 0 && elapsed_ms > time_limit_ms * 0.5) break;
            } catch (const SearchTimeout&) {
                break;
            }
        }
        return best_completed_move;
    }

    void push_uci_move(const string& uci_str) {
        vector<Move> moves;
        board.generate_pseudo_moves(moves, false);
        UndoInfo u;
        for (const auto& m : moves) {
            if (m.uci() == uci_str && board.make_move(m, u)) return;
        }
    }
};

int main() {
    ios_base::sync_with_stdio(false);
    cin.tie(nullptr);

    init_zobrist();
    Engine engine(64); // 64 MB таблица транспозиций

    string line;
    while (getline(cin, line)) {
        if (line.empty()) continue;
        istringstream ss(line);
        string cmd;
        ss >> cmd;

        if (cmd == "uci") {
            cout << "id name PyElo2100_CPP\n";
            cout << "id author AI Assistant\n";
            cout << "uciok" << endl;
        } else if (cmd == "isready") {
            cout << "readyok" << endl;
        } else if (cmd == "ucinewgame") {
            engine.clear_all();
            engine.board.reset();
        } else if (cmd == "position") {
            string sub;
            ss >> sub;
            if (sub == "startpos") {
                engine.board.reset();
                ss >> sub; // Пропускаем "moves", если есть
            } else if (sub == "fen") {
                string fen, token;
                while (ss >> token && token != "moves") {
                    if (!fen.empty()) fen += " ";
                    fen += token;
                }
                engine.board.set_fen(fen);
                sub = token;
            }
            if (sub == "moves") {
                string m_str;
                while (ss >> m_str) engine.push_uci_move(m_str);
            }
        } else if (cmd == "go") {
            int max_depth = MAX_PLY;
            double limit_ms = -1.0;
            int wtime = -1, btime = -1, winc = 0, binc = 0, movetime = -1, movestogo = 30;
            string token;
            while (ss >> token) {
                if (token == "depth") ss >> max_depth;
                else if (token == "movetime") ss >> movetime;
                else if (token == "wtime") ss >> wtime;
                else if (token == "btime") ss >> btime;
                else if (token == "winc") ss >> winc;
                else if (token == "binc") ss >> binc;
                else if (token == "movestogo") ss >> movestogo;
            }

            if (movetime != -1) {
                limit_ms = max(50.0, double(movetime - 50));
            } else if ((engine.board.turn == WHITE && wtime != -1) || (engine.board.turn == BLACK && btime != -1)) {
                int my_time = (engine.board.turn == WHITE) ? wtime : btime;
                int my_inc = (engine.board.turn == WHITE) ? winc : binc;
                double alloc = (double(my_time) / movestogo) + (my_inc * 0.7);
                alloc = min(alloc, my_time * 0.25);
                limit_ms = max(50.0, alloc - 40.0);
            } else if (max_depth == MAX_PLY) {
                limit_ms = 2000.0;
            }

            Move best = engine.search(max_depth, limit_ms);
            cout << "bestmove " << best.uci() << endl;
        } else if (cmd == "quit") {
            break;
        }
    }
    return 0;
}
