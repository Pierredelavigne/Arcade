/*
** Arcade Project
** game/breakout/breakout.cpp
** Description: Breakout game plugin
*/

#include "../../include/Game.hpp"
#include <cstdlib>
#include <ctime>
#include <sys/time.h>

// ─── Constants ───────────────────────────────────────────────────────────────
static const int GRID_W      = 38;  // playfield width  (inside walls 0..39)
static const int GRID_H      = 19;  // playfield height (inside walls 0..19)
static const int PADDLE_LEN  = 5;
static const int PADDLE_ROW  = 17;
static const int BRICK_ROWS  = 6;
static const int BRICK_COLS  = 18;
static const int BRICK_OFFX  = 2;   // left margin for bricks
static const int BRICK_OFFY  = 2;   // top margin for bricks
static const int FRAME_US    = 60000; // ~16 fps

// ─── Class declaration ────────────────────────────────────────────────────────
class GameBreakout : public IGame {
public:
    GameBreakout();
    ~GameBreakout();

    void   start()   override;
    void   stop()    override {}
    void   inpsend(ArcadeObject::Touche) override;
    void   setname(std::string name)     override { _user = name; }
    std::string nameget()                override { return "breakout"; }
    std::vector<ArcadeObject::IObjects *> getObjs() override;

private:
    // state
    int  _paddleX;
    int  _ballX, _ballY;
    int  _dx, _dy;
    bool _bricks[BRICK_ROWS][BRICK_COLS];
    int  _point, _lives;
    int  _play;   // 0=wait, 1=running, 2=gameover

    ArcadeObject::Touche _inp;
    std::vector<ArcadeObject::IObjects *> _obj;
    std::string _user;
    struct timeval _last;

    // helpers
    void resetBall();
    void resetGame();
    void initBricks();
    bool frameReady();
    void update();
    void moveBall();
    void handleInput();
    bool brickAt(int x, int y, int &row, int &col);
    void delobj();
    void creavec();
    void addWalls();
};

// ─── Constructor / Destructor ────────────────────────────────────────────────
GameBreakout::GameBreakout()
    : _paddleX(17), _ballX(19), _ballY(14),
      _dx(1), _dy(-1), _point(0), _lives(3), _play(0), _inp(ArcadeObject::NO_INPUT)
{
    srand(static_cast<unsigned>(time(nullptr)));
    initBricks();
    gettimeofday(&_last, nullptr);
}

GameBreakout::~GameBreakout()
{
    delobj();
}

// ─── IGame interface ─────────────────────────────────────────────────────────
void GameBreakout::inpsend(ArcadeObject::Touche in)
{
    _inp = in;
}

std::vector<ArcadeObject::IObjects *> GameBreakout::getObjs()
{
    return _obj;
}

// ─── Game logic ──────────────────────────────────────────────────────────────
void GameBreakout::initBricks()
{
    for (int r = 0; r < BRICK_ROWS; r++)
        for (int c = 0; c < BRICK_COLS; c++)
            _bricks[r][c] = true;
}

void GameBreakout::resetBall()
{
    _ballX = _paddleX + PADDLE_LEN / 2;
    _ballY = PADDLE_ROW - 2;
    _dx    = (rand() % 2 == 0) ? 1 : -1;
    _dy    = -1;
}

void GameBreakout::resetGame()
{
    _paddleX = 17;
    _point   = 0;
    _lives   = 3;
    _play    = 0;
    initBricks();
    resetBall();
}

bool GameBreakout::frameReady()
{
    struct timeval now;
    gettimeofday(&now, nullptr);
    long elapsed = (now.tv_sec - _last.tv_sec) * 1000000L + (now.tv_usec - _last.tv_usec);
    if (elapsed >= FRAME_US) {
        _last = now;
        return true;
    }
    return false;
}

void GameBreakout::handleInput()
{
    if (_play == 0) {
        if (_inp == ArcadeObject::SPACE || _inp == ArcadeObject::ENTER)
            _play = 1;
        return;
    }
    if (_play == 2) {
        if (_inp == ArcadeObject::SPACE)
            resetGame();
        return;
    }
    if (_inp == ArcadeObject::ARROW_LEFT && _paddleX > 1)
        _paddleX--;
    if (_inp == ArcadeObject::ARROW_RIGHT && _paddleX + PADDLE_LEN < GRID_W)
        _paddleX++;
}

