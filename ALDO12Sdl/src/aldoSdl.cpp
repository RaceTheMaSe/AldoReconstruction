#include "debug.h"
#include "readAldo.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_blendmode.h>
#include <SDL2/SDL_image.h>
#include <SDL2/SDL_keyboard.h>
#include <SDL2/SDL_opengl.h>
#include <SDL2/SDL_render.h>
#include <SDL2/SDL_scancode.h>
#include <SDL2/SDL_stdinc.h>
#include <SDL2/SDL_timer.h>
#include <SDL2/SDL_ttf.h>
#include <SDL2/SDL_video.h>

#include <cassert>
#include <cstdint>
#include <cstdio>
#include <ctime>
#include <stdbool.h>
#include <string>

#ifdef _WIN32
#include "compat.h"
#include <windows.h>
#else
#include <SDL2/SDL_syswm.h>
#include <unistd.h>
#endif

// code is based on the original but slightly changed to work with current plain
// pixel data instead of the 16 bitplane color palettes of cga/ega/vga
// modes in this version the static scene "setup" and game loop functions are
// called every loop, so compared to the dos vga rendering this is more wasteful
// on the system ressources, but has the advantage that things like vanishing
// level geometry like the ladders when picking up gems that lay on top of it
// are redrawn
// x == left/right/horizontal position
// y == top/bottom/vertical position

int16_t width_ = 640;
int16_t height_ = 350;
int16_t fontSize = 12;

SDL_Window *window = nullptr;
SDL_Renderer *renderer = nullptr;
SDL_Texture *surfaceTex = nullptr; // level graphics, gems
SDL_Texture *laddersTex = nullptr; // level ladders
SDL_Texture *dynamicTex = nullptr; // barrels, aldo
SDL_Texture *lineLayTex = nullptr; // vanishing lines
#if defined(DEBUG_DRAW)
SDL_Texture *debugTex = nullptr;
#endif
SDL_Rect windowRect;
TTF_Font *font = nullptr;
const char *font_path =
    "/usr/share/fonts/truetype/freefont/FreeMono.ttf"; // linux and maybe ubuntu
                                                       // specific location

bool isRunning = true;
struct game game;
int numOfKeys =
    SDL_SCANCODE_NUMLOCKCLEAR; // SDL_NUM_SCANCODES; - should be enough
const Uint8 *keyboardState;
bool inputActive = true;

// prototypes
uint8_t readPixel(position pos);
void clearVanishingRenderTarget();

// helper functions
bool odd(int v) { return v & 0x1; }
bool even(int v) { return v & 0x2; }

const uint8_t staticGeo = 0x1;
const uint8_t staticOrLadder = 0x3;
const uint8_t channelStatic = 0x1;
const uint8_t channelLadder = 0x2;

bool isWalkable(const position &pos) { return readPixel(pos) & staticOrLadder; }

bool checkFeet(const position &offset) {
  return isWalkable(game.aldo.pos + game.aldo.bottomCenter + offset);
}

bool checkFeet(int right, int down) { return checkFeet(position(right, down)); }

bool checkAldoRelativePosStatic(int right, int down) {
  return readPixel(game.aldo.pos + position(right, down)) == staticGeo;
}

bool checkAldoRelativePosStaticAndLadder(int right, int down) {
  return readPixel(game.aldo.pos + position(right, down)) == staticOrLadder;
}

uint8_t getRelative(int right, int down) {
  position p = game.aldo.pos + position(right, down);
  debugDraw(p);
  return (readPixel(game.aldo.pos + game.aldo.bottomCenter +
                    position(right, down)) &
          staticOrLadder);
}

uint8_t getFeet(int right, int down) {
  position p = game.aldo.pos + game.aldo.bottomCenter + position(right, down);
  debugDraw(p);
  return (readPixel(game.aldo.pos + game.aldo.bottomCenter +
                    position(right, down)) &
          staticOrLadder);
}

inline bool isOrientedLeft() { return game.aldo.state & MS_MOVE_LEFT; }
inline bool isOrientedRight() { return game.aldo.state & MS_MOVE_RIGHT; }

template <typename T> T clamp(T x, T a, T b) {
  return x < a ? a : x > b ? b : x;
}

// helper functions end

void processEvents() {
  SDL_Event event;
  while (SDL_PollEvent(&event)) {
    switch (event.type) {
    case SDL_QUIT:
      isRunning = false;
      break;
    case SDL_KEYDOWN: {
      // only react to alphanumeric keys on introscreen
      if (game.state <=
              (game.data.version > 2 ? GS_INTROTEXT2 : GS_INTROTEXT) &&
          event.key.keysym.scancode <= SDL_SCANCODE_PAGEDOWN &&
          event.key.keysym.scancode >= SDL_SCANCODE_A) {
        if (game.state == GS_INTRO)
          game.state = GS_INTROTEXT;
        else if (game.state == GS_INTROTEXT)
          game.state = game.data.version > 2
                           ? GS_INTROTEXT2
                           : GS_GAME; // second info screen only in Aldo3 that
                                      // is not supported
        else if (game.state == GS_INTROTEXT2)
          game.state = GS_GAME;
      } else if (game.state <=
                     (game.data.version > 2 ? GS_INTROTEXT2 : GS_INTROTEXT) &&
                 event.key.keysym.scancode <= SDL_SCANCODE_UP &&
                 event.key.keysym.scancode >= SDL_SCANCODE_RIGHT)
        game.state = GS_GAME;
      if (game.state == GS_GAME && SDL_SCANCODE_PAUSE)
        game.state = GS_PAUSED;
      if (game.state == GS_PAUSED)
        game.state = GS_GAME;
      if (game.state == GS_OUTRO)
        isRunning = false;
    }
    }
  }
  keyboardState = SDL_GetKeyboardState(&numOfKeys);
}

