/*
** Arcade Project
** game/tetris/tetris.cpp
** Description: Tetris game plugin
*/

#include "../../include/Game.hpp"
#include <cstdlib>
#include <ctime>
#include <sys/time.h>
#include <array>

// ─── Constants ───────────────────────────────────────────────────────────────
static const int BOARD_W   = 10;
static const int BOARD_H   = 20;
static const int BOARD_OFFX = 15; // centering on 40-wide screen
static const int BASE_SPEED = 500000; // 500ms initial drop interval
static const int MIN_SPEED  = 50000;  // 50ms minimum

// 7 tetrominoes, 4 rotations each, stored as 4x4 bitmask (row-major)
// Each piece[piece][rotation] is an array of 4 rows (each row = 4 bits, MSB = left)
static const int PIECES[7][4][4] = {
    // I
    {{ 0b0000, 0b1111, 0b0000, 0b0000 },
     { 0b0010, 0b0010, 0b0010, 0b0010 },
     { 0b0000, 0b1111, 0b0000, 0b0000 },
     { 0b0010, 0b0010, 0b0010, 0b0010 }},
    // O
    {{ 0b0110, 0b0110, 0b0000, 0b0000 },
     { 0b0110, 0b0110, 0b0000, 0b0000 },
     { 0b0110, 0b0110, 0b0000, 0b0000 },
     { 0b0110, 0b0110, 0b0000, 0b0000 }},
    // T
    {{ 0b0100, 0b1110, 0b0000, 0b0000 },
     { 0b0100, 0b0110, 0b0100, 0b0000 },
     { 0b0000, 0b1110, 0b0100, 0b0000 },
     { 0b0100, 0b1100, 0b0100, 0b0000 }},
    // S
    {{ 0b0110, 0b1100, 0b0000, 0b0000 },
     { 0b0100, 0b0110, 0b0010, 0b0000 },
     { 0b0110, 0b1100, 0b0000, 0b0000 },
     { 0b0100, 0b0110, 0b0010, 0b0000 }},
    // Z
    {{ 0b1100, 0b0110, 0b0000, 0b0000 },
     { 0b0010, 0b0110, 0b0100, 0b0000 },
     { 0b1100, 0b0110, 0b0000, 0b0000 },
     { 0b0010, 0b0110, 0b0100, 0b0000 }},
    // J
    {{ 0b0100, 0b0100, 0b1100, 0b0000 },
     { 0b1000, 0b1110, 0b0000, 0b0000 },
     { 0b0110, 0b0100, 0b0100, 0b0000 },
     { 0b0000, 0b1110, 0b0010, 0b0000 }},
    // L
    {{ 0b0100, 0b0100, 0b0110, 0b0000 },
     { 0b0000, 0b1110, 0b1000, 0b0000 },
     { 0b1100, 0b0100, 0b0100, 0b0000 },
     { 0b0010, 0b1110, 0b0000, 0b0000 }},
};

static const ArcadeObject::TypeObj PIECE_TYPES[7] = {
    ArcadeObject::TETRO_I,
    ArcadeObject::TETRO_O,
    ArcadeObject::TETRO_T,
    ArcadeObject::TETRO_S,
    ArcadeObject::TETRO_Z,
    ArcadeObject::TETRO_J,
    ArcadeObject::TETRO_L,
};

// ─── Class declaration ────────────────────────────────────────────────────────
class GameTetris : public IGame {
public:
    GameTetris();
    ~GameTetris();

    void   start()   override;
    void   stop()    override {}
    void   inpsend(ArcadeObject::Touche) override;
    void   setname(std::string name) override { _user = name; }
    std::string nameget()            override { return "tetris"; }
    std::vector<ArcadeObject::IObjects *> getObjs() override;

private:
    // board: 0 = empty, 1..7 = piece type index+1
    int  _board[BOARD_H][BOARD_W];

    // current piece
    int  _piece;    // 0..6
    int  _rot;      // 0..3
    int  _px, _py;  // top-left position on board

    // next piece
    int  _nextPiece;

    int  _point, _level, _lines;
    int  _play;    // 0=wait 1=run 2=gameover
    long _speed;   // drop interval µs

    ArcadeObject::Touche _inp;
    std::vector<ArcadeObject::IObjects *> _obj;
    std::string _user;
    struct timeval _lastDrop;
    struct timeval _lastFrame;

    void resetGame();
    void spawnPiece();
    bool collides(int piece, int rot, int px, int py) const;
    void lockPiece();
    int  clearLines();
    void dropInstant();
    int  ghostY() const;
    bool dropReady();
    bool frameReady();
    void handleInput();
    void delobj();
    void creavec();
    void drawBoard();
    void drawPiece(int piece, int rot, int px, int py, ArcadeObject::TypeObj type);
};

