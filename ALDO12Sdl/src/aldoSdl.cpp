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

#include <array>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <ctime>
#include <stdbool.h>
#include <string>
#include <time.h>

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

// video mode: EGA 16-color according to
// http://www.techhelpmanual.com/89-video_memory_layouts.html
const int16_t width_ = 640;
const int16_t height_ = 350;
const int16_t fontSize = 12;

SDL_Window *window = nullptr;
SDL_Renderer *renderer = nullptr;
SDL_Texture *surfaceTex = nullptr; // level graphics, gems
SDL_Texture *laddersTex = nullptr; // level ladders
SDL_Texture *dynamicTex = nullptr; // barrels, aldo
SDL_Texture *lineLayTex = nullptr; // vanishing lines
SDL_Texture *composeTex = nullptr; //
// rawImage encodes the color palette in each pixel before it gets rendered
// later in the process ... this is needed so readPixel works reliably
std::array<std::array<uint8_t, width_>, height_> rawImage;
// draw functions to emulate the 16 color mode
void draw(const graphic &g, const position &pos) {
  size_t currRow = 0;
  for (size_t r = 0; r < rawImage.size(); ++r) {
    if (r >= pos.down && r < pos.down + g.dim.height) {
      size_t currColumn = 0;
      for (size_t c = 0; c < rawImage[r].size(); ++c) {
        if (c >= pos.right && c < pos.right + g.dim.width) {
          uint8_t colorIndex = g.rawImg[currRow * g.dim.width + currColumn++];
          if (colorIndex != (uint8_t)-1)
            rawImage[r][c] = colorIndex;
        }
      }
      currRow++;
    }
  }
}

void draw(const graphicPositioned &gp) {
  size_t currRow = 0;
  for (size_t r = 0; r < rawImage.size(); ++r) {
    if (r >= gp.pos.down && r < gp.pos.down + gp.dim.height) {
      size_t currColumn = 0;
      for (size_t c = 0; c < rawImage[r].size(); ++c) {
        if (c >= gp.pos.right && c < gp.pos.right + gp.dim.width) {
          uint8_t colorIndex = gp.rawImg[currRow * gp.dim.width + currColumn++];
          if (colorIndex != (uint8_t)-1)
            rawImage[r][c] = colorIndex;
        }
      }
      currRow++;
    }
  }
}

void draw(const logo &l) {
  size_t currRow = 0;
  for (size_t r = 0; r < rawImage.size(); ++r) {
    if (r >= l.pos.down && r < l.pos.down + l.dim.height) {
      size_t currColumn = 0;
      for (size_t c = 0; c < rawImage[r].size(); ++c) {
        if (c >= l.pos.right && c < l.pos.right + l.dim.width) {
          uint8_t colorIndex = l.rawImg[currRow * l.dim.width + currColumn++];
          if (colorIndex != (uint8_t)-1)
            rawImage[r][c] = colorIndex;
        }
      }
      currRow++;
    }
  }
}

void drawBackground(uint8_t palette) {
  for (auto &r : rawImage)
    for (auto &c : r)
      c = palette;
}

void renderRawImage() {
  uint8_t r, g, b, a;
  SDL_GetRenderDrawColor(renderer, &r, &g, &b, &a);
  SDL_Texture *target = SDL_GetRenderTarget(renderer);
  SDL_SetRenderTarget(renderer, composeTex);
  for (size_t r = 0; r < rawImage.size(); ++r) {
    for (size_t c = 0; c < rawImage[r].size(); ++c) {
      uint8_t color[4];
      *(uint32_t *)color = colorPaletteToRgba(rawImage[r][c]);
      SDL_SetRenderDrawColor(renderer, color[0], color[1], color[2], color[3]);
      SDL_RenderDrawPoint(renderer, c, r);
    }
  }
  SDL_SetRenderTarget(renderer, target);
  SDL_SetRenderDrawColor(renderer, r, g, b, a);
}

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
void initVanishingRenderTarget();

// helper functions
bool odd(int v) { return v & 0x1; }
bool even(int v) { return v & 0x2; }

const uint8_t staticGeo = 0x1;
const uint8_t ladderOrVanishing = 0x2;
const uint8_t staticOrLadder = 0x3;
const uint8_t channelStatic = 0x1;
const uint8_t channelLadder = 0x2;

