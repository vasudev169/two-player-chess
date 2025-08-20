// final3.1.cpp
// Chess Game with Algebraic Input, Pawn Promotion, Castling, and Smart Pointers

#include <iostream>
#include <vector>
#include <string>
#include <cctype>
#include <cmath>
#include <memory>
#include <fstream>

using namespace std;

// —— Forward Declarations ——————————————————————
class Piece; // FIXED: Added this forward declaration for the Piece class.

// This lets the compiler know that "Piece" is a type when it sees the next line,
// even though the full class definition is further down.
bool movePiece(vector<vector<unique_ptr<Piece>>>& b, int sx, int sy, int dx, int dy, bool white, bool isSimulated = false);


// —— Piece Base & Derived Classes ——————————————————————————————
class Piece {
public:
    bool isWhite;
    bool hasMoved;
    Piece(bool white) : isWhite(white), hasMoved(false) {}
    virtual ~Piece() {}

    virtual char getSymbol() const = 0;
    virtual unique_ptr<Piece> clone() const = 0;
    virtual bool isValidMove(int sx, int sy, int dx, int dy,
        const vector<vector<unique_ptr<Piece>>>& board) = 0;
};

// ... (The rest of the Piece, Rook, Knight, Bishop, Queen, King, Pawn classes are unchanged) ...
class Rook : public Piece {
public:
    Rook(bool w) : Piece(w) {}
    char getSymbol() const override { return isWhite ? 'R' : 'r'; }
    unique_ptr<Piece> clone() const override { return make_unique<Rook>(*this); }

    bool isValidMove(int sx, int sy, int dx, int dy,
        const vector<vector<unique_ptr<Piece>>>& b) override {
        if (sx != dx && sy != dy) return false;
        int stepX = (dx > sx) ? 1 : (dx < sx) ? -1 : 0;
        int stepY = (dy > sy) ? 1 : (dy < sy) ? -1 : 0;
        int x = sx + stepX, y = sy + stepY;
        while (x != dx || y != dy) {
            if (b[x][y]) return false;
            x += stepX; y += stepY;
        }
        return !b[dx][dy] || b[dx][dy]->isWhite != isWhite;
    }
};

class Knight : public Piece {
public:
    Knight(bool w) : Piece(w) {}
    char getSymbol() const override { return isWhite ? 'N' : 'n'; }
    unique_ptr<Piece> clone() const override { return make_unique<Knight>(*this); }

    bool isValidMove(int sx, int sy, int dx, int dy,
        const vector<vector<unique_ptr<Piece>>>& b) override {
        int dxA = abs(dx - sx), dyA = abs(dy - sy);
        return ((dxA == 2 && dyA == 1) || (dxA == 1 && dyA == 2))
            && (!b[dx][dy] || b[dx][dy]->isWhite != isWhite);
    }
};

class Bishop : public Piece {
public:
    Bishop(bool w) : Piece(w) {}
    char getSymbol() const override { return isWhite ? 'B' : 'b'; }
    unique_ptr<Piece> clone() const override { return make_unique<Bishop>(*this); }

    bool isValidMove(int sx, int sy, int dx, int dy,
        const vector<vector<unique_ptr<Piece>>>& b) override {
        if (abs(dx - sx) != abs(dy - sy)) return false;
        int stepX = (dx > sx) ? 1 : -1;
        int stepY = (dy > sy) ? 1 : -1;
        int x = sx + stepX, y = sy + stepY;
        while (x != dx) {
            if (b[x][y]) return false;
            x += stepX; y += stepY;
        }
        return !b[dx][dy] || b[dx][dy]->isWhite != isWhite;
    }
};

class Queen : public Piece {
public:
    Queen(bool w) : Piece(w) {}
    char getSymbol() const override { return isWhite ? 'Q' : 'q'; }
    unique_ptr<Piece> clone() const override { return make_unique<Queen>(*this); }

    bool isValidMove(int sx, int sy, int dx, int dy,
        const vector<vector<unique_ptr<Piece>>>& b) override {
        if (abs(dx - sx) == abs(dy - sy)) {
            return Bishop(isWhite).isValidMove(sx, sy, dx, dy, b);
        }
        if (sx == dx || sy == dy) {
            return Rook(isWhite).isValidMove(sx, sy, dx, dy, b);
        }
        return false;
    }
};

