#pragma once
#include "SDL2/SDL_render.h"
#include <cstdint>
#include <string>
#include <vector>

struct position {
  position() {}
  position(uint16_t r, uint16_t d) : right(r), down(d) {}
  position operator+(const position &rhs) const {
    position p(right, down);
    p.right += rhs.right;
    p.down += rhs.down;
    return p;
  }
  int16_t right = 0;
  int16_t down = 0;
};

struct dimension {
  dimension() {}
  dimension(uint16_t w, uint16_t h) : width(w), height(h) {}
  uint16_t width = 0;
  uint16_t height = 0;
};

struct frame {
  frame() {}
  frame(size_t t, size_t b, uint16_t l, uint16_t r)
      : top(t), bottom(b), left(l), right(r) {}
  uint16_t top = 0;
  uint16_t bottom = 0;
  uint16_t left = 0;
  uint16_t right = 0;
};

struct offset {
  offset(int x_, int y_) : x(x_), y(y_) {}
  uint16_t x = 0;
  uint16_t y = 0;
};

struct platform {
  uint8_t numOfSegments;
  position pos;
};

struct ladder {
  uint8_t numOfStruts;
  position pos;
  dimension dim = dimension(5, 19);
};

struct chest {
  position pos;
  dimension dim = dimension(20, 24);
};

struct barrelSource {
  position pos;
  dimension dim = dimension(20, 24);
};

struct barrelSink {
  position pos;
  dimension dim = dimension(20, 24);
};

struct gem {
  position pos;
  dimension dim = dimension(24, 24);
  size_t type = 0;
  bool collected = false;
};

struct logo {
  ~logo() {
    // if(renderer && tex)
    //   SDL_DestroyTexture(tex);
  }
  position pos;
  dimension dim;
  std::string filename;
  SDL_Texture *tex;
  SDL_Renderer *renderer;
};

struct barrier {
  position pos;
};

struct fire {
  uint8_t numOfSegments;
  position pos;
  dimension dim = dimension(32, 8);
  position off; // FIXME: clarify if this is offset or what
};

struct line {
  uint8_t color;
  position pos;
  uint16_t width;
};

enum barrelMoveStateMask : uint8_t {
  BS_NONE = 0,
  BS_ROLLING = 0x01,
  BS_FALLING = 0x02,
  BS_LADDER_START = 0x04,
  BS_UNKNOWN2 = 0x08, // maybe unused - above are states, below are flags
  BS_ANIM_TURN = 0x10,
  BS_NON_SOLID = 0x20, // fire ... or solid geom???
  BS_DIR_LEFT = 0x40,
  BS_DIR_RIGHT = 0x80
};

struct barrelMoveState {
  bool isSolidGround : 1;
  bool isFallingMaybe : 1;
  bool unkown0 : 1;
  bool unkown1 : 1;
  bool solid2 : 1;
  bool unkown3 : 1;
  bool dir2 : 1;
  bool isRightOrLeft : 1;
};

struct inputState {
  bool keyRight : 1;
  bool keyLeft : 1;
  bool keyUp : 1;
  bool keyDown : 1;
  bool unused : 1;
  bool keySpace : 1;
  bool keyEscape : 1;
};

enum barrelSpawnMode : uint8_t {
  SM_NONE = 0,
  SM_WAITING = 1,
  SM_SPAWN = 2,
  SM_GROUP_DONE = 8
};

struct barrel {
  barrel(position startPos) : pos(startPos) {}
  position pos;
  dimension dim = dimension(15, 11); // was 15/11 32/13
  offset off = offset(5, 2);         // collision check
  uint8_t state = BS_FALLING;
};

struct moveState {
  bool isLeft : 1;
  bool isLadder : 1;
  bool isSolidGround : 1;
  bool isJump : 1;
  // the following states are used in further movement processing, the above are
  // in the input routines
  bool isLadder2 : 1;
  bool isFalling : 1;
  bool isLadderDown : 1;
  bool isMovingRight : 1;
};

enum moveStateMask : uint8_t {
  MS_NONE = 0x0,
  MS_MOVE_LEFT = 0x1,
  MS_LADDER_UP = 0x2,
  MS_WALK = 0x4,
  MS_JUMP = 0x8,
  MS_LADDER_ACTION = 0x10,
  MS_FALL = 0x20,
  MS_LADDER_DOWN = 0x40,
  MS_MOVE_RIGHT = 0x80
};

struct color {
  color(uint8_t red, uint8_t green, uint8_t blue, uint8_t alpha)
      : r(red), g(green), b(blue), a(alpha) {}
  color() {}
  uint8_t r = 0;
  uint8_t g = 0;
  uint8_t b = 0;
  uint8_t a = 0;
};

