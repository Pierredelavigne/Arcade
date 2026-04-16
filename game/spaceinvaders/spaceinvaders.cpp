/*
** Arcade Project
** game/spaceinvaders/spaceinvaders.cpp
** Description: Space Invaders game plugin
*/

#include "../../include/Game.hpp"
#include <cstdlib>
#include <ctime>
#include <sys/time.h>

// ─── Constants ───────────────────────────────────────────────────────────────
static const int GRID_W        = 38;
static const int SHIP_ROW      = 17;
static const int ALIEN_ROWS    = 3;
static const int ALIEN_COLS    = 10;
static const int ALIEN_OFFX    = 4;
static const int ALIEN_OFFY    = 3;
static const int ALIEN_SPACING = 3;
static const int MOVE_FRAMES   = 20; // alien moves every N frames
static const int SHOOT_FRAMES  = 40; // alien shoots every N frames
static const long FRAME_US     = 40000; // ~25fps

// ─── Class declaration ────────────────────────────────────────────────────────
class GameSpaceInvaders : public IGame {
public:
    GameSpaceInvaders();
    ~GameSpaceInvaders();

    void   start()   override;
    void   stop()    override {}
    void   inpsend(ArcadeObject::Touche) override;
    void   setname(std::string name)     override { _user = name; }
    std::string nameget()                override { return "spaceinvaders"; }
    std::vector<ArcadeObject::IObjects *> getObjs() override;

private:
    int  _shipX;
    bool _aliens[ALIEN_ROWS][ALIEN_COLS];
    int  _alienDX;
    int  _alienOffX; // horizontal offset of the whole group
    int  _alienOffY; // vertical offset of the whole group
    std::vector<std::pair<int,int>> _bullets;
    std::vector<std::pair<int,int>> _alienBullets;
    int  _point, _lives;
    int  _play;     // 0=wait 1=run 2=gameover 3=win
    int  _frame;
    int  _shootTimer;

    ArcadeObject::Touche _inp;
    std::vector<ArcadeObject::IObjects *> _obj;
    std::string _user;
    struct timeval _last;

    void resetGame();
    bool frameReady();
    void update();
    void moveAliens();
    void movePlayerBullets();
    void moveAlienBullets();
    void alienShoot();
    void checkCollisions();
    bool aliensLeft();
    int  lowestAlienRow();
    void delobj();
    void creavec();
    void addWalls();
};

// ─── Constructor / Destructor ─────────────────────────────────────────────────
GameSpaceInvaders::GameSpaceInvaders()
    : _shipX(18), _alienDX(1), _alienOffX(0), _alienOffY(0),
      _point(0), _lives(3), _play(0), _frame(0), _shootTimer(0),
      _inp(ArcadeObject::NO_INPUT)
{
    srand(static_cast<unsigned>(time(nullptr)));
    for (int r = 0; r < ALIEN_ROWS; r++)
        for (int c = 0; c < ALIEN_COLS; c++)
            _aliens[r][c] = true;
    gettimeofday(&_last, nullptr);
}

GameSpaceInvaders::~GameSpaceInvaders()
{
    delobj();
}

// ─── IGame ───────────────────────────────────────────────────────────────────
void GameSpaceInvaders::inpsend(ArcadeObject::Touche in)
{
    _inp = in;
}

std::vector<ArcadeObject::IObjects *> GameSpaceInvaders::getObjs()
{
    return _obj;
}

// ─── Helpers ─────────────────────────────────────────────────────────────────
bool GameSpaceInvaders::frameReady()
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

void GameSpaceInvaders::resetGame()
{
    _shipX      = 18;
    _alienDX    = 1;
    _alienOffX  = 0;
    _alienOffY  = 0;
    _point      = 0;
    _lives      = 3;
    _play       = 0;
    _frame      = 0;
    _shootTimer = 0;
    _bullets.clear();
    _alienBullets.clear();
    for (int r = 0; r < ALIEN_ROWS; r++)
        for (int c = 0; c < ALIEN_COLS; c++)
            _aliens[r][c] = true;
}