bool isWalkable(const position &pos) { return readPixel(pos) & staticOrLadder; }

bool checkFeet(const position &offset) {
  return isWalkable(game.aldo.pos + game.aldo.bottomCenter + offset);
}

bool checkFeet(int right, int down) { return checkFeet(position(right, down)); }

bool checkAldoRelativePosStatic(int right, int down) {
  position p = game.aldo.pos + position(right, down);
  return readPixel(p) == staticGeo;
}

bool checkAldoRelativePosStaticAndLadder(int right, int down) {
  position p = game.aldo.pos + position(right, down);
  return readPixel(p) == staticOrLadder;
}

uint8_t getRelative(int right, int down) {
  position p = game.aldo.pos + position(right, down);
  return readPixel(p) & staticOrLadder;
}

uint8_t getFeet(int right, int down) {
  position p = game.aldo.pos + game.aldo.bottomCenter + position(right, down);
  // debugDraw(p);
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
  draw(g, pos);
}

void drawLadderOutline(const ladder &l) {
  SDL_Rect to;
  to.h = l.dim.height;
  to.w = l.dim.width;
  to.x = l.pos.right;
  to.y = l.pos.down;
  drawRect(to, color(255, 255, 0, 255));
}

void drawGraphicLogoPositioned(const logo &g) {
  SDL_Rect to;
  to.h = g.dim.height;
  to.w = g.dim.width;
  to.x = g.pos.right;
  to.y = g.pos.down;
  SDL_RenderCopy(renderer, g.tex, nullptr, &to);
  draw(g);
}

void drawGraphicPositioned(const graphicPositioned &g) {
  SDL_Rect to;
  to.h = g.dim.height;
  to.w = g.dim.width;
  to.x = g.pos.right;
  to.y = g.pos.down;
  SDL_RenderCopy(renderer, g.tex, nullptr, &to);
  draw(g);
}

void drawBackground() {
  uint8_t r, g, b, a;
  uint8_t bg[4];
  *(uint32_t *)bg = ega6bitTo32bitArgb(colorBackground);
  drawBackground(colorBackground);
  SDL_SetRenderTarget(renderer, composeTex);
  SDL_GetRenderDrawColor(renderer, &r, &g, &b, &a);
  SDL_SetRenderDrawColor(renderer, bg[0], bg[1], bg[2], bg[3]);
  SDL_RenderFillRect(renderer, &windowRect);
  SDL_SetRenderDrawColor(renderer, r, g, b, a);
}