struct graphicPositioned readImage(FILE *image, long fileOffset,
                                   const char *filename, bool hasPositionInfo,
                                   int sizeX, int sizeY, int numColorsOverride,
                                   int aldoVersion, SDL_Renderer *renderer);

struct graphicPositioned {
  graphicPositioned(){};
  graphicPositioned(size_t addr) : originalAddress(addr) {}
  ~graphicPositioned() {
    // if(renderer && tex)
    //   SDL_DestroyTexture(tex);
  }
  void load(FILE *binary, SDL_Renderer *rend) {
    renderer = rend;
    struct graphicPositioned temp =
        readImage(binary, originalAddress, "tmp", true, dim.height, dim.width,
                  0, 1, renderer);
    tex = temp.tex;
    pos = temp.pos;
    dim = temp.dim;
  }
  SDL_Texture *tex = nullptr;
  SDL_Renderer *renderer = nullptr;
  position pos = {};
  dimension dim = dimension(0, 0);
  size_t originalAddress = 0;
};

struct graphic {
  graphic(){};
  graphic(size_t addr, dimension d = dimension(0, 0))
      : originalAddress(addr), dim(d) {}
  ~graphic() {
    // if(renderer && tex)
    //   SDL_DestroyTexture(tex);
  }
  void load(FILE *binary, SDL_Renderer *rend) {
    renderer = rend;
    struct graphicPositioned temp =
        readImage(binary, originalAddress, "tmp", false, dim.height, dim.width,
                  0, 1, renderer);
    tex = temp.tex;
    dim = temp.dim;
  }
  size_t originalAddress = 0;
  dimension dim = dimension(0, 0);
  SDL_Texture *tex = nullptr;
  SDL_Renderer *renderer = nullptr;
};

struct aldo {
  position pos;
  dimension dim = dimension(20, 8);
  uint8_t state; // moveState
  int8_t jumpTime = 0;
  int16_t airTime = 0;
  frame chestOff = frame(15, 15, 16, 16);
  frame barrelOff = frame(27, 4, 14, 24);
  position bottomCenter = position(16, 30);
};

struct palette { // vga rgbRGB 6-bit patterns - this will be challenging to
                 // recreate in modern rendering frameworks - all the hard work
                 // has been done in e.g. DosBox, so the question is, should
                 // this effort be continued
  uint8_t color01;
  uint8_t color02;
  uint8_t color03;
  uint8_t color04;
  uint8_t color05;
  uint8_t color06;
  uint8_t color07;
  uint8_t color08;
  uint8_t color09;
  uint8_t color10;
  uint8_t color11;
  uint8_t color12;
  uint8_t color13;
  uint8_t color14;
  uint8_t color15;
  uint8_t color16;
  uint8_t border;
};

struct levelData {
  std::vector<platform> platforms;
  std::vector<ladder> ladders;
  std::vector<chest> chests;
  std::vector<barrelSource> barrelSources;
  std::vector<barrelSink> barrelSinks;
  std::vector<gem> gems;
  std::vector<logo>
      miscellaneous; // logos, graphics and non standard platforms, decorations
  std::vector<barrier> barriers;
  std::vector<fire> fires;
  std::vector<line> lines;
  position aldoStartPos;
  std::string
      name;      // will be filled manually as its only visible in the graphics
  long introFct; // ptr into binary - aldo2 has levels with multiple variants to
                 // choose from
  palette colors; // aldo2 only
};

struct textureAtlasAldo {
  textureAtlasAldo() {}
  textureAtlasAldo(size_t addr, size_t numOfRunAnims, size_t numOfLadderAnims,
                   size_t addrFall, size_t addrLadder, SDL_Renderer *rend)
      : originalAddress(addr), renderer(rend) {
    size_t currAddr = originalAddress;
    for (size_t i = 0; i < numOfRunAnims; ++i) {
      runRight.emplace_back(graphic(currAddr, dim));
      currAddr += 0x100;
    }
    for (size_t i = 0; i < numOfRunAnims; ++i) {
      runLeft.emplace_back(graphic(currAddr, dim));
      currAddr += 0x100;
    }
    jumpRight = graphic(currAddr, dim);
    currAddr += 0x100;
    jumpLeft = graphic(currAddr, dim);
    currAddr = addrFall;
    fall = graphic(currAddr, dim);
    currAddr = addrLadder;
    for (size_t i = 0; i < numOfLadderAnims; ++i) {
      ladder.emplace_back(graphic(currAddr, dim));
      currAddr += 0x100;
    }
  }
  void load(FILE *binary) {
    for (auto &rr : runRight)
      rr.load(binary, renderer);
    for (auto &rl : runLeft)
      rl.load(binary, renderer);
    for (auto &l : ladder)
      l.load(binary, renderer);
    jumpLeft.load(binary, renderer);
    jumpRight.load(binary, renderer);
    fall.load(binary, renderer);
  }
  size_t originalAddress = 0;
  dimension dim = dimension(4, 32);
  graphic jumpLeft;
  graphic jumpRight;
  graphic fall;
  std::vector<graphic> runLeft;
  std::vector<graphic> runRight;
  std::vector<graphic> ladder;
  // implementation specific
  SDL_Renderer *renderer;
};