bool isSquareUnderAttack(const vector<vector<unique_ptr<Piece>>>& b, int x, int y, bool byWhite);

class King : public Piece {
public:
    King(bool w) : Piece(w) {}
    char getSymbol() const override { return isWhite ? 'K' : 'k'; }
    unique_ptr<Piece> clone() const override { return make_unique<King>(*this); }

    bool isValidMove(int sx, int sy, int dx, int dy,
        const vector<vector<unique_ptr<Piece>>>& b) override {
        if (abs(dx - sx) <= 1 && abs(dy - sy) <= 1) {
            return !b[dx][dy] || b[dx][dy]->isWhite != isWhite;
        }
        if (!hasMoved && dx == sx && abs(dy - sy) == 2) {
            int rookY = (dy > sy) ? 7 : 0;
            if (!b[sx][rookY] || b[sx][rookY]->hasMoved) return false;
            int step = (dy > sy) ? 1 : -1;
            for (int y = sy + step; y != rookY; y += step) {
                if (b[sx][y]) return false;
            }
            if (isSquareUnderAttack(b, sx, sy, !isWhite) ||
                isSquareUnderAttack(b, sx, sy + step, !isWhite) ||
                isSquareUnderAttack(b, sx, sy + 2 * step, !isWhite)) {
                return false;
            }
            return true;
        }
        return false;
    }
};

class Pawn : public Piece {
public:
    Pawn(bool w) : Piece(w) {}
    char getSymbol() const override { return isWhite ? 'P' : 'p'; }
    unique_ptr<Piece> clone() const override { return make_unique<Pawn>(*this); }

    bool isValidMove(int sx, int sy, int dx, int dy,
        const vector<vector<unique_ptr<Piece>>>& b) override {
        int dir = isWhite ? 1 : -1;
        if (sx + dir == dx && sy == dy && !b[dx][dy]) return true;
        if (!hasMoved && sx + 2 * dir == dx && sy == dy && !b[sx + dir][sy] && !b[dx][dy]) {
             return true;
        }
        if (sx + dir == dx && abs(sy - dy) == 1
            && b[dx][dy] && b[dx][dy]->isWhite != isWhite) {
            return true;
        }
        return false;
    }
};

// —— Board Utilities ——————————————————————————————
void printBoard(const vector<vector<unique_ptr<Piece>>>& board) {
    cout << "\n    a   b   c   d   e   f   g   h\n";
    cout << "  +---+---+---+---+---+---+---+---+\n";
    for (int i = 7; i >= 0; --i) {
        cout << i + 1 << " |";
        for (int j = 0; j < 8; ++j) {
            if (board[i][j]) cout << ' ' << board[i][j]->getSymbol() << " |";
            else cout << " . |";
        }
        cout << " " << i + 1 << "\n";
        cout << "  +---+---+---+---+---+---+---+---+\n";
    }
    cout << "    a   b   c   d   e   f   g   h\n\n";
}

vector<vector<unique_ptr<Piece>>> initializeBoard() {
    // FIXED: This initialization method avoids copying unique_ptrs.
    // The previous method tried to copy a vector containing non-copyable objects.
    vector<vector<unique_ptr<Piece>>> b(8);
    for (auto& row : b) {
        row.resize(8);
    }
    // white pawns
    for (int i = 0; i < 8; ++i) b[1][i] = make_unique<Pawn>(true);
    // black pawns
    for (int i = 0; i < 8; ++i) b[6][i] = make_unique<Pawn>(false);
    // rooks
    b[0][0] = make_unique<Rook>(true); b[0][7] = make_unique<Rook>(true);
    b[7][0] = make_unique<Rook>(false); b[7][7] = make_unique<Rook>(false);
    // knights
    b[0][1] = make_unique<Knight>(true); b[0][6] = make_unique<Knight>(true);
    b[7][1] = make_unique<Knight>(false); b[7][6] = make_unique<Knight>(false);
    // bishops
    b[0][2] = make_unique<Bishop>(true); b[0][5] = make_unique<Bishop>(true);
    b[7][2] = make_unique<Bishop>(false); b[7][5] = make_unique<Bishop>(false);
    // queens & kings
    b[0][3] = make_unique<Queen>(true); b[7][3] = make_unique<Queen>(false);
    b[0][4] = make_unique<King>(true); b[7][4] = make_unique<King>(false);
    return b;
}