void processInput() {
  if (inputActive) // barrier to prevent aldo bug that key is infinately pressed
                   // when active during level transition - not implemented
  {
    game.input.keyRight = keyboardState[SDL_SCANCODE_RIGHT];
    game.input.keyLeft = keyboardState[SDL_SCANCODE_LEFT];
    game.input.keyUp = keyboardState[SDL_SCANCODE_UP];
    game.input.keyDown = keyboardState[SDL_SCANCODE_DOWN];
    game.input.keySpace = keyboardState[SDL_SCANCODE_SPACE];
    game.input.keyEscape = keyboardState[SDL_SCANCODE_ESCAPE];
  } else { // clear input during level transition
    game.input = {};
  }
  if (keyboardState[SDL_SCANCODE_ESCAPE]) {
    isRunning = false;
  }
  // added this to exit with any key
  if (game.state == GS_GAMEOVER) {
    static bool hasReleasedKeys = false;
    if (!game.input.keyRight && !game.input.keyLeft && !game.input.keyUp &&
        !game.input.keyDown && !game.input.keySpace && !game.input.keyEscape)
      hasReleasedKeys = true;
    if (hasReleasedKeys && game.input.keyRight || game.input.keyLeft ||
        game.input.keyUp || game.input.keyDown || game.input.keySpace ||
        game.input.keyEscape)
      isRunning = false;
  }
}

/////////////////
//  Rendering  //
/////////////////

// source: https://iqcode.com/code/other/sdl-render-text - Rubixphys12
void renderText(SDL_Renderer *renderer, int right, int down, const char *text,
                TTF_Font *font) {
  SDL_Color textColor = {255, 255, 255, 0};
  SDL_Color textBackground = {0, 0, 0, 255};
  SDL_Surface *surface =
      TTF_RenderText_Shaded(font, text, textColor, textBackground);
  // SDL_SetSurfaceBlendMode(surface,SDL_BLENDMODE_ADD);
  if (!surface)
    return;
  SDL_Texture *tempTex = SDL_CreateTextureFromSurface(renderer, surface);
  SDL_Rect tempRect;
  tempRect.x = right;
  tempRect.y = down;
  tempRect.w = surface->w;
  tempRect.h = surface->h;
  SDL_RenderCopy(renderer, tempTex, NULL, &tempRect);
  SDL_DestroyTexture(tempTex);
  SDL_FreeSurface(surface);
}

void renderIntroScreen() {
  for (const auto &ig : game.data.introGraphics) {
    SDL_Rect pos;
    pos.h = ig.dim.height;
    pos.w = ig.dim.width;
    pos.x = ig.pos.right;
    pos.y = ig.pos.down;
    SDL_RenderCopy(renderer, ig.tex, NULL, &pos);
  }
}

void renderOutroScreen() {
  // setVideoMode();
  // bios_video_set_all_palette_registers(bx, cx, cs, 0x1719);
  game.scoreString = "Score ";
  if (game.score < 10)
    game.scoreString += std::string("  ");
  else if (game.score < 100)
    game.scoreString += std::string(" ");
  game.scoreString += std::to_string(game.score);
  renderText(renderer, 1, 1, game.scoreString.c_str(), font);
  for (const auto &ig : game.data.outroGraphics) {
    SDL_Rect pos;
    pos.h = ig.dim.height;
    pos.w = ig.dim.width;
    pos.x = ig.pos.right;
    pos.y = ig.pos.down;
    SDL_RenderCopy(renderer, ig.tex, NULL, &pos);
  }
}

void renderAllGone() {
  const auto &ag = game.data.allGone;
  SDL_Rect pos;
  pos.h = ag.dim.height;
  pos.w = ag.dim.width;
  pos.x = ag.pos.right;
  pos.y = ag.pos.down;
  SDL_RenderCopy(renderer, ag.tex, NULL, &pos);
}

void renderIntroText() {
  size_t yOffset = 8;
  for (const auto &it : game.data.introTexts) {
    renderText(renderer, 8, yOffset, it.c_str(), font);
    yOffset += fontSize;
  }
}

void drawRectangle(position pos, const graphic &g) {
  SDL_Rect to;
  to.h = g.dim.height;
  to.w = g.dim.width;
  to.x = pos.right;
  to.y = pos.down;
  SDL_RenderCopy(renderer, g.tex, nullptr, &to);
}

void drawRectangleOutline(position pos, const graphic &gr) {
  SDL_Rect to;
  to.h = gr.dim.height;
  to.w = gr.dim.width;
  to.x = pos.right;
  to.y = pos.down;
#if defined(DEBUG_DRAW)
  uint8_t r, g, b, a;
  SDL_GetRenderDrawColor(renderer, &r, &g, &b, &a);
  SDL_SetRenderDrawColor(renderer, 0, 255, 0, 255);
  SDL_RenderDrawRect(renderer, &to);
  SDL_SetRenderDrawColor(renderer, r, g, b, a);
#endif
}

void drawGraphicLogoPositioned(const logo &g) {
  SDL_Rect to;
  to.h = g.dim.height;
  to.w = g.dim.width;
  to.x = g.pos.right;
  to.y = g.pos.down;
  SDL_RenderCopy(renderer, g.tex, nullptr, &to);
}

void drawGraphicPositioned(const graphicPositioned &g) {
  SDL_Rect to;
  to.h = g.dim.height;
  to.w = g.dim.width;
  to.x = g.pos.right;
  to.y = g.pos.down;
  SDL_RenderCopy(renderer, g.tex, nullptr, &to);
}

void advanceLevel() {
  // clear vanishing platforms
  SDL_SetRenderTarget(renderer, lineLayTex);
  SDL_RenderClear(renderer);

  if (game.currentLevel == game.data.levels.size()) {
    game.levelRound++;
    if (game.levelRound ==
        0) // HACK - no color palette handling in this implementation
      SDL_SetRenderDrawColor(renderer, 160, 160, 160, 255);
    else
      SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    // reset all gems from last round
    for (auto &l : game.data.levels) {
      for (auto &g : l.gems)
        g.collected = false;
    }
  }
  // reset gems if round restarted
  if (game.previousLevel == game.currentLevel) {
    auto &l = game.data.levels[game.currentLevel];
    for (auto &g : l.gems)
      g.collected = false;
  }
  game.barrels.clear();
  clearVanishingRenderTarget();
  game.spawnMode = SM_IDLE;
  game.spawnDelay = 1;

  game.previousLevel = game.currentLevel;
  game.bRoundEnd = false;
  int16_t gameTimeNext =
      (int16_t)gameTimeStart -
      (int16_t)(gameTimeDecrease *
                ((game.currentLevel + 1) +
                 (aldoLifesLeftStart -
                  game.lifesLeft))); // NOTE: own interpretation from
                                     // observation - did not recongized where
                                     // this is calculated;
  if (gameTimeNext <= 0) {
    game.lifesLeft = 0;
    game.gameTime = 0;
    game.bRoundEnd = true;
    game.bGameOver = true;
  } else
    game.gameTime = gameTimeNext;

  struct levelData &lvl =
      game.data.levels[game.currentLevel % game.data.levels.size()];
  for (auto &c : lvl.gems)
    c.type = rand() % 4; // FIXME: rng
  game.aldo.pos = lvl.aldoStartPos;
  game.aldo.state = MS_WALK | MS_MOVE_RIGHT;
  game.aldo.jumpTime = -1;
  game.aldo.airTime = 0;
}