struct textureAtlasBarrel {
  textureAtlasBarrel() {}
  textureAtlasBarrel(size_t addr, size_t num, SDL_Renderer *rend)
      : originalAddress(addr), renderer(rend) {
    size_t currAddr = originalAddress;
    for (size_t i = 0; i < num; ++i) {
      rotate.emplace_back(graphic(currAddr, dim));
      currAddr += 0x68;
    }
    fall = graphic(currAddr, dim);
    clear = graphic(currAddr, dim);
  }
  void load(FILE *binary) {
    for (auto &r : rotate)
      r.load(binary, renderer);
    fall.load(binary, renderer);
    clear.load(binary, renderer);
  }
  size_t originalAddress = 0;
  dimension dim = dimension(4, 13);
  graphic fall;
  graphic
      clear; // just for completeness, should not be used with "modern" renderer
  std::vector<graphic> rotate;
  // implementation specific
  SDL_Renderer *renderer;
};

struct gameData {
  gameData(FILE *binary = nullptr, SDL_Renderer *rend = nullptr)
      : image(binary), renderer(rend){};
  void load() {
    platform.load(image, renderer);
    ladder.load(image, renderer);
    chest.load(image, renderer);
    for (auto &g : gems)
      g.load(image, renderer);
    barrelSource.load(image, renderer);
    barrelSinks.load(image, renderer);
    barrier.load(image, renderer);
    fire.load(image, renderer);
    aldoStatic.load(image, renderer);
    for (auto &ig : introGraphics)
      ig.load(image, renderer);
    for (auto &og : outroGraphics)
      og.load(image, renderer);
    allGone.load(image, renderer);
    aldoAnims.load(image);
    barrelAnims.load(image);
  }
  std::vector<levelData> levels;
  // static graphics data
  graphic platform;
  graphic ladder;
  graphic chest;
  std::vector<graphic> gems;
  graphic barrelSource;
  graphic barrelSinks;
  graphic barrier;
  graphic fire;
  graphic aldoStatic;
  std::vector<graphicPositioned> introGraphics;
  std::vector<graphicPositioned> outroGraphics;
  graphicPositioned allGone;
  textureAtlasAldo aldoAnims;
  textureAtlasBarrel barrelAnims;
  std::vector<std::string> introTexts;
  std::vector<int16_t> jumpTrajectory;
  int version = 1;
  // implementation specifics
  FILE *image = nullptr;
  SDL_Renderer *renderer;
};

enum gameState {
  GS_NONE,
  GS_INTRO,
  GS_INTROTEXT,
  GS_INTROTEXT2, // not in Aldo1
  GS_GAME,
  GS_PAUSED, // not in Aldo1
  GS_OUTRO,  // not in Aldo1
  GS_GAMEOVER
};

static uint8_t gameTimeStart = 96;
static uint8_t gameTimeDecrease = 3;
static uint8_t aldoLifesLeftStart = 4;
static uint8_t MAX_NUMBER_OF_BARRELS = 8;

struct game {
  inputState input;
  uint8_t numOfActiveBarrels = MAX_NUMBER_OF_BARRELS;
  uint8_t gameTime =
      gameTimeStart; // original does it like 0x96  - really 96 seconds, so
                     // every nibble represents one digit of the time
  gameState state = GS_NONE;
  size_t currentLevel = 0;
  size_t previousLevel = 0;
  size_t levelRound = 0;
  std::string timeString;
  std::string scoreString;
  size_t score = 0;
  int8_t lifesLeft = aldoLifesLeftStart;
  bool tickTock = false;
  barrelSpawnMode spawnMode = SM_WAITING;
  size_t spawnDelay = 1;
  struct aldo aldo;
  std::vector<barrel> barrels;
  uint16_t
      currentTime; // hundreth of a second accuracy in original with dos api
  time_t lastTimeCheckSecond;
  bool bRoundEnd = false;
  size_t cycleCounter = 0;
  bool bWaitForUserAcceptOnExit = false;
  bool bGameOver = false;
  bool debug = true; // draw sprite boundaries
  struct gameData data;
};

int readAndExtractAldoFiles(const char *filename, struct gameData &target,
                            SDL_Renderer *renderer);