pair<int, int> findKing(const vector<vector<unique_ptr<Piece>>>& b, bool white) {
    for (int i = 0; i < 8; ++i)
        for (int j = 0; j < 8; ++j)
            if (b[i][j] && b[i][j]->isWhite == white
                && (toupper(b[i][j]->getSymbol()) == 'K'))
                return { i,j };
    return { -1,-1 };
}

bool isSquareUnderAttack(const vector<vector<unique_ptr<Piece>>>& b, int x, int y, bool byWhite) {
    for (int i = 0; i < 8; ++i)
        for (int j = 0; j < 8; ++j)
            if (b[i][j] && b[i][j]->isWhite == byWhite
                && b[i][j]->isValidMove(i, j, x, y, b))
                return true;
    return false;
}

bool isCheck(const vector<vector<unique_ptr<Piece>>>& b, bool white) {
    auto [kx, ky] = findKing(b, white);
    if (kx < 0) return false;
    return isSquareUnderAttack(b, kx, ky, !white);
}

bool hasLegalMoves(vector<vector<unique_ptr<Piece>>>& b, bool white) {
    for (int i = 0; i < 8; ++i) for (int j = 0; j < 8; ++j) {
        if (b[i][j] && b[i][j]->isWhite == white) {
            for (int x = 0; x < 8; ++x) for (int y = 0; y < 8; ++y) {
                if (b[i][j]->isValidMove(i, j, x, y, b)) {
                    unique_ptr<Piece> temp_dest = std::move(b[x][y]);
                    unique_ptr<Piece> temp_src = b[i][j]->clone(); // Clone to preserve data like 'hasMoved'
                    b[x][y] = std::move(b[i][j]);
                    b[i][j] = nullptr;

                    if (!isCheck(b, white)) {
                        b[i][j] = std::move(temp_src);
                        b[x][y] = std::move(temp_dest);
                        return true;
                    }

                    b[i][j] = std::move(temp_src);
                    b[x][y] = std::move(temp_dest);
                }
            }
        }
    }
    return false;
}

void promotePawn(vector<vector<unique_ptr<Piece>>>& b, int x, int y) {
    char choice;
    cout << "Pawn promotion! Choose (Q)ueen, (R)ook, (B)ishop, or (K)night: ";
    cin >> choice;
    choice = toupper(choice);
    bool isWhite = b[x][y]->isWhite;

    switch (choice) {
        case 'Q': b[x][y] = make_unique<Queen>(isWhite); break;
        case 'R': b[x][y] = make_unique<Rook>(isWhite); break;
        case 'B': b[x][y] = make_unique<Bishop>(isWhite); break;
        case 'N': b[x][y] = make_unique<Knight>(isWhite); break;
        default:  b[x][y] = make_unique<Queen>(isWhite); break;
    }
}


bool movePiece(vector<vector<unique_ptr<Piece>>>& b, int sx, int sy, int dx, int dy, bool white, bool isSimulated) {
    if (!b[sx][sy] || b[sx][sy]->isWhite != white) return false;
    if (!b[sx][sy]->isValidMove(sx, sy, dx, dy, b)) return false;
    
    unique_ptr<Piece> movingPiece = b[sx][sy]->clone();
    unique_ptr<Piece> capturedPiece = b[dx][dy] ? b[dx][dy]->clone() : nullptr;

    b[dx][dy] = std::move(b[sx][sy]);
    b[sx][sy] = nullptr;

    if (isCheck(b, white)) {
        b[sx][sy] = std::move(b[dx][dy]);
        b[dx][dy] = std::move(capturedPiece);
        return false;
    }

    b[dx][dy]->hasMoved = true;

    if (toupper(b[dx][dy]->getSymbol()) == 'K' && abs(dy - sy) == 2) {
        int rookY = (dy > sy) ? 7 : 0;
        int newRookY = (dy > sy) ? dy - 1 : dy + 1;
        b[sx][newRookY] = std::move(b[sx][rookY]);
        b[sx][newRookY]->hasMoved = true;
    }
    
    if (toupper(b[dx][dy]->getSymbol()) == 'P' && (dx == 0 || dx == 7)) {
        if(!isSimulated) promotePawn(b, dx, dy);
    }

    return true;
}