void staticScene() {
  if (game.currentLevel != game.previousLevel ||
      game.bRoundEnd) // retrigger gem rng
    advanceLevel();
  struct levelData &lvl =
      game.data.levels[game.currentLevel % game.data.levels.size()];
  SDL_SetRenderTarget(renderer, surfaceTex);
  for (const auto &p : lvl.platforms)
    for (size_t i = 0; i < p.numOfSegments; ++i)
      drawRectangle(p.pos + position(i * 40, 0), game.data.platform);
  SDL_SetRenderTarget(renderer, laddersTex);
  for (const auto &l : lvl.ladders)
    for (size_t i = 0; i < l.numOfStruts; ++i) {
      position a = l.pos + position(0, i * 12);
      drawRectangle(a, game.data.ladder);
    }
  SDL_SetRenderTarget(renderer, surfaceTex);
  for (const auto &c : lvl.chests)
    drawRectangle(c.pos, game.data.chest);
  for (const auto &bso : lvl.barrelSources)
    drawRectangle(bso.pos, game.data.barrelSource);
  for (const auto &bsi : lvl.barrelSinks)
    drawRectangle(bsi.pos, game.data.barrelSinks);
  for (const auto &g : lvl.gems)
    if (!g.collected)
      drawRectangle(g.pos, game.data.gems[g.type]);
  for (const auto &m : lvl.miscellaneous)
    drawGraphicLogoPositioned(m);
  for (const auto &b : lvl.barriers)
    drawRectangle(b.pos, game.data.barrier);
  for (const auto &f : lvl.fires)
    for (size_t i = 0; i < f.numOfSegments; ++i)
      drawRectangle(f.pos + position(i * f.dim.width, 0), game.data.fire);
  for (const auto &ln : lvl.lines) // there are vanishing lines (color channel
                                   // 3) and non vanishing
  {
    uint8_t r, g, b, a; // FIXME: thats a bit hacked to get a result
    uint8_t r1 = 0, g1 = 0, b1 = 0, a1 = 0;
    SDL_GetRenderDrawColor(renderer, &r, &g, &b, &a);
    if (ln.color == 1)
      g1 = 255;
    else if (ln.color == 3) {
      r1 = 255;
      b1 = 255;
      SDL_SetRenderTarget(renderer, lineLayTex);
    }
    SDL_SetRenderDrawColor(renderer, r1, g1, b1, a1);
    // FIXME: something with this vanishing / dotted line, off by one and
    // drawing into two texture channel is not correct yet...in original this is
    // used to erase one of the two channels when walking across it, so only one
    // and therefore a dotted pattern remains
    for (size_t i = 0; i < ln.width; ++i)
      SDL_RenderDrawPoint(renderer, ln.pos.right + i, ln.pos.down);
    for (size_t i = 0; i < ln.width; ++i)
      SDL_RenderDrawPoint(renderer, ln.pos.right + i, ln.pos.down + 1);
    SDL_SetRenderDrawColor(renderer, r, g, b, a);
    if (ln.color == 3)
      SDL_SetRenderTarget(renderer, surfaceTex);
  }
}

void clearRenderTargets() {
  color c(0, 0, 0, 128);
  SDL_SetRenderDrawColor(renderer, c.r, c.g, c.b, c.a);
  SDL_RenderClear(renderer);
  SDL_SetRenderTarget(renderer, laddersTex);
  SDL_RenderClear(renderer);
  SDL_SetRenderTarget(renderer, dynamicTex);
  SDL_RenderClear(renderer);
  SDL_SetRenderTarget(renderer, surfaceTex);
  SDL_RenderClear(renderer);
#if defined(DEBUG_DRAW)
  SDL_SetRenderTarget(renderer, debugTex);
  SDL_RenderClear(renderer);
#endif
}

void clearVanishingRenderTarget() {
  color c(0, 0, 0, 128);
  SDL_SetRenderDrawColor(renderer, c.r, c.g, c.b, c.a);
  SDL_SetRenderTarget(renderer, lineLayTex);
  SDL_RenderClear(renderer);
}

void drawBackground(color c) {
  SDL_SetRenderDrawColor(renderer, c.r, c.g, c.b, c.a);
  SDL_RenderDrawRect(renderer, &windowRect);
}

void drawOverlayText() {
  game.timeString = std::to_string(game.gameTime);
  game.scoreString = game.timeString + std::string(" ");
  if (game.score < 10)
    game.scoreString += std::string("  ");
  else if (game.score < 100)
    game.scoreString += std::string(" ");
  game.scoreString += std::to_string(game.score);
  renderText(renderer, 1, 1, game.scoreString.c_str(), font);

  size_t yPos = 100;
  for (size_t i = 0; i < game.lifesLeft; ++i)
    drawRectangle(position(yPos + i * 24, 1), game.data.aldoStatic);
}

void composeAndRender() {
  SDL_SetRenderTarget(renderer, nullptr);
  SDL_RenderCopy(renderer, surfaceTex, nullptr, &windowRect);
  SDL_RenderCopy(renderer, laddersTex, nullptr, &windowRect);
  SDL_RenderCopy(renderer, dynamicTex, nullptr, &windowRect);
#if defined(DEBUG_DRAW)
  SDL_RenderCopy(renderer, debugTex, nullptr, &windowRect);
#endif
  SDL_RenderPresent(renderer);
}