bool GameBreakout::brickAt(int x, int y, int &row, int &col)
{
    row = y - BRICK_OFFY;
    if (row < 0 || row >= BRICK_ROWS) return false;
    if (x < BRICK_OFFX || x >= BRICK_OFFX + BRICK_COLS * 2) return false;
    col = (x - BRICK_OFFX) / 2;
    if (col < 0 || col >= BRICK_COLS) return false;
    return _bricks[row][col];
}

void GameBreakout::moveBall()
{
    if (_play != 1) return;

    int nx = _ballX + _dx;
    int ny = _ballY + _dy;

    // wall collisions
    if (nx <= 0 || nx >= GRID_W)  { _dx = -_dx; nx = _ballX + _dx; }
    if (ny <= 0)                   { _dy = -_dy; ny = _ballY + _dy; }

    // paddle collision
    if (ny == PADDLE_ROW && nx >= _paddleX && nx < _paddleX + PADDLE_LEN) {
        _dy = -1;
        ny  = PADDLE_ROW - 1;
        // slight angle variation based on where ball hits paddle
        int rel = nx - _paddleX;
        _dx = (rel < PADDLE_LEN / 2) ? -1 : 1;
    }

    // brick collision
    int br, bc;
    if (brickAt(nx, ny, br, bc)) {
        _bricks[br][bc] = false;
        _point += 10;
        _dy = -_dy;
        ny  = _ballY; // revert Y
    }

    // ball lost below paddle
    if (ny >= GRID_H) {
        _lives--;
        if (_lives <= 0) {
            _play = 2;
        } else {
            resetBall();
        }
        return;
    }

    // check win (all bricks gone)
    bool anyLeft = false;
    for (int r = 0; r < BRICK_ROWS && !anyLeft; r++)
        for (int c = 0; c < BRICK_COLS && !anyLeft; c++)
            if (_bricks[r][c]) anyLeft = true;
    if (!anyLeft) {
        _point += 200;
        initBricks();
    }

    _ballX = nx;
    _ballY = ny;
}

void GameBreakout::update()
{
    handleInput();
    if (_play == 1)
        moveBall();
}

void GameBreakout::start()
{
    if (!frameReady()) {
        creavec();
        return;
    }
    update();
    creavec();
}

// ─── Object building ─────────────────────────────────────────────────────────
void GameBreakout::delobj()
{
    for (auto *o : _obj) delete o;
    _obj.clear();
}

void GameBreakout::addWalls()
{
    for (int x = 0; x <= 39; x++) {
        _obj.push_back(new ArcadeAObject(ArcadeObject::MUR, x, 0));
        _obj.push_back(new ArcadeAObject(ArcadeObject::MUR, x, 19));
    }
    for (int y = 1; y < 19; y++) {
        _obj.push_back(new ArcadeAObject(ArcadeObject::MUR, 0, y));
        _obj.push_back(new ArcadeAObject(ArcadeObject::MUR, 39, y));
    }
}

void GameBreakout::creavec()
{
    delobj();

    // walls
    addWalls();

    // bricks (2 cells wide each)
    for (int r = 0; r < BRICK_ROWS; r++) {
        for (int c = 0; c < BRICK_COLS; c++) {
            if (_bricks[r][c]) {
                int x = BRICK_OFFX + c * 2;
                int y = BRICK_OFFY + r;
                _obj.push_back(new ArcadeAObject(ArcadeObject::BRICK, x, y));
                _obj.push_back(new ArcadeAObject(ArcadeObject::BRICK, x + 1, y));
            }
        }
    }

    // paddle
    for (int p = 0; p < PADDLE_LEN; p++)
        _obj.push_back(new ArcadeAObject(ArcadeObject::PADDLE, _paddleX + p, PADDLE_ROW));

    // ball
    _obj.push_back(new ArcadeAObject(ArcadeObject::BALL, _ballX, _ballY));

    // HUD
    std::string score = "Score: " + std::to_string(_point);
    std::string lives = "Lives: " + std::to_string(_lives);
    _obj.push_back(new ArcadeAObject(ArcadeObject::TEXTE, 1, 1, score));
    _obj.push_back(new ArcadeAObject(ArcadeObject::TEXTE, 22, 1, lives));

    if (_play == 0)
        _obj.push_back(new ArcadeAObject(ArcadeObject::TEXTE, 12, 9, "SPACE to start"));
    if (_play == 2)
        _obj.push_back(new ArcadeAObject(ArcadeObject::TEXTE, 10, 9, "GAME OVER - SPACE reset"));
}

// ─── Entry point ─────────────────────────────────────────────────────────────
extern "C" IGame *entryPoint()
{
    return new GameBreakout;
}