// ... (The main function is unchanged and should now compile correctly) ...
int main() {
    auto board = initializeBoard();
    ofstream logFile("chess_moves.txt");
    bool whiteTurn = true;

    while (true) {
        printBoard(board);
        cout << (whiteTurn ? "White" : "Black")
             << " to move (e.g., e4, exd5, Nf3, O-O, save, resign): ";
        string mv;
        cin >> mv;

        if (mv == "save") {
            cout << "Moves saved to chess_moves.txt\n";
            continue;
        }
        if (mv == "resign") {
            cout << (whiteTurn ? "Black" : "White") << " wins by resignation.\n";
            logFile << (whiteTurn ? "White" : "Black") << " resigned.\n";
            break;
        }

        int sx = -1, sy = -1, dx = -1, dy = -1;
        char pieceChar = 'P';

        if (mv == "O-O") {
            sx = whiteTurn ? 0 : 7; sy = 4;
            dx = sx; dy = 6;
            pieceChar = 'K';
        } else if (mv == "O-O-O") {
            sx = whiteTurn ? 0 : 7; sy = 4;
            dx = sx; dy = 2;
            pieceChar = 'K';
        } else {
            string tgt;
            if (islower(mv[0]) && mv.length() > 2 && mv[1] == 'x') {
                sy = mv[0] - 'a';
                tgt = mv.substr(2);
                pieceChar = 'P';
            } else if (isupper(mv[0])) {
                pieceChar = mv[0];
                tgt = mv.substr(1);
            } else {
                pieceChar = 'P';
                tgt = mv;
            }
            
            size_t x_pos = tgt.find('x');
            if(x_pos != string::npos) {
                tgt.erase(x_pos, 1);
            }
            
            if (tgt.length() != 2) {
                cout << "Invalid notation format. Try again.\n";
                continue;
            }

            dy = tgt[0] - 'a';
            dx = tgt[1] - '1';
        }


        if (dx < 0 || dx > 7 || dy < 0 || dy > 7) {
            cout << "Square out of range.\n";
            continue;
        }

        bool moved = false;
        if (sx != -1) {
             if (movePiece(board, sx, sy, dx, dy, whiteTurn)) {
                moved = true;
             }
        } else {
            for (int i = 0; i < 8 && !moved; ++i) {
                for (int j = 0; j < 8 && !moved; ++j) {
                    Piece* p = board[i][j].get();
                    if (!p || p->isWhite != whiteTurn || toupper(p->getSymbol()) != toupper(pieceChar)) continue;
                    
                    if (pieceChar == 'P' && sy != -1 && j != sy) continue;

                    if (p->isValidMove(i, j, dx, dy, board)) {
                        if (movePiece(board, i, j, dx, dy, whiteTurn)) {
                            moved = true;
                        }
                    }
                }
            }
        }


        if (moved) {
            logFile << mv << "\n";
            whiteTurn = !whiteTurn;

            bool oppInCheck = isCheck(board, whiteTurn);
            if (!hasLegalMoves(board, whiteTurn)) {
                printBoard(board);
                if (oppInCheck) {
                    cout << (whiteTurn ? "Black" : "White") << " wins by checkmate!\n";
                    logFile << (whiteTurn ? "Black" : "White") << " wins by checkmate!\n";
                } else {
                    cout << "Stalemate! Draw.\n";
                    logFile << "Game drawn by stalemate.\n";
                }
                break;
            }

        } else {
            cout << "Illegal move: no such piece can perform that action.\n";
        }
    }

    logFile.close();
    return 0;
}