// read from surface, ladder and vanishing platform texture and return those
// encoded in bits 0 (surface,platforms) and 1 (ladder)
uint8_t
readPixel(position pos) // FIXME: this is essential to get right ... aldo relies
                        // on reading the color channels that contains
                        // collidable geometry - so best would be to keep that
                        // data in system memory and not read from gpu memory to
                        // avoid the data transfer
{
  SDL_Rect where;
  where.x = pos.right;
  where.y = pos.down;
  where.h = 1;
  where.w = 1;
  uint32_t pixelSurface = 0, pixelLadder = 0, pixelVanishing = 0;
  SDL_Texture *currRt = SDL_GetRenderTarget(renderer);
  SDL_SetRenderTarget(renderer, surfaceTex);
  SDL_RenderReadPixels(renderer, &where, 0, &pixelSurface, 1);
  SDL_SetRenderTarget(renderer, laddersTex);
  SDL_RenderReadPixels(renderer, &where, 0, &pixelLadder, 1);
  SDL_SetRenderTarget(renderer, lineLayTex);
  SDL_RenderReadPixels(renderer, &where, 0, &pixelVanishing, 1);
  SDL_SetRenderTarget(renderer, currRt);
  uint8_t result = 0;
  if ((pixelSurface & 0x00FFFFFF) || (pixelVanishing & 0x00FFFFFF))
    result |= channelStatic;
  if (pixelLadder & 0x00FFFFFF)
    result |= channelLadder;
  return result;
}

void vanishLine() {
  color c;
  SDL_Texture *currRt = SDL_GetRenderTarget(renderer);
  SDL_SetRenderTarget(renderer, lineLayTex);
  SDL_GetRenderDrawColor(renderer, &c.r, &c.g, &c.b, &c.a);
  SDL_SetRenderDrawColor(renderer, 0, 0, 0, 0);
  SDL_RenderDrawPoint(renderer, game.aldo.pos.down + game.aldo.dim.height,
                      game.aldo.pos.right + game.aldo.dim.width / 2);
  SDL_RenderDrawPoint(renderer, game.aldo.pos.down + game.aldo.dim.height + 1,
                      game.aldo.pos.right + game.aldo.dim.width / 2);
  SDL_SetRenderDrawColor(renderer, c.r, c.g, c.b, c.a);
  SDL_SetRenderTarget(renderer, currRt);
}

///////////////////
// Ladder checks //
///////////////////

bool isOnLadder(const position &pos) {
  const auto &ladders =
      game.data.levels[game.currentLevel % game.data.levels.size()].ladders;
  for (const auto &l : ladders) {
    if (pos.right > l.pos.right && pos.right < l.pos.right + l.dim.width &&
        pos.down > l.pos.down && pos.down < l.pos.down + l.dim.height)
      return true;
  }
  return false;
}

bool isAldoOnLadder() {
  return isOnLadder(game.aldo.pos + game.aldo.bottomCenter);
}

bool isAldoOnLadderUpCheck() {
  game.aldo.pos.down -= 2;
  bool bIsOnLadder = isAldoOnLadder();
  game.aldo.pos.down += 2;
  if (bIsOnLadder)
    fprintf(stdout, "Ladder up\n");
  return bIsOnLadder;
}

bool isAldoOnLadderDownCheck() {
  game.aldo.pos.down += 2;
  bool bIsOnLadder = isAldoOnLadder();
  game.aldo.pos.down -= 2;
  if (bIsOnLadder)
    fprintf(stdout, "Ladder down\n");
  return bIsOnLadder;
}

/////////////////
//  Movement   //
/////////////////

#define MOVE_LEFT MS_MOVE_LEFT | MS_WALK
#define MOVE_RIGHT MS_MOVE_RIGHT | MS_WALK
#define MOVE_DOWN MS_LADDER_ACTION | MS_LADDER_DOWN
#define MOVE_UP MS_LADDER_ACTION | MS_LADDER_UP
#define JUMP_RIGHT MS_JUMP | MS_MOVE_RIGHT
#define JUMP_LEFT MS_JUMP | MS_MOVE_LEFT

#define MOVE_SIDEWAYS (MS_MOVE_RIGHT | MS_MOVE_LEFT)

#define APPLY_UP()                                                             \
  game.aldo.state = MOVE_UP;                                                   \
  game.aldo.pos.down -= 2

#define APPLY_DOWN()                                                           \
  game.aldo.state = MOVE_DOWN;                                                 \
  game.aldo.pos.down += 2

#define APPLY_LEFT()                                                           \
  game.aldo.state = MOVE_LEFT;                                                 \
  game.aldo.pos.right -= 2

#define APPLY_RIGHT()                                                          \
  game.aldo.state = MOVE_RIGHT;                                                \
  game.aldo.pos.right += 2

#define APPLY_JUMP_LEFT()                                                      \
  game.aldo.state = JUMP_LEFT;                                                 \
  game.aldo.pos.right -= 2

#define APPLY_JUMP_RIGHT()                                                     \
  game.aldo.state = JUMP_RIGHT;                                                \
  game.aldo.pos.right += 2

#define SLIDE_LEFT() game.aldo.pos.right -= 2

#define SLIDE_RIGHT() game.aldo.pos.right += 2

#define STOP_JUMP() game.aldo.jumpTime = 31 - game.aldo.jumpTime

void movementSolidGround() {
  if (game.input.keySpace == false) {
    uint8_t rp = getFeet(-1, 0);
    if (rp == staticOrLadder) // potentially vanishing lines
      vanishLine();
    else if (rp == 0 && getFeet(-3, 0) == 0 && getFeet(1, 0) == 0) {
      game.aldo.state = MS_FALL;
      return;
    }
    if (game.input.keyUp) {
      if (isAldoOnLadderUpCheck()) {
        APPLY_UP();
        return;
      }
    }
    if (game.input.keyDown) {
      if (isAldoOnLadderDownCheck()) {
        APPLY_DOWN();
        return;
      }
    }
    if (game.input.keyRight) {
      APPLY_RIGHT();
    } else if (game.input.keyLeft) {
      APPLY_LEFT();
    }
  } else // jump input
  {
    game.aldo.jumpTime = -1;
    if (game.input.keyRight)
      game.aldo.state = JUMP_RIGHT;
    else // biased to left
      game.aldo.state = JUMP_LEFT;
  }
}