void advanceLevel() {
  if (game.currentLevel == game.data.levels.size()) {
    game.levelRound++;
    game.currentLevel = 0;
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
  initVanishingRenderTarget();
  game.spawnMode = SM_IDLE;
  game.spawnDelay = 1;

  game.previousLevel = game.currentLevel;
  game.bRoundEnd = false;
  // NOTE: own interpretation from
  // observation - did not recongized where
  // this is calculated;
  int16_t gameTimeNext =
      (int16_t)gameTimeStart -
      (int16_t)(gameTimeDecrease *
                (game.data.levels.size() * game.levelRound +
                 (game.currentLevel + 1) + (aldoLifes - game.lifesLeft)));

  if (gameTimeNext <= 0) {
    game.lifesLeft = 0;
    game.gameTime = 0;
    game.bRoundEnd = true;
    game.bGameOver = true;
  } else
    game.gameTime = gameTimeNext;

  struct levelData &lvl = game.data.levels[game.currentLevel];
  for (auto &c : lvl.gems)
    c.type = rand() % 4; // FIXME: rng
  game.aldo.pos = lvl.startPos;
  game.aldo.state = MS_WALK | MS_MOVE_RIGHT;
  game.aldo.jumpTime = -1;
  game.aldo.airTime = 0;
}

void staticScene() {
  if (game.currentLevel != game.previousLevel ||
      game.bRoundEnd) // retrigger gem rng
    advanceLevel();
  struct levelData &lvl = game.data.levels[game.currentLevel];
  drawBackground();
  SDL_SetRenderTarget(renderer, surfaceTex);
  for (const auto &p : lvl.platforms)
    for (size_t i = 0; i < p.numOfSegments; ++i)
      drawRectangle(p.pos + position(i * 40, 0), game.data.platform);
  SDL_SetRenderTarget(renderer, laddersTex);
  for (const auto &l : lvl.ladders) {
    for (size_t i = 0; i < l.numOfStruts; ++i) {
      position a = l.pos + position(0, i * 12);
      drawRectangle(a, game.data.ladder);
    }
    // drawLadderOutline(l);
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
}

void clearRenderTargets() {
  color c(0, 0, 0, 0);
  SDL_SetRenderDrawColor(renderer, c.r, c.g, c.b, c.a);
  SDL_RenderClear(renderer);
  SDL_SetRenderTarget(renderer, laddersTex);
  SDL_RenderClear(renderer);
  SDL_SetRenderTarget(renderer, dynamicTex);
  SDL_RenderClear(renderer);
  SDL_SetRenderTarget(renderer, surfaceTex);
  SDL_RenderClear(renderer);
  SDL_SetRenderTarget(renderer, composeTex);
  SDL_RenderClear(renderer);
#if defined(DEBUG_DRAW)
  SDL_SetRenderTarget(renderer, debugTex);
  SDL_RenderClear(renderer);
#endif
}

void clearVanishingRenderTarget() {
  SDL_Texture *previousTex = SDL_GetRenderTarget(renderer);
  uint8_t r, g, b, a;
  SDL_GetRenderDrawColor(renderer, &r, &g, &b, &a);
  color c(0, 0, 0, 0);
  SDL_SetRenderDrawColor(renderer, c.r, c.g, c.b, c.a);
  SDL_SetRenderTarget(renderer, lineLayTex);
  SDL_RenderClear(renderer);
  SDL_SetRenderDrawColor(renderer, r, g, b, a);
  SDL_SetRenderTarget(renderer, previousTex);
}

void initVanishingRenderTarget() {
  uint8_t r, g, b, a;
  SDL_GetRenderDrawColor(renderer, &r, &g, &b, &a);
  SDL_SetRenderDrawColor(renderer, 0, 0, 0, 0);
  SDL_SetRenderTarget(renderer, lineLayTex);
  SDL_RenderClear(renderer);
  const auto &lvl = game.data.levels[game.currentLevel];
  for (const auto &ln : lvl.lines) {
    color c = ln.color == 3 ? color(255, 0, 255, 255) : color(0, 255, 0, 255);
    SDL_SetRenderDrawColor(renderer, c.r, c.g, c.b, c.a);
    // FIXME: draw is not correct - there is something wrong with a few lines in
    // "Vanishing Alley"
    for (size_t i = 0; i < ln.width; ++i)
      SDL_RenderDrawPoint(renderer, ln.pos.right + i, ln.pos.down);
    for (size_t i = 0; i < ln.width; ++i)
      SDL_RenderDrawPoint(renderer, ln.pos.right + i, ln.pos.down + 1);
  }
  SDL_SetRenderDrawColor(renderer, r, g, b, a);
}

void drawBackground(color c) {
  SDL_SetRenderTarget(renderer, surfaceTex);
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
  renderRawImage();
  SDL_SetRenderTarget(renderer, nullptr);
  SDL_RenderCopy(renderer, composeTex, nullptr, &windowRect);
  // SDL_RenderCopy(renderer, surfaceTex, nullptr, &windowRect);
  // SDL_RenderCopy(renderer, laddersTex, nullptr, &windowRect);
  SDL_RenderCopy(renderer, dynamicTex, nullptr, &windowRect);
  // SDL_RenderCopy(renderer, lineLayTex, nullptr, &windowRect);
#if defined(DEBUG_DRAW)
  SDL_RenderCopy(renderer, debugTex, nullptr, &windowRect);
#endif
  SDL_RenderPresent(renderer);
}

// read from surface, ladder and vanishing platform texture and return those
// encoded in bits 0 (surface,platforms) and 1 (ladder) - still not correct
uint8_t
readPixel(position pos) // FIXME: this is essential to get right ... Aldo relies
                        // on reading the color channels that contains
                        // collidable geometry - best would be to keep that
                        // data in system memory and not read from gpu memory to
                        // avoid the data transfer, that is very slow and not
                        // playable without hardware acceleration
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
  if ((pixelSurface & 0x0000FF00) || (pixelVanishing & 0x0000FF00))
    result |= channelStatic;
  if (pixelLadder & 0x000000FF || (pixelVanishing & 0x00FF00FF))
    result |= channelLadder;
  return result;
}

void vanishLine() {
  const position pos = game.aldo.pos + game.aldo.bottomCenter + position(-1, 0);
  color c;
  SDL_Texture *currentRenderTarget = SDL_GetRenderTarget(renderer);
  SDL_SetRenderTarget(renderer, lineLayTex);
  SDL_GetRenderDrawColor(renderer, &c.r, &c.g, &c.b, &c.a);
  SDL_SetRenderDrawColor(renderer, 0, 0, 0, 0);
  SDL_RenderDrawPoint(renderer, pos.right, pos.down);
  SDL_RenderDrawPoint(renderer, pos.right, pos.down + 1);
  SDL_SetRenderDrawColor(renderer, c.r, c.g, c.b, c.a);
  // #if defined(DEBUG_DRAW)
  //   SDL_SetRenderTarget(renderer, debugTex);
  //   debugDraw(pos);
  //   debugDraw(pos + position(0, 1));
  // #endif
  SDL_SetRenderTarget(renderer, currentRenderTarget);
}

///////////////////
// Ladder checks //
///////////////////

const uint8_t ladderMargin = 5;

bool isOnLadder(const position &pos) {
  const auto &ladders = game.data.levels[game.currentLevel].ladders;
  for (const auto &l : ladders) {
    if (pos.right >= l.pos.right + ladderMargin &&
        pos.right <= l.pos.right + l.dim.width - ladderMargin &&
        pos.down >= l.pos.down && pos.down <= l.pos.down + l.dim.height)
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
  return bIsOnLadder;
}

bool isAldoOnLadderDownCheck() {
  game.aldo.pos.down += 2;
  bool bIsOnLadder = isAldoOnLadder();
  game.aldo.pos.down -= 2;
  return bIsOnLadder;
}

/////////////////
//  Movement   //
/////////////////

#define MOVE_LEFT MS_MOVE_LEFT | MS_WALK
#define MOVE_RIGHT MS_MOVE_RIGHT | MS_WALK
#define MOVE_DOWN MS_ON_LADDER | MS_LADDER_DOWN
#define MOVE_UP MS_ON_LADDER | MS_LADDER_UP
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

void movementWalk() {
  if (game.input.keySpace) {
    game.aldo.jumpTime = -1;
    if (game.input.keyRight)
      game.aldo.state = JUMP_RIGHT;
    else // biased to left as this also includes no input
      game.aldo.state = JUMP_LEFT;
  } else {
    uint8_t rp = getFeet(-1, 0);
    if (rp == ladderOrVanishing) // potentially vanishing lines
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
        game.aldo.jumpTime > 15) // FIXME: fall state on downwards trajectory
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
      if (verticalChange <= 0) {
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
  game.aldo.state = game.aldo.state ^
                    MS_JUMP; // FIXME: XOR ... should mask out MS_JUMP instead?
  game.aldo.state |= MS_FALL;
}

void movementFall() {
  ++game.aldo.airTime;
  if (checkFeet(-3, 0) || checkFeet(-1, 0) || checkFeet(1, 0)) {
    // stop fall
    game.aldo.airTime = 0;
    if (game.input.keyRight)
      game.aldo.state = MOVE_RIGHT;
    else // prefer to orient left
      game.aldo.state = MOVE_LEFT;
  } else
    game.aldo.pos.down += 2;
}

void movementLadder() {
  if (game.input.keyUp) {
    if (isAldoOnLadder()) {
      APPLY_UP();
      return;
    }
  } else if (game.input.keyDown) {
    if (isAldoOnLadderDownCheck()) {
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
    if ((apos.down + 4 <= b.pos.down + (b.dim.height - b.off.down) &&
         apos.down + 27 >= b.pos.down + b.off.down) &&
        (apos.right + 14 <= b.pos.right + (b.dim.width + b.off.right) &&
         apos.right + 24 >= b.pos.right + b.off.right))
      return true;
  }
  return false;
}

bool collisionCheckChest() {
  const struct aldo &a = game.aldo;
  for (const auto &c : game.data.levels[game.currentLevel].chests) {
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
  auto &gems = game.data.levels[game.currentLevel].gems;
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
  const aldo &a = game.aldo;
  const auto &lvlIndex = game.currentLevel % game.data.levels.size();
  const auto &lvl = game.data.levels[lvlIndex];
  for (const auto &f : lvl.fires) {
    if ((a.pos.right + 16 >= f.pos.right &&
         a.pos.right + 16 <= f.pos.right + (f.dim.width * f.numOfSegments)) &&
        (a.pos.down + 26 >= f.pos.down &&
         a.pos.down + 26 <= f.pos.down + f.dim.height)) {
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

#define BARREL_DECIDE_DIR()                                                    \
  if (odd(time(nullptr)))                                                      \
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
        game.data.levels[game.currentLevel].barrelSources;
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
  const auto &sinks = game.data.levels[game.currentLevel].barrelSinks;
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
  } else if (game.spawnMode == SM_SPAWN)
    spawnBarrel();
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
  uint16_t x = (game.aldo.pos.right / 2) & 0xF;
  if (isOrientedRight())
    return anims.runRight[x];
  else
    return anims.runLeft[x];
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
  drawRect(pos, color(255, 0, 0, 255));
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
  time_t timeSinceEpoch = time(nullptr);
  if (timeSinceEpoch != game.lastTimeCheckSecond) // one second has passed
  {
    game.lastTimeCheckSecond = timeSinceEpoch;
    size_t time = --game.gameTime;
    if (time == 0) {
      game.bRoundEnd = true;
      game.lifesLeft--;
    }
  }
  game.cycleCounter++;
}

graphic moveAldo() {
  struct aldo &aldo = game.aldo;
  graphic aldoAnim;
  if (aldo.state & MS_WALK) {
    movementWalk();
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
  } else if (aldo.state & MS_ON_LADDER) {
    movementLadder();
    aldoAnim = animLadder();
  }

  // sliding of a ledge
  if (aldo.state & (MS_WALK | MS_JUMP)) {
    // collision right
    if (getRelative(24, 25) == staticGeo || getRelative(25, 25) == staticGeo)
      SLIDE_LEFT();
    else {
      // collision left
      if (getRelative(4, 25) == staticGeo)
        SLIDE_RIGHT();
      else if (getRelative(3, 25) == staticGeo)
        SLIDE_LEFT();
      // else don't slide
    }
  }
  // moved bound check after slide so its not possible to slide out of frame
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
  // anim barrels moved after movement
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

  renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
  if (renderer == NULL) {
    printf("Unable to create renderer : %s", SDL_GetError());
    return -5;
  }

  composeTex =
      SDL_CreateTexture(renderer, 0, SDL_TEXTUREACCESS_TARGET, width_, height_);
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
  clearVanishingRenderTarget();
  SDL_SetTextureBlendMode(composeTex, SDL_BLENDMODE_ADD);
  SDL_SetTextureBlendMode(surfaceTex, SDL_BLENDMODE_ADD);
  SDL_SetTextureBlendMode(laddersTex, SDL_BLENDMODE_ADD);
  SDL_SetTextureBlendMode(dynamicTex, SDL_BLENDMODE_ADD);
  SDL_SetTextureBlendMode(lineLayTex, SDL_BLENDMODE_ADD);

#if defined(DEBUG_DRAW)
  SDL_SetTextureBlendMode(debugTex, SDL_BLENDMODE_ADD);
  SDL_SetTextureColorMod(debugTex, 255, 255, 255);
  SDL_SetTextureAlphaMod(debugTex, 255);
#endif
  if (composeTex == NULL || dynamicTex == NULL || surfaceTex == NULL ||
      laddersTex == NULL || lineLayTex == NULL
#if defined(DEBUG_DRAW)
      || debugTex == NULL
#endif
  ) {
    printf("Unable to create texture : %s", SDL_GetError());
    return -6;
  }

  windowRect.h = height_;
  windowRect.w = width_;

  // insane stuff
  srand(time(nullptr));
  if (fullscreen)
    SDL_RenderSetScale(renderer, 4.f, 4.f);
  else
    SDL_RenderSetScale(renderer, 2.f, 2.f);
  return 0;
}

void sdlShutdown() {
  SDL_DestroyTexture(composeTex);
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
  game.aldo.pos = game.data.levels[game.currentLevel].startPos;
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
      staticScene();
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
    int32_t sleepTime = std::max(
        0, 25000 - frameTime); // wait time roughly estimated by comparing
                               // dosbox and this implementations by measuring
                               // time to first ladder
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