// ─── Helpers ─────────────────────────────────────────────────────────────────
bool GameTetris::collides(int piece, int rot, int px, int py) const
{
    for (int r = 0; r < 4; r++) {
        int row = PIECES[piece][rot][r];
        for (int c = 3; c >= 0; c--) {
            if (!((row >> (3 - c)) & 1)) continue;
            int bx = px + c;
            int by = py + r;
            if (bx < 0 || bx >= BOARD_W) return true;
            if (by >= BOARD_H)            return true;
            if (by >= 0 && _board[by][bx]) return true;
        }
    }
    return false;
}

void GameTetris::lockPiece()
{
    for (int r = 0; r < 4; r++) {
        int row = PIECES[_piece][_rot][r];
        for (int c = 3; c >= 0; c--) {
            if (!((row >> (3 - c)) & 1)) continue;
            int bx = _px + c;
            int by = _py + r;
            if (by >= 0 && by < BOARD_H && bx >= 0 && bx < BOARD_W)
                _board[by][bx] = _piece + 1;
        }
    }
}

int GameTetris::clearLines()
{
    int cleared = 0;
    for (int r = BOARD_H - 1; r >= 0; r--) {
        bool full = true;
        for (int c = 0; c < BOARD_W && full; c++)
            if (!_board[r][c]) full = false;
        if (!full) continue;
        // shift everything above down
        for (int above = r; above > 0; above--)
            for (int c = 0; c < BOARD_W; c++)
                _board[above][c] = _board[above - 1][c];
        for (int c = 0; c < BOARD_W; c++) _board[0][c] = 0;
        cleared++;
        r++; // re-check same row
    }
    return cleared;
}

int GameTetris::ghostY() const
{
    int gy = _py;
    while (!collides(_piece, _rot, _px, gy + 1)) gy++;
    return gy;
}

bool GameTetris::dropReady()
{
    struct timeval now;
    gettimeofday(&now, nullptr);
    long elapsed = (now.tv_sec - _lastDrop.tv_sec) * 1000000L + (now.tv_usec - _lastDrop.tv_usec);
    if (elapsed >= _speed) {
        _lastDrop = now;
        return true;
    }
    return false;
}

bool GameTetris::frameReady()
{
    struct timeval now;
    gettimeofday(&now, nullptr);
    long elapsed = (now.tv_sec - _lastFrame.tv_sec) * 1000000L + (now.tv_usec - _lastFrame.tv_usec);
    if (elapsed >= 33000) { // ~30fps render
        _lastFrame = now;
        return true;
    }
    return false;
}

// ─── Init ────────────────────────────────────────────────────────────────────
GameTetris::GameTetris()
    : _piece(0), _rot(0), _px(3), _py(0), _nextPiece(0),
      _point(0), _level(0), _lines(0), _play(0), _speed(BASE_SPEED),
      _inp(ArcadeObject::NO_INPUT)
{
    srand(static_cast<unsigned>(time(nullptr)));
    for (int r = 0; r < BOARD_H; r++)
        for (int c = 0; c < BOARD_W; c++)
            _board[r][c] = 0;
    _nextPiece = rand() % 7;
    gettimeofday(&_lastDrop, nullptr);
    gettimeofday(&_lastFrame, nullptr);
}

GameTetris::~GameTetris()
{
    delobj();
}

void GameTetris::resetGame()
{
    for (int r = 0; r < BOARD_H; r++)
        for (int c = 0; c < BOARD_W; c++)
            _board[r][c] = 0;
    _point  = 0;
    _level  = 0;
    _lines  = 0;
    _speed  = BASE_SPEED;
    _play   = 0;
    _nextPiece = rand() % 7;
    gettimeofday(&_lastDrop, nullptr);
}

void GameTetris::spawnPiece()
{
    _piece = _nextPiece;
    _nextPiece = rand() % 7;
    _rot = 0;
    _px  = BOARD_W / 2 - 2;
    _py  = 0;

    if (collides(_piece, _rot, _px, _py)) {
        _play = 2; // game over
    }
}

// ─── Input / Update ───────────────────────────────────────────────────────────
void GameTetris::handleInput()
{
    if (_play == 0) {
        if (_inp == ArcadeObject::SPACE || _inp == ArcadeObject::ENTER) {
            _play = 1;
            spawnPiece();
        }
        return;
    }
    if (_play == 2) {
        if (_inp == ArcadeObject::SPACE) resetGame();
        return;
    }

    switch (_inp) {
        case ArcadeObject::ARROW_LEFT:
            if (!collides(_piece, _rot, _px - 1, _py)) _px--;
            break;
        case ArcadeObject::ARROW_RIGHT:
            if (!collides(_piece, _rot, _px + 1, _py)) _px++;
            break;
        case ArcadeObject::ARROW_UP: {
            int newRot = (_rot + 1) % 4;
            if (!collides(_piece, newRot, _px, _py)) _rot = newRot;
            break;
        }
        case ArcadeObject::ARROW_DOWN:
            if (!collides(_piece, _rot, _px, _py + 1)) _py++;
            break;
        case ArcadeObject::SPACE:
            dropInstant();
            break;
        default:
            break;
    }
}