void movementJump() {
  if (game.input.keyRight) {
    APPLY_JUMP_RIGHT();
  } else if (game.input.keyLeft) {
    APPLY_JUMP_LEFT();
  } else {
    // begin fall after half time
    if (!isAldoOnLadder() &&
        game.aldo.jumpTime >
            15) // FIXME: replace 15 with 30 so fall does not trigger on regular
                // jump without direction input, but that removed the ability to
                // jump up on platforms
      goto startFall;
    else
      game.aldo.state = MS_JUMP;
  }
  if (game.aldo.jumpTime != 30) {
    game.aldo.jumpTime++;
    assert(game.aldo.jumpTime < game.data.jumpTrajectory.size());
    int verticalChange = game.data.jumpTrajectory[game.aldo.jumpTime];
    if (verticalChange != 0) {
      // negativ == up, positive == down
      if (verticalChange < 1) {
        // if hit ceiling, apply jump but start fall part in next loop
        int16_t currHeight = -verticalChange;
        do {
          if (checkAldoRelativePosStatic(15, 1 + currHeight)) {
            STOP_JUMP();
            break; // apply jump
          }
          currHeight--;
        } while (currHeight);
      }
      // else if downwards trajectory AND sideways movement input -
      else if ((game.aldo.state & MOVE_SIDEWAYS) == 0) {
        int16_t numLoops = verticalChange;
        int16_t currHeight = verticalChange;
        do {
          if (checkAldoRelativePosStaticAndLadder(15, 30 + currHeight))
            goto startFall;
          numLoops--;
          currHeight++;
        } while (numLoops);
      }
    }
    game.aldo.pos.down += verticalChange;
    return;
  }
startFall:
  game.aldo.state ^= MS_JUMP; // FIXME: XOR ... should mask out MS_JUMP instead?
  game.aldo.state |= MS_FALL;
}

void movementFall() {
  game.aldo.airTime++;
  if (checkFeet(-3, 0) || checkFeet(-1, 0) || checkFeet(1, 0)) {
    // stop fall
    game.aldo.airTime = 0;
    if (game.input.keyRight)
      game.aldo.state = MOVE_RIGHT;
    else // prefer to orient left
      game.aldo.state = MOVE_LEFT;
  } else // keep falling
    game.aldo.pos.down += 2;
}

void movementLadder() {
  if (game.input.keyUp) {
    if (isAldoOnLadder()) {
      APPLY_UP();
      return;
    }
    game.aldo.pos.down -= 2;
  } else if (game.input.keyDown) {
    if (isAldoOnLadder()) {
      APPLY_DOWN();
      return;
    }
  }
  game.aldo.state = MS_WALK;
}

/////////////////
// Collisions  //
/////////////////

bool collisionWithBarrels() {
  const position &apos = game.aldo.pos;
  for (const auto &b : game.barrels) {
    if ((apos.down + 4 <= b.pos.down + (b.dim.height - b.off.y) &&
         apos.down + 27 >= b.pos.down + b.off.y) &&
        (apos.right + 14 <= b.pos.right + (b.dim.width + b.off.x) &&
         apos.right + 24 >= b.pos.right + b.off.x))
      return true;
  }
  return false;
}

bool collisionCheckChest() {
  const struct aldo &a = game.aldo;
  for (const auto &c :
       game.data.levels[game.currentLevel % game.data.levels.size()].chests) {
    if (a.pos.right + a.chestOff.width >= c.pos.right &&
        a.pos.right + a.chestOff.width <= c.pos.right + c.dim.width &&
        a.pos.down + a.chestOff.height >= c.pos.down &&
        a.pos.down + a.chestOff.height <= c.pos.down + c.dim.height)
      return true;
  }
  return false;
}

bool collisionCheckGems() {
  const struct aldo &a = game.aldo;
  auto &gems =
      game.data.levels[game.currentLevel % game.data.levels.size()].gems;
  for (size_t i = 0; i < gems.size();) {
    auto &g = gems[i];
    if (!g.collected) {
      if ((a.pos.right + 16 >= g.pos.right &&
           a.pos.right + 16 <= g.pos.right + g.dim.width) &&
          (a.pos.down + 15 >= g.pos.down &&
           a.pos.down + 15 <= g.pos.down + g.dim.height)) {
        g.collected = true;
        game.gameTime = std::min(game.gameTime + 22, 99);
        return true;
      }
    }
    ++i;
  }
  return false;
}

bool collisionWithFire() {
  const position &apos = game.aldo.pos;
  const auto &lvlIndex = game.currentLevel % game.data.levels.size();
  const auto &lvl = game.data.levels[lvlIndex];
  for (const auto &f : lvl.fires) {
    if ((apos.right + 16 >= f.pos.right &&
         apos.right + 16 <= f.pos.right + (f.dim.width * f.numOfSegments)) &&
        (apos.down + 26 >= f.pos.down &&
         apos.down + 26 <= f.pos.down + f.dim.height)) {
      return true;
    }
  }
  return false;
}

void collisionChecks() {
  collisionCheckGems();
  if (collisionCheckChest()) {
    game.bRoundEnd = true;
    game.currentLevel++;
    game.score += game.gameTime;
  }
  if (game.input.keyEscape) {
    game.bWaitForUserAcceptOnExit = false;
    game.bRoundEnd = true;
    game.bGameOver = true;
  }
  if (collisionWithBarrels() || collisionWithFire()) {
    game.bRoundEnd = true;
    game.lifesLeft--;
  }
}

/////////////////
//   Barrels   //
/////////////////

#define BARREL_LEFT() b.pos.right -= 2

#define BARREL_RIGHT() b.pos.right += 2

#define BARREL_FALL() b.pos.down += 2

#define BARREL_FALL_REVERT() b.pos.down -= 2

// rand() - original does a dos system time api call
#define BARREL_DECIDE_DIR()                                                    \
  if (odd(rand()))                                                             \
    b.state = (BS_DIR_LEFT | BS_ANIM_CLEAR | BS_ROLLING);                      \
  else                                                                         \
    b.state = (BS_DIR_RIGHT | BS_ANIM_CLEAR | BS_ROLLING)

#define BARREL_CHANGE_DIR() b.state ^= (BS_DIR_LEFT | BS_DIR_RIGHT)

#define BS_FREE_FALL (BS_FALLING | BS_FREE_FALL)

#define BARREL_CENTER position(11, 11)
#define BARREL_BOTTOM_CENTER position(11, 13)
#define BARREL_BOTTOM_LEFT position(9, 13)
#define BARREL_BOTTOM_RIGHT position(13, 13)

#define BARREL_NO_SURFACE()                                                    \
  !isWalkable(b.pos + BARREL_BOTTOM_LEFT) &&                                   \
      !isWalkable(b.pos + BARREL_BOTTOM_CENTER) &&                             \
      !isWalkable(b.pos + BARREL_BOTTOM_RIGHT)