bool GameSpaceInvaders::aliensLeft()
{
    for (int r = 0; r < ALIEN_ROWS; r++)
        for (int c = 0; c < ALIEN_COLS; c++)
            if (_aliens[r][c]) return true;
    return false;
}

int GameSpaceInvaders::lowestAlienRow()
{
    for (int r = ALIEN_ROWS - 1; r >= 0; r--)
        for (int c = 0; c < ALIEN_COLS; c++)
            if (_aliens[r][c]) return r;
    return -1;
}

// ─── Update ──────────────────────────────────────────────────────────────────
void GameSpaceInvaders::moveAliens()
{
    if (_frame % MOVE_FRAMES != 0) return;

    // check if group hits a wall
    bool hitWall = false;
    for (int r = 0; r < ALIEN_ROWS && !hitWall; r++) {
        for (int c = 0; c < ALIEN_COLS && !hitWall; c++) {
            if (!_aliens[r][c]) continue;
            int ax = ALIEN_OFFX + _alienOffX + c * ALIEN_SPACING + _alienDX;
            if (ax <= 0 || ax >= GRID_W) hitWall = true;
        }
    }

    if (hitWall) {
        _alienDX  = -_alienDX;
        _alienOffY++;
    } else {
        _alienOffX += _alienDX;
    }

    // check if aliens reached the ship row
    int lowest = lowestAlienRow();
    if (lowest >= 0) {
        int bottomY = ALIEN_OFFY + _alienOffY + lowest;
        if (bottomY >= SHIP_ROW - 1) {
            _play = 2; // game over
        }
    }
}

void GameSpaceInvaders::movePlayerBullets()
{
    for (auto &b : _bullets) b.second--;
    _bullets.erase(
        std::remove_if(_bullets.begin(), _bullets.end(),
            [](const std::pair<int,int>& b){ return b.second <= 0; }),
        _bullets.end()
    );
}

void GameSpaceInvaders::moveAlienBullets()
{
    for (auto &b : _alienBullets) b.second++;
    _alienBullets.erase(
        std::remove_if(_alienBullets.begin(), _alienBullets.end(),
            [](const std::pair<int,int>& b){ return b.second >= 19; }),
        _alienBullets.end()
    );

    // check if alien bullet hits player
    for (auto it = _alienBullets.begin(); it != _alienBullets.end(); ) {
        if (it->second == SHIP_ROW && it->first >= _shipX && it->first < _shipX + 3) {
            it = _alienBullets.erase(it);
            _lives--;
            if (_lives <= 0) _play = 2;
        } else {
            ++it;
        }
    }
}

void GameSpaceInvaders::alienShoot()
{
    _shootTimer++;
    if (_shootTimer < SHOOT_FRAMES) return;
    _shootTimer = 0;

    // pick a random column that has at least one alien, shoot from the bottom alien in that col
    std::vector<int> activeCols;
    for (int c = 0; c < ALIEN_COLS; c++)
        for (int r = 0; r < ALIEN_ROWS; r++)
            if (_aliens[r][c]) { activeCols.push_back(c); break; }

    if (activeCols.empty()) return;
    int col = activeCols[rand() % activeCols.size()];

    // find bottom alien in that column
    for (int r = ALIEN_ROWS - 1; r >= 0; r--) {
        if (_aliens[r][col]) {
            int bx = ALIEN_OFFX + _alienOffX + col * ALIEN_SPACING;
            int by = ALIEN_OFFY + _alienOffY + r + 1;
            _alienBullets.push_back({bx, by});
            break;
        }
    }
}