void GameTetris::dropInstant()
{
    while (!collides(_piece, _rot, _px, _py + 1)) _py++;
    lockPiece();
    int n = clearLines();
    if (n > 0) {
        _lines += n;
        _point += 100 * n * n;
        _level  = _lines / 10;
        _speed  = std::max(static_cast<long>(MIN_SPEED),
                           static_cast<long>(BASE_SPEED) - _level * 50000L);
    }
    spawnPiece();
    gettimeofday(&_lastDrop, nullptr);
}

void GameTetris::inpsend(ArcadeObject::Touche in)
{
    _inp = in;
}

std::vector<ArcadeObject::IObjects *> GameTetris::getObjs()
{
    return _obj;
}

void GameTetris::start()
{
    if (!frameReady()) return;
    handleInput();

    if (_play == 1 && dropReady()) {
        if (!collides(_piece, _rot, _px, _py + 1)) {
            _py++;
        } else {
            lockPiece();
            int n = clearLines();
            if (n > 0) {
                _lines += n;
                _point += 100 * n * n;
                _level  = _lines / 10;
                _speed  = std::max(static_cast<long>(MIN_SPEED),
                                   static_cast<long>(BASE_SPEED) - _level * 50000L);
            }
            spawnPiece();
        }
    }

    creavec();
}

// ─── Rendering ───────────────────────────────────────────────────────────────
void GameTetris::delobj()
{
    for (auto *o : _obj) delete o;
    _obj.clear();
}

void GameTetris::drawPiece(int piece, int rot, int px, int py,
                            ArcadeObject::TypeObj type)
{
    for (int r = 0; r < 4; r++) {
        int row = PIECES[piece][rot][r];
        for (int c = 3; c >= 0; c--) {
            if (!((row >> (3 - c)) & 1)) continue;
            int bx = BOARD_OFFX + px + c;
            int by = py + r;
            if (by < 0) continue;
            _obj.push_back(new ArcadeAObject(type, bx, by));
        }
    }
}

void GameTetris::drawBoard()
{
    for (int r = 0; r < BOARD_H; r++) {
        for (int c = 0; c < BOARD_W; c++) {
            int cell = _board[r][c];
            if (cell == 0) continue;
            ArcadeObject::TypeObj t = PIECE_TYPES[cell - 1];
            _obj.push_back(new ArcadeAObject(t, BOARD_OFFX + c, r));
        }
    }
}

void GameTetris::creavec()
{
    delobj();

    // walls around board
    for (int y = 0; y <= BOARD_H; y++) {
        _obj.push_back(new ArcadeAObject(ArcadeObject::MUR, BOARD_OFFX - 1, y));
        _obj.push_back(new ArcadeAObject(ArcadeObject::MUR, BOARD_OFFX + BOARD_W, y));
    }
    for (int x = BOARD_OFFX - 1; x <= BOARD_OFFX + BOARD_W; x++)
        _obj.push_back(new ArcadeAObject(ArcadeObject::MUR, x, BOARD_H));

    // board
    drawBoard();

    if (_play == 1) {
        // ghost piece
        int gy = ghostY();
        if (gy != _py)
            drawPiece(_piece, _rot, _px, gy, ArcadeObject::TETRO_GHOST);

        // current piece
        drawPiece(_piece, _rot, _px, _py, PIECE_TYPES[_piece]);
    }

    // HUD
    _obj.push_back(new ArcadeAObject(ArcadeObject::TEXTE, 1, 2,
        "Score:" + std::to_string(_point)));
    _obj.push_back(new ArcadeAObject(ArcadeObject::TEXTE, 1, 4,
        "Level:" + std::to_string(_level)));
    _obj.push_back(new ArcadeAObject(ArcadeObject::TEXTE, 1, 6,
        "Lines:" + std::to_string(_lines)));

    if (_play == 1) {
        _obj.push_back(new ArcadeAObject(ArcadeObject::TEXTE, 1, 9, "NEXT:"));
        // draw next piece preview at (1, 11)
        for (int r = 0; r < 4; r++) {
            int row = PIECES[_nextPiece][0][r];
            for (int c = 3; c >= 0; c--) {
                if (!((row >> (3 - c)) & 1)) continue;
                _obj.push_back(new ArcadeAObject(PIECE_TYPES[_nextPiece], 1 + c, 11 + r));
            }
        }
    }

    if (_play == 0)
        _obj.push_back(new ArcadeAObject(ArcadeObject::TEXTE, 1, 14, "SPACE start"));
    if (_play == 2)
        _obj.push_back(new ArcadeAObject(ArcadeObject::TEXTE, 1, 14, "GAME OVER"));
}

// ─── Entry point ─────────────────────────────────────────────────────────────
extern "C" IGame *entryPoint()
{
    return new GameTetris;
}