#define BARREL_LEFT_OBSTACLE()                                                 \
  readPixel(b.pos + position(0, 8)) == staticGeo ||                            \
      readPixel(b.pos + position(-1, 8)) == staticGeo || isAtLeftEnd(b)

#define BARREL_RIGHT_OBSTACLE()                                                \
  readPixel(b.pos + position(20, 8)) == staticGeo ||                           \
      readPixel(b.pos + position(21, 8)) == staticGeo || isAtRightEnd(b)

#define BARREL_MOVING_RIGHT() (b.state & BS_DIR_RIGHT) == 0

#define BARREL_ON_LADDER_RAND()                                                \
  isOnLadder(b.pos + BARREL_BOTTOM_CENTER) &&                                  \
      game.currentTime & 0xC /* randomizer */ && !isAtTopEnd(b)

void spawnBarrel() {
  if (game.barrels.size() < MAX_NUMBER_OF_BARRELS) {
    time_t currTime = time(nullptr);
    bool sameSecond = currTime == game.currentTime;
    game.currentTime = currTime;
    if (sameSecond)
      return;
    if (odd(game.cycleCounter))
      return;
    std::vector<barrelSource> &sources =
        game.data.levels[game.currentLevel % game.data.levels.size()]
            .barrelSources;
    barrelSource *from = &sources[0];
    if (sources.size() > 1 && even(game.currentTime)) {
      from = &sources[1];
      if (sources.size() > 2 && even(game.cycleCounter))
        from = &sources[2]; // what about more than three in Aldo2?
    }
    game.barrels.emplace_back(barrel(from->pos));
  } else
    game.spawnMode = SM_GROUP_DONE;
}

graphic animBarrelAtlas(const barrel &b) {
  const auto &anims = game.data.barrelAnims;
  if (b.state & BS_ANIM_CLEAR)
    return anims.clear;
  if (b.state & BS_FREE_FALL)
    return anims.fall;
  if (b.state & BS_LADDER_FALL)
    return anims.fall;
  return anims.rotate[(b.pos.right / 2) % 8];
}

void animBarrels() {
  for (auto &ba : game.barrels) {
    graphic anim = animBarrelAtlas(ba);
    ba.state &= ~BS_ANIM_CLEAR;
    SDL_Rect pos;
    pos.h = anim.dim.height;
    pos.w = anim.dim.width;
    pos.x = ba.pos.right & ~0x7;
    pos.y = ba.pos.down;
    SDL_RenderCopy(renderer, anim.tex, NULL, &pos);
#if defined(DEBUG_DRAW)
    uint8_t r, g, b, a;
    SDL_GetRenderDrawColor(renderer, &r, &g, &b, &a);
    SDL_SetRenderDrawColor(renderer, 0, 255, 0, 255);
    SDL_RenderDrawRect(renderer, &pos);
    SDL_SetRenderDrawColor(renderer, r, g, b, a);
#endif
  }
}

bool isOutsideSink(const barrelSink &s, const barrel &b) {
  // negated intersection test, according to
  // https://helloacm.com/rectangle-intersection-test/ and
  // https://stackoverflow.com/questions/2752349/fast-rectangle-to-rectangle-intersection
  position barrelTopLeft = b.pos;
  position barrelBottomRight =
      barrelTopLeft + position(b.dim.width, b.dim.height);
  position sinkTopLeft = s.pos;
  position sinkBottomRight = sinkTopLeft + position(s.dim.width, s.dim.height);
  if (!(barrelTopLeft.right > sinkBottomRight.right ||
        barrelTopLeft.down > sinkBottomRight.down ||
        barrelBottomRight.right < sinkTopLeft.right ||
        barrelBottomRight.down < sinkTopLeft.down))
    return false;
  return true;
}

bool isAtRightEnd(const barrel &b) {
  return b.pos.right >= 611; // + b.dim.width >= width_;
}

bool isAtLeftEnd(const barrel &b) {
  return b.pos.right < 4; // + b.dim.width < 0;
}

bool isAtTopEnd(const barrel &b) { return b.pos.down > -14; }
bool isAtEnd(const barrel &b) { return b.pos.down <= -12; }

void removeIfFinished(barrel &b, size_t &i) {
  const auto &levelIdx = game.currentLevel % game.data.levels.size();
  const auto &sinks = game.data.levels[levelIdx].barrelSinks;
  for (const auto &s : sinks) {
    if (!isOutsideSink(s, b)) {
      game.barrels.erase(game.barrels.begin() + i);
      if (game.barrels.empty()) {
        // new round of barrel spawns
        game.spawnMode = SM_IDLE;
        game.spawnDelay = 100;
      }
      return;
    }
  }
  ++i;
}

void updateBarrels() {
  if (game.spawnMode == SM_IDLE) {
    game.spawnDelay--;
    if (game.spawnDelay == 0)
      game.spawnMode = SM_SPAWN;
  } else if (game.spawnMode == SM_SPAWN) {
    spawnBarrel();
  }
  for (size_t i = 0; i < game.barrels.size();) {
    auto &b = game.barrels[i];
    if (b.state & BS_ROLLING) {
      if (BARREL_ON_LADDER_RAND())
        b.state = BS_LADDER_FALL;
      else {
        if (BARREL_NO_SURFACE()) {
          b.state = BS_FALLING;
        } else {
          if (BARREL_MOVING_RIGHT()) {
            if (BARREL_LEFT_OBSTACLE())
              BARREL_CHANGE_DIR();
            BARREL_LEFT();
          } else {
            if (BARREL_RIGHT_OBSTACLE())
              BARREL_CHANGE_DIR();
            BARREL_RIGHT();
          }
        }
      }
    } else if (b.state & BS_FALLING) {
      if (BARREL_NO_SURFACE()) {
        BARREL_FALL();
      } else {
        BARREL_DECIDE_DIR();
      }
    } else { // TAKE LADDER
      BARREL_FALL();
      bool droppedOutOfScreen = isAtEnd(b);
      if (!isOnLadder(b.pos + BARREL_CENTER)) {
        BARREL_FALL_REVERT();
        if (readPixel(b.pos + BARREL_CENTER) & staticGeo) {
          BARREL_DECIDE_DIR();
        } else {
          b.state = BS_FREE_FALL;
        }
      }
    }
    removeIfFinished(b, i);
  }
}

/////////////////
// Animations  //
/////////////////