void GameSpaceInvaders::checkCollisions()
{
    for (auto bit = _bullets.begin(); bit != _bullets.end(); ) {
        bool hit = false;
        for (int r = 0; r < ALIEN_ROWS && !hit; r++) {
            for (int c = 0; c < ALIEN_COLS && !hit; c++) {
                if (!_aliens[r][c]) continue;
                int ax = ALIEN_OFFX + _alienOffX + c * ALIEN_SPACING;
                int ay = ALIEN_OFFY + _alienOffY + r;
                if (bit->first == ax && bit->second == ay) {
                    _aliens[r][c] = false;
                    _point += 10;
                    hit = true;
                }
            }
        }
        if (hit) bit = _bullets.erase(bit);
        else     ++bit;
    }

    if (!aliensLeft()) _play = 3; // win
}

void GameSpaceInvaders::update()
{
    if (_play == 0) {
        if (_inp == ArcadeObject::SPACE || _inp == ArcadeObject::ENTER)
            _play = 1;
        return;
    }
    if (_play == 2 || _play == 3) {
        if (_inp == ArcadeObject::SPACE) resetGame();
        return;
    }

    _frame++;

    // player movement
    if (_inp == ArcadeObject::ARROW_LEFT && _shipX > 1) _shipX--;
    if (_inp == ArcadeObject::ARROW_RIGHT && _shipX + 3 < GRID_W) _shipX++;

    // player shoot
    if (_inp == ArcadeObject::SPACE && _bullets.empty())
        _bullets.push_back({_shipX + 1, SHIP_ROW - 1});

    movePlayerBullets();
    moveAliens();
    alienShoot();
    moveAlienBullets();
    checkCollisions();
}

void GameSpaceInvaders::start()
{
    if (!frameReady()) {
        creavec();
        return;
    }
    update();
    creavec();
}

// ─── Object building ─────────────────────────────────────────────────────────
void GameSpaceInvaders::delobj()
{
    for (auto *o : _obj) delete o;
    _obj.clear();
}

void GameSpaceInvaders::addWalls()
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

void GameSpaceInvaders::creavec()
{
    delobj();
    addWalls();

    // aliens
    for (int r = 0; r < ALIEN_ROWS; r++) {
        for (int c = 0; c < ALIEN_COLS; c++) {
            if (_aliens[r][c]) {
                int x = ALIEN_OFFX + _alienOffX + c * ALIEN_SPACING;
                int y = ALIEN_OFFY + _alienOffY + r;
                _obj.push_back(new ArcadeAObject(ArcadeObject::ALIEN, x, y));
            }
        }
    }

    // player ship (3 cells wide)
    for (int p = 0; p < 3; p++)
        _obj.push_back(new ArcadeAObject(ArcadeObject::SHIP, _shipX + p, SHIP_ROW));

    // player bullets
    for (const auto &b : _bullets)
        _obj.push_back(new ArcadeAObject(ArcadeObject::BULLET, b.first, b.second));

    // alien bullets
    for (const auto &b : _alienBullets)
        _obj.push_back(new ArcadeAObject(ArcadeObject::ALIEN_BULLET, b.first, b.second));

    // HUD
    _obj.push_back(new ArcadeAObject(ArcadeObject::TEXTE, 1, 1,
        "Score: " + std::to_string(_point)));
    _obj.push_back(new ArcadeAObject(ArcadeObject::TEXTE, 22, 1,
        "Lives: " + std::to_string(_lives)));

    if (_play == 0)
        _obj.push_back(new ArcadeAObject(ArcadeObject::TEXTE, 11, 10,
            "SPACE to start"));
    if (_play == 2)
        _obj.push_back(new ArcadeAObject(ArcadeObject::TEXTE, 9, 10,
            "GAME OVER - SPACE reset"));
    if (_play == 3)
        _obj.push_back(new ArcadeAObject(ArcadeObject::TEXTE, 12, 10,
            "YOU WIN! - SPACE reset"));
}

// ─── Entry point ─────────────────────────────────────────────────────────────
extern "C" IGame *entryPoint()
{
    return new GameSpaceInvaders;
}