graphic animRun() {
  const auto &anims = game.data.aldoAnims;
  uint16_t x = game.aldo.pos.right & 0x1F;
  if (!isOrientedRight())
    return anims.runLeft[x % anims.runLeft.size()];
  else
    return anims.runRight[x % anims.runRight.size()];
}

graphic animJump() {
  const auto &anims = game.data.aldoAnims;
  if (isOrientedRight())
    return anims.jumpRight;
  else
    return anims.jumpLeft;
}

graphic animFall() { return game.data.aldoAnims.fall; }

graphic animLadder() {
  return game.data.aldoAnims.ladder[game.aldo.pos.down & 0x07];
}

void animAldo(const graphic &anim) {
  SDL_Rect pos;
  pos.h = anim.dim.width;
  pos.w = anim.dim.height;
  pos.x = game.aldo.pos.right;
  pos.y = game.aldo.pos.down;
#if defined(DEBUG_DRAW)
  uint8_t r, g, b, a;
  SDL_GetRenderDrawColor(renderer, &r, &g, &b, &a);
  SDL_SetRenderDrawColor(renderer, 255, 0, 0, 255);
  SDL_RenderDrawRect(renderer, &pos);
  SDL_SetRenderDrawColor(renderer, r, g, b, a);
#endif
  SDL_RenderCopy(renderer, anim.tex, NULL, &pos);
}

void drawAnims(const graphic &aldoAnim) {
  SDL_SetRenderTarget(renderer, dynamicTex);
  animAldo(aldoAnim);
  animBarrels();
}

/////////////////
// Game logic  //
/////////////////

void countDown() {
  // skip the sync wait from original
  time_t timeSinceEpoch = time(nullptr);
  if (timeSinceEpoch != game.lastTimeCheckSecond) // one second has passed
  {
    game.lastTimeCheckSecond = timeSinceEpoch;
    size_t time = game.gameTime--;
    if (time == 1) // time is up
    {
      game.bRoundEnd = true;
      game.lifesLeft--;
    }
  }
  game.cycleCounter++;
}

graphic moveAldo() {
  // aldo movement
  struct aldo &aldo = game.aldo;
  graphic aldoAnim;
  if (aldo.state & MS_WALK) {
    movementSolidGround();
    aldoAnim = animRun();
  } else if (aldo.state &
             MS_JUMP) { // FIXME: falling part of jump not obvious
                        // if handled here or as movement in air
                        // difference is falling state instead of jump during
                        // fall part if no sideways movement
    movementJump();
    aldoAnim = animJump();
  } else if (aldo.state & MS_FALL) {
    movementFall();
    if (game.aldo.airTime <= 3)
      aldoAnim = animJump();
    else
      aldoAnim = animFall();
  } else if (aldo.state & MS_LADDER_ACTION) {
    movementLadder();
    aldoAnim = animLadder();
  }

  // FIXME: this slide triggers on normal walk and jump movement
  // if (aldo.state & (MS_WALK | MS_JUMP)) // sliding of a ledge
  // {
  //   // has right edge?
  //   if (getRelative(24, 25) == staticGeo || getRelative(25, 25) == staticGeo)
  //     SLIDE_LEFT();
  //   else {
  //     // has left edge ?
  //     if (getRelative(4, 25) == staticGeo)
  //       SLIDE_RIGHT();
  //     else if (getRelative(3, 25) == staticGeo)
  //       SLIDE_LEFT();
  //     // else don't slide
  //   }
  // }
  // moved bound check to always be run, as there can be situations, like in
  // aldo3 when spawned at the border, you can walk off the platform and break
  // the game by falling through the floor and with a buffer overflow land on
  // the top platform unable to interact with objects, so basically half-dead
  // until time is up
  game.aldo.pos.right =
      clamp<int16_t>(game.aldo.pos.right, 0, width_ - game.aldo.dim.width);
  game.aldo.pos.down =
      clamp<int16_t>(game.aldo.pos.down, 0, height_ - game.aldo.dim.height);
  return aldoAnim;
}

void gameLoop() {
  game.tickTock = true; //! game.tickTock; // original does this to load balance
  // if (game.tickTock)    // barrel movement in half the loops
  updateBarrels();
  countDown();
  graphic aldoAnim = moveAldo();
  drawAnims(aldoAnim);
  collisionChecks();
}

void checkGameRulesAndExitOrRestart() {
  if (game.lifesLeft) {
    int16_t numOfWaitCalls = 30;
    if (game.bWaitForUserAcceptOnExit == false)
      return;
    do {
      usleep(10000); // 300ms
      --numOfWaitCalls;
    } while (numOfWaitCalls);
  } else
    game.bGameOver = true;
  if (game.bGameOver) {
    drawGraphicPositioned(game.data.allGone);
    game.state = GS_GAMEOVER;
  }
}

/////////////////////
// Init / shutdown //
/////////////////////

int initSDL() {
  // Initialisation
  if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS) != 0) {
    printf("Unable to init SDL : %s", SDL_GetError());
    return -1;
  }

  if (IMG_Init(IMG_INIT_PNG) == 0) {
    fprintf(stderr, "%s", "Error SDL2_image Initialization");
    return -2;
  }

  TTF_Init();
  font = TTF_OpenFont(font_path, fontSize);
  if (font == NULL) {
    fprintf(stderr, "error: font not found\n");
    exit(-3);
  }

  bool fullscreen = false;
  Uint32 flags = SDL_WINDOW_OPENGL;
  if (fullscreen)
    flags |= SDL_WINDOW_FULLSCREEN_DESKTOP;
  int16_t windowWidth = width_ * (fullscreen ? 1 : 2);
  int16_t windowHeight = height_ * (fullscreen ? 1 : 2);
  SDL_Rect wRect;
  SDL_GetDisplayBounds(0, &wRect);
  window = SDL_CreateWindow("ALDO with SDL",
                            /*SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,*/
                            wRect.w - windowWidth, wRect.h - windowHeight,
                            windowWidth, windowHeight, flags);
  if (window == NULL) {
    printf("Unable to create window : %s", SDL_GetError());
    return -4;
  }

  renderer = SDL_CreateRenderer(
      window, -1, SDL_RENDERER_SOFTWARE /*SDL_RENDERER_ACCELERATED*/);
  if (renderer == NULL) {
    printf("Unable to create renderer : %s", SDL_GetError());
    return -5;
  }

  surfaceTex =
      SDL_CreateTexture(renderer, 0, SDL_TEXTUREACCESS_TARGET, width_, height_);
  laddersTex =
      SDL_CreateTexture(renderer, 0, SDL_TEXTUREACCESS_TARGET, width_, height_);
  dynamicTex =
      SDL_CreateTexture(renderer, 0, SDL_TEXTUREACCESS_TARGET, width_, height_);
  lineLayTex =
      SDL_CreateTexture(renderer, 0, SDL_TEXTUREACCESS_TARGET, width_, height_);
#if defined(DEBUG_DRAW)
  debugTex =
      SDL_CreateTexture(renderer, 0, SDL_TEXTUREACCESS_TARGET, width_, height_);
#endif
  SDL_SetTextureBlendMode(surfaceTex, SDL_BLENDMODE_NONE);
  SDL_SetTextureBlendMode(laddersTex, SDL_BLENDMODE_ADD);
  SDL_SetTextureBlendMode(dynamicTex, SDL_BLENDMODE_ADD);
  SDL_SetTextureBlendMode(lineLayTex, SDL_BLENDMODE_ADD);
  SDL_SetTextureColorMod(surfaceTex, 255, 255, 255);
  SDL_SetTextureColorMod(laddersTex, 255, 255, 255);
  SDL_SetTextureColorMod(dynamicTex, 255, 255, 255);
  SDL_SetTextureColorMod(lineLayTex, 255, 255, 255);
  SDL_SetTextureAlphaMod(surfaceTex, 255);
  SDL_SetTextureAlphaMod(laddersTex, 255);
  SDL_SetTextureAlphaMod(dynamicTex, 255);
  SDL_SetTextureAlphaMod(lineLayTex, 255);

#if defined(DEBUG_DRAW)
  SDL_SetTextureBlendMode(debugTex, SDL_BLENDMODE_ADD);
  SDL_SetTextureColorMod(debugTex, 255, 255, 255);
  SDL_SetTextureAlphaMod(debugTex, 255);
#endif
  if (dynamicTex == NULL || surfaceTex == NULL || laddersTex == NULL ||
      lineLayTex == NULL) {
    printf("Unable to create texture : %s", SDL_GetError());
    return -6;
  }

  windowRect.h = height_;
  windowRect.w = width_;

  // insane stuff
  srand(666);
  if (fullscreen)
    SDL_RenderSetScale(renderer, 4.f, 4.f);
  else
    SDL_RenderSetScale(renderer, 2.f, 2.f);
  return 0;
}

void sdlShutdown() {
  SDL_DestroyTexture(surfaceTex);
  SDL_DestroyTexture(laddersTex);
  SDL_DestroyTexture(dynamicTex);
  SDL_DestroyTexture(lineLayTex);
#if defined(DEBUG_DRAW)
  SDL_DestroyTexture(debugTex);
#endif
  SDL_DestroyWindow(window);
  SDL_DestroyRenderer(renderer);
  IMG_Quit();
  TTF_Quit();
  SDL_Quit();
}

int main(int argc, char **argv) {
  if (argc < 2) {
    fprintf(stdout, "\
A non working reinterpretation - loads resources from \"Aldo´s Adventures\" and \"Aldo Again\" binaries\n\n\
Usage: AldoSDL [NumBarrels] Path-To-ALDO[2].exe\n\
[] is an optional argument\n\n\
Example: \"AldoSDL ALDO.EXE\" (in same dir)\n\
Example: \"AldoSDL 4 C:\\DosGames\\ALDO2.EXE\"\n\n");
    exit(0);
  }
  int returnCode = initSDL();
  if (returnCode != 0)
    exit(returnCode);
  bool hasBarrelArg = false;
  // read num of barrels
  if (argc > 1 && strlen(argv[1]) == 1) {
    char numChar = *argv[1];
    if (numChar >= '1' && numChar <= '7') // check range 1-7, default is 8
      MAX_NUMBER_OF_BARRELS = numChar & 0x0F;
    hasBarrelArg = true;
  }
  if (argc >= 2)
    readAndExtractAldoFiles(argv[hasBarrelArg ? 2 : 1], game.data, renderer);
  else {
    fprintf(stderr, "Failed to read aldo binary");
    exit(-1);
  }
  if (game.data.version > 1) // aldo2 enforces minimum four barrels
    MAX_NUMBER_OF_BARRELS = std::max(MAX_NUMBER_OF_BARRELS, (uint8_t)4);
  game.state = GS_INTRO;
  struct levelData &lvl =
      game.data.levels[game.currentLevel % game.data.levels.size()];
  game.aldo.pos = lvl.aldoStartPos;
  game.aldo.state = MS_WALK;
  // game and render loop
  while (isRunning) {
    int32_t start = (int32_t)SDL_GetTicks(); // NOTE: overflow after ~24,5 days
    processEvents();
    processInput();
    clearRenderTargets();
    switch (game.state) {
    case GS_NONE:
      break;
    case GS_INTRO:
      renderIntroScreen();
      break;
    case GS_INTROTEXT:
      renderIntroText();
      break;
    case GS_GAME:
      if (game.levelRound == 0) // HACK to emulate the different color palettes
                                // used between first and consecutive rounds
        drawBackground(color(160, 160, 160, 255));
      else
        drawBackground(color(0, 0, 0, 255));
      staticScene(); // redraw every frame - original does it only once, thats
                     // why some static scenary gets removed, e.g. if collecting
                     // gems
      gameLoop();
      drawOverlayText();
      checkGameRulesAndExitOrRestart();
      break;
    case GS_OUTRO:
      renderOutroScreen();
      break;
    case GS_GAMEOVER:
      renderAllGone();
      break;
    default:
      break;
    }
#ifdef DEBUG_LOG
    fprintf(stdout, "Aldo Pos: %i,%i - State: 0x%X - Input: 0x%X\n",
            game.aldo.pos.right, game.aldo.pos.down, game.aldo.state,
            *(uint8_t *)&game.input);
#endif
    SDL_SetRenderTarget(renderer, nullptr);
    composeAndRender();

    int32_t end = (int32_t)SDL_GetTicks();
    int32_t frameTime = std::max(0, end - start);
    // debug addition:
    int32_t sleepTime = std::max(0, 1000 * 20 - frameTime);
    if (sleepTime > 0)
#ifdef DEBUG_SLOWMOTION
      usleep(80000);
#else
      usleep(sleepTime);
#endif
  }
  sdlShutdown();
  return 0;
}
