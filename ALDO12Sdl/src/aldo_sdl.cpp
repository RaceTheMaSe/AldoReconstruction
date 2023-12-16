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
#include <cstdint>
#include <cstdio>
#include <ctime>
#include <stdbool.h>
#include <string>
#ifdef _WIN32
#include "compat_stuff.h"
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
size_t MAX_NUMBER_OF_BARRELS = 8;

SDL_Window *window = nullptr;
SDL_Renderer *renderer = nullptr;
SDL_Texture *surfaceTex = nullptr; // level graphics, gems
SDL_Texture *laddersTex = nullptr; // level ladders
SDL_Texture *dynamicTex = nullptr; // barrels, aldo
SDL_Texture *lineLayTex = nullptr; // vanishing lines
SDL_Texture *debugTex = nullptr;
SDL_Rect windowRect;
TTF_Font *font = nullptr;
bool isRunning = true;

int numOfKeys = SDL_NUM_SCANCODES;
Sint8 keys_[SDL_NUM_SCANCODES] = {};
const Uint8 *keyboardState;
bool inpMove_[5] = {};
bool inputActive = true;
struct game game;
const char *font_path =
    "/usr/share/fonts/truetype/freefont/FreeMono.ttf"; // linux and maybe ubuntu
                                                       // specific location
const uint8_t staticGeo = 0x1;
const uint8_t staticOrLadder = 0x3;
#define ALDO_TORSO_HEIGHT 19
#define BARREL_HEIGHT 13
#define JUMP_RIGHT MS_JUMP | MS_MOVE_RIGHT
#define JUMP_LEFT MS_JUMP | MS_MOVE_LEFT
#define MOVE_LEFT MS_MOVE_LEFT | MS_WALK
#define MOVE_RIGHT MS_MOVE_RIGHT | MS_WALK
#define MOVE_DOWN MS_LADDER_ACTION | MS_LADDER_DOWN
#define MOVE_UP MS_LADDER_ACTION | MS_LADDER_UP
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

#define STOP_JUMP() game.aldo.jumpTime = 0x1F - game.aldo.jumpTime

uint8_t readPixel(position pos);

// helper functions
bool odd(int v) { return v & 0x1; }
bool even(int v) { return v & 0x2; }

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

uint8_t getFeet(int right, int down) {
  return (readPixel(game.aldo.pos + game.aldo.bottomCenter +
                    position(right, down)) &
          staticOrLadder);
}

inline bool isMovingLeft() { return game.aldo.state & MS_MOVE_LEFT; }
inline bool isMovingRight() { return game.aldo.state & MS_MOVE_RIGHT; }

template <typename T> T clamp(T x, T a, T b) {
  return x < a ? a : x > b ? b : x;
}

// helper functions end

SDL_Rect pRect = {};
/*
- x, y: upper left corner.
- texture, rect: outputs.
- source: https://iqcode.com/code/other/sdl-render-text - Rubixphys12
*/
void renderText(SDL_Renderer *renderer, int x, int y, const char *text,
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
  tempRect.x = x;
  tempRect.y = y;
  tempRect.w = surface->w;
  tempRect.h = surface->h;
  SDL_FreeSurface(surface);
  SDL_RenderCopy(renderer, tempTex, NULL, &tempRect);
  SDL_DestroyTexture(tempTex);
}

// from: https://stackoverflow.com/questions/34255820/save-sdl-texture-to-file
void save_texture(const char *file_name, SDL_Renderer *renderer,
                  SDL_Texture *texture) {
  SDL_Texture *target = SDL_GetRenderTarget(renderer);
  SDL_SetRenderTarget(renderer, texture);
  int width, height;
  SDL_QueryTexture(texture, NULL, NULL, &width, &height);
  SDL_Surface *surface = SDL_CreateRGBSurface(0, width, height, 32, 0, 0, 0, 0);
  SDL_RenderReadPixels(renderer, NULL, surface->format->format, surface->pixels,
                       surface->pitch);
  IMG_SavePNG(surface, file_name);
  SDL_FreeSurface(surface);
  SDL_SetRenderTarget(renderer, target);
}

void debugStore() {
  SDL_Texture *target = SDL_GetRenderTarget(renderer);
  SDL_SetRenderTarget(renderer, surfaceTex);
  save_texture("_statics.png", renderer, debugTex);
  SDL_SetRenderTarget(renderer, laddersTex);
  save_texture("_ladders.png", renderer, debugTex);
  SDL_SetRenderTarget(renderer, dynamicTex);
  save_texture("_dynamic.png", renderer, debugTex);
  SDL_SetRenderTarget(renderer, lineLayTex);
  save_texture("_vanish_.png", renderer, debugTex);
  SDL_SetRenderTarget(renderer, target);
}

void debugDraw(const position &pos) {
  uint8_t r, g, b, a;
  SDL_GetRenderDrawColor(renderer, &r, &g, &b, &a);
  SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
  SDL_Texture *target = SDL_GetRenderTarget(renderer);
  SDL_SetRenderTarget(renderer, surfaceTex);
  SDL_RenderDrawPoint(renderer, pos.right, pos.down);
  SDL_SetRenderTarget(renderer, laddersTex);
  SDL_RenderDrawPoint(renderer, pos.right, pos.down);
  SDL_SetRenderTarget(renderer, dynamicTex);
  SDL_RenderDrawPoint(renderer, pos.right, pos.down);
  SDL_SetRenderTarget(renderer, lineLayTex);
  SDL_RenderDrawPoint(renderer, pos.right, pos.down);
  SDL_SetRenderTarget(renderer, target);
  SDL_SetRenderDrawColor(renderer, r, g, b, a);
}

void processEvents() {
  SDL_Event event;
  while (SDL_PollEvent(&event)) {
    switch (event.type) {
    case SDL_QUIT:
      isRunning = false;
      break;
    case SDL_KEYDOWN: // only react to alphanumeric keys on introscreen
    {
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
                   // when active during level transition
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

// FIXME: should be graphicPositioned and not logo specific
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
  SDL_RenderClear(renderer);
  SDL_SetRenderTarget(renderer, lineLayTex);

  if (game.currentLevel == game.data.levels.size()) {
    game.levelRound++;
    if (game.levelRound ==
        0) // HACK - no color palette handling in this implementation
      SDL_SetRenderDrawColor(renderer, 160, 160, 160, 255);
    else
      SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
  }
  game.previousLevel = game.currentLevel;
  game.bRoundEnd = false;
  struct levelData &lvl =
      game.data.levels[game.currentLevel % game.data.levels.size()];
  for (auto &c : lvl.gems)
    c.type = rand() % 4; // FIXME: rng
  game.aldo.pos = lvl.aldoStartPos;
  game.aldo.state = MS_WALK;
}

void staticScene() // redraw every frame
{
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
  game.timeString = std::to_string(game.gameTime);
  game.scoreString = game.timeString + std::string(" ");
  if (game.score < 10)
    game.scoreString += std::string("  ");
  else if (game.score < 100)
    game.scoreString += std::string(" ");
  game.scoreString += std::to_string(game.score);
  renderText(renderer, 1, 1, game.scoreString.c_str(),
             font); // timeString in original
                    // renderText(renderer,25,1,game.scoreString.c_str(),font);

  size_t yPos = 100;
  for (size_t i = 0; i < game.lifesLeft; ++i)
    drawRectangle(position(yPos + i * 24, 1), game.data.aldoStatic);
}

bool isOnLadder(position &pos) {
  const auto &ladders =
      game.data.levels[game.currentLevel % game.data.levels.size()].ladders;
  for (const auto &l : ladders) {
    if (pos.right > l.pos.right &&
        pos.right <
            l.pos.right +
                l.dim.width && // FIXME: check again what is x and what is y
        pos.down > l.pos.down &&
        pos.down < l.pos.down + l.dim.height)
      return true;
  }
  return false;
}

bool isAldoOnLadder() {
  position bottomCenterAldo = game.aldo.pos + game.aldo.bottomCenter;
  return isOnLadder(bottomCenterAldo);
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
  if ((pixelSurface & 0xFFFFFF00) || (pixelSurface & 0xFFFFFF00))
    result |= staticGeo;
  if (pixelLadder & 0xFFFFFF00)
    result |= staticOrLadder;
  return result;
}

bool isOutsideSink(const barrelSink &s, const barrel &b) {
  // negated intersection test, according to
  // https://helloacm.com/rectangle-intersection-test/ and
  // https://stackoverflow.com/questions/2752349/fast-rectangle-to-rectangle-intersection
  position barrelTopLeft = b.pos;
  position barrelBottomRight = b.pos + position(b.dim.width, b.dim.height);
  position sinkTopLeft = s.pos;
  position sinkBottomRight = s.pos + position(s.dim.width, s.dim.height);
  if (!(barrelTopLeft.right > sinkBottomRight.right ||
        barrelTopLeft.down > sinkBottomRight.down ||
        barrelBottomRight.right < sinkTopLeft.right ||
        barrelBottomRight.down < sinkTopLeft.down))
    return false;
  return true;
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

void movementSolidGround() {
  struct aldo &aldo = game.aldo;
  if (game.input.keySpace == false) {
    uint8_t rp = getFeet(-1, 0);
    if (rp == staticOrLadder) // has magenta vanishing line underneath
      vanishLine();
    else if (rp == 0 && getFeet(-3, 0) == 0 && getFeet(1, 0) == 0) {
      aldo.state = MS_FALL;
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
    if (game.input.keyRight == false)
      aldo.state = JUMP_LEFT;
    else
      aldo.state = JUMP_RIGHT;
  }
}

void movementJump() {
  if (game.input.keyRight) {
    APPLY_JUMP_RIGHT();
  } else if (game.input.keyLeft) {
    APPLY_JUMP_LEFT();
  } else {
    // begin fall after half time
    if (!isAldoOnLadder() && game.aldo.jumpTime > 15)
      goto startFall;
    else
      game.aldo.state = MS_JUMP;
  }
  if (game.aldo.jumpTime != 31) {
    game.aldo.jumpTime++;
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
      // check if hitting something solid (static or ladder) in this loop
      else if ((game.aldo.state & MOVE_SIDEWAYS) == 0) {
        int16_t currHeight = verticalChange;
        do {
          if (checkAldoRelativePosStaticAndLadder(15, 30 + currHeight))
            goto startFall;
          currHeight--;
        } while (currHeight);
      }
    }
    game.aldo.pos.down += verticalChange;
    return;
  }
startFall:
  game.aldo.state ^= MS_JUMP; // FIXME: XOR ... should mask out MS_JUMP instead?
  game.aldo.state |= MS_FALL;
}

void movementInAir() {
  game.aldo.airTime++;
  // if collision with ground, stop fall
  if (checkFeet(-3, 0) || checkFeet(-1, 0) || checkFeet(1, 0)) {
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
    game.aldo.pos.down -= 2;
  } else if (game.input.keyDown) {
    if (isAldoOnLadder()) {
      APPLY_DOWN();
      return;
    }
  }
  game.aldo.state = MS_WALK;
}

bool collisionCheckBarrels() {
  const position &apos = game.aldo.pos;
  for (const auto &b : game.barrels) {
    if ((apos.down + 4 <= b.pos.down + b.dim.width + b.off.y &&
         apos.down + 27 >= b.pos.down + b.off.y) &&
        (apos.right + 14 <= b.pos.right + b.dim.height + b.off.x &&
         apos.right + 24 >= b.pos.right + b.off.x))
      return true;
  }
  return false;
}

bool collisionCheckChest() {
  const struct aldo &a = game.aldo;
  for (const auto &c :
       game.data.levels[game.currentLevel % game.data.levels.size()].chests) {
    // aldo graphic is e.g. 32x32, chest 16x16 ... then each of those graphics
    // has an inner rectangle thats used for collision check, like from 4 to 27
    // in width so pixel perfect hard coded collision check here
    if ((a.pos.down + a.chestOff.left >= c.pos.down &&
         a.pos.down + a.chestOff.left <= c.pos.down + c.dim.width) &&
        (a.pos.right + a.chestOff.top > c.pos.right &&
         a.pos.down + a.chestOff.top <= c.pos.down + c.dim.height))
      return true;
  }
  return false;
}

bool collisionCheckGems() {
  const struct aldo &a = game.aldo;
  auto &gems =
      game.data.levels[game.currentLevel % game.data.levels.size()].gems;
  for (size_t i = 0; i < gems.size();) {
    const auto &g = gems[i];
    if ((a.pos.down + a.dim.width / 2 <= g.pos.down + g.dim.width &&
         a.pos.down + a.dim.width / 2 >= g.pos.down + g.dim.width) &&
        (a.pos.right + a.dim.height / 2 <= g.pos.right + g.dim.height &&
         a.pos.right + a.dim.height / 2 >= g.pos.right + g.dim.height)) {
      gems.erase(gems.begin() + i);
      return true;
    }
    ++i;
  }
  return false;
}

bool collisionCheckFire() {
  // game.bHasFireCollision = false;
  const position &apos = game.aldo.pos;
  for (const auto &f :
       game.data.levels[game.currentLevel % game.data.levels.size()].fires) {
    if ((apos.right + 26 <= f.pos.right + f.dim.width &&
         apos.right + 26 >= f.pos.right + f.off.right) &&
        (apos.right + 16 <= f.pos.right + f.dim.height &&
         apos.right + 16 >= f.pos.right + f.off.right)) {
      // game.bHasFireCollision = true;
      return true;
    }
    // ++i;
  }
  return false;
}

void spawnBarrel() {
  if (game.barrels.size() != MAX_NUMBER_OF_BARRELS) {
    time_t currTime = time(nullptr);
    if (currTime == game.gameTime)
      return;
    if (odd(game.cycleCounter))
      return;
    std::vector<barrelSource> &sources =
        game.data.levels[game.currentLevel % game.data.levels.size()]
            .barrelSources;
    barrelSource *from = &sources[0];
    if (sources.size() != 1 && even(game.gameTime)) {
      from = &sources[1];
      if (sources.size() != 2 && even(game.cycleCounter))
        from = &sources[2]; // FIXME: what about more than three in other aldo
                            // versions?
    }
    game.barrels.emplace_back(barrel(from->pos));
  }
}

graphic animRun() {
  const auto &anims = game.data.aldoAnims;
  if (!isMovingRight()) // movement left
  {
    uint16_t x = game.aldo.pos.right & 0x1F;
    return anims.runLeft[x % anims.runLeft.size()];
  } else // movement right
  {
    uint16_t x = game.aldo.pos.right & 0x1F;
    return anims.runRight[x % anims.runRight.size()];
  }
}

graphic animJump() {
  const auto &anims = game.data.aldoAnims;
  if (isMovingRight())
    return anims.jumpRight;
  return anims.jumpLeft;
}

graphic animFall() { return game.data.aldoAnims.fall; }

graphic animLadder() {
  return game.data.aldoAnims
      .ladder[(game.aldo.pos.down & 0x0F) % game.data.aldoAnims.ladder.size()];
}

graphic animBarrelAtlas(const barrel &b) {
  const auto &anims = game.data.barrelAnims;
  if (b.state & BMS_UNKNOWN3)
    return anims.clear;
  if (b.state & (BMS_FALLING | BMS_UNKNOWN4))
    return anims.fall;
  if (b.state & BMS_UNKNOWN)
    return anims.fall;
  uint16_t y = b.pos.down & 0x0F;
  return anims.rotate[y % anims.rotate.size()];
}

void animBarrels() {
  for (const auto &ba : game.barrels) {
    graphic anim = animBarrelAtlas(ba);
    SDL_Rect pos;
    pos.h = anim.dim.height;
    pos.w = anim.dim.width;
    pos.x = ba.pos.right;
    pos.y = ba.pos.down;
    SDL_RenderCopy(renderer, anim.tex, NULL, &pos);
    if (game.debug) {
      uint8_t r, g, b, a;
      SDL_GetRenderDrawColor(renderer, &r, &g, &b, &a);
      SDL_SetRenderDrawColor(renderer, 0, 255, 0, 255);
      SDL_RenderDrawRect(renderer, &pos);
      SDL_SetRenderDrawColor(renderer, r, g, b, a);
    }
  }
}

void animAldo(const graphic &anim) {
  SDL_Rect pos;
  pos.h = anim.dim.width;
  pos.w = anim.dim.height;
  pos.x = game.aldo.pos.right;
  pos.y = game.aldo.pos.down;
  if (game.debug) {
    uint8_t r, g, b, a;
    SDL_GetRenderDrawColor(renderer, &r, &g, &b, &a);
    SDL_SetRenderDrawColor(renderer, 255, 0, 0, 255);
    SDL_RenderDrawRect(renderer, &pos);
    SDL_SetRenderDrawColor(renderer, r, g, b, a);
  }
  SDL_RenderCopy(renderer, anim.tex, NULL, &pos);
}

void updateBarrels() {
  if (game.spawnMode == SM_DELAYING) {
    game.spawnDelay--;
    if (game.spawnDelay == 0)
      game.spawnMode = SM_ACTIVE;
    goto barrelSpawnHandled;
  } else if (game.spawnMode == SM_ACTIVE) {
    spawnBarrel();
    if (game.numOfActiveBarrels == 0)
      goto barrelSpawnHandled;
  }
  for (size_t i = 0; i < game.barrels.size();) {
    auto &b = game.barrels[i];
    if (b.state & BMS_SOLID) {
      if (!isOnLadder(b.pos) && game.currentTime & 0xC /* */)
        b.state = BMS_UNKNOWN; // what about after spawning?
      else {
        uint8_t rp =
            readPixel(b.pos + position(9, b.dim.height)) & staticOrLadder;
        if (rp != staticGeo || rp != staticOrLadder) {
          uint8_t rp2 =
              readPixel(b.pos + position(11, b.dim.height)) & staticOrLadder;
          if (rp2 == staticGeo || rp2 == staticOrLadder)
            goto moveOn;
          uint8_t rp3 =
              readPixel(b.pos + position(13, b.dim.height)) & staticOrLadder;
          if (rp3 == staticGeo || rp3 == staticOrLadder)
            goto moveOn;
          b.state = BMS_FALLING; // BS_FALLING; // not sure of 0x2 is falling
        } else {
        moveOn:
          if (b.state & BMS_DIR_MASK) // right
          {
            if (readPixel(b.pos + position(0, 8)) == staticGeo ||
                readPixel(b.pos + position(-1, 8)) == staticGeo ||
                b.state & BMS_DIR_MASK) {
              b.state ^= (BMS_DIR_MASK | BMS_DIR_TWO);
              b.pos.right -= 2;
            }
          } else {
            if (readPixel(b.pos + position(14, 8)) == staticGeo ||
                readPixel(b.pos + position(15, 8)) == staticGeo ||
                b.state &
                    (BMS_DIR_MASK | BMS_DIR_TWO)) // FIXME: probably not right
            {
              b.state ^= (BMS_DIR_MASK | BMS_DIR_TWO);
              b.pos.right += 2;
            }
          }
        }
      }
    } else if (b.state & BMS_FALLING) // BS_GROUND_LEFT
    {
      uint8_t rp =
          readPixel(b.pos + position(9, b.dim.height)) & staticOrLadder;
      if (rp != staticGeo || rp != staticOrLadder) {
        uint8_t rp2 =
            readPixel(b.pos + position(11, b.dim.height)) & staticOrLadder;
        uint8_t rp3 =
            readPixel(b.pos + position(13, b.dim.height)) & staticOrLadder;
        if (!(rp2 == staticGeo || rp2 == staticOrLadder) &&
            !(rp2 == staticGeo || rp2 == staticOrLadder))
          b.pos.down += 2;
      } else {
        if (odd(rand()))
          b.state = (BMS_DIR_TWO | BMS_UNKNOWN3 | BMS_SOLID); // BS_DIR_LEFT;
        else
          b.state = (BMS_DIR_MASK | BMS_UNKNOWN3 |
                     BMS_SOLID); // BS_DIR_RIGHT or left, not sure yet;
      }
    } else {
      b.pos.right += 2;
      if (!isOnLadder(b.pos)) {
        b.pos.right -= 2;
        if (readPixel(b.pos + position(11, 11)) != staticGeo)
          b.state = (BMS_UNKNOWN4 | BMS_FALLING); // BS_WHATEVER;
        else {
          if (odd(rand()))
            b.state = (BMS_DIR_TWO | BMS_UNKNOWN3 | BMS_SOLID); // BS_DIR_LEFT;
          else
            b.state = (BMS_DIR_MASK | BMS_UNKNOWN3 |
                       BMS_SOLID); // BS_DIR_RIGHT or left, not sure yet;
        }
      }
    }
    bool isFinished = false;
    for (const auto &s :
         game.data.levels[game.currentLevel % game.data.levels.size()]
             .barrelSinks) {
      if (isOutsideSink(s, b)) {
        b.pos.right -= 10;
        b.pos.down -= 12;
        // clearBarrel(b.pos); // render a clear image at barrel location -
        // not needed with the approach to redraw every frame with "modern"
        // rendering apis
        game.numOfActiveBarrels--;
        if (game.numOfActiveBarrels == 0) {
          game.spawnMode = SM_DELAYING;
          game.spawnDelay = 100;
          isFinished = true;
          break;
        }
      }
    }
    if (!isFinished)
      ++i;
    else
      game.barrels.erase(game.barrels.begin() + i);
  }
barrelSpawnHandled: // in this implementation no sync wait is done as logic and
                    // rendering is split and done after each other
  return;
}

void countDown() {
  // skip the sync wait from original
  time_t timeSinceEpoch = time(nullptr);
  if (timeSinceEpoch != game.lastTimeCheckSecond) // one second has passed
  {
    // game.lastTimeCheckSecond=timeSinceEpoch;
    size_t time = game.gameTime; //--;
    if (time == 1)               // time is up
    {
      game.bRoundEnd = true;
      game.currentLevel--;
      game.lifesLeft--;
    }
    // removed as due to contanst redrawing this is done in staticScene()
    // SDL_SetRenderTarget(renderer, surfaceTex);
    // renderText(renderer,1,1,game.timeString.c_str(),font);
    // SDL_SetRenderTarget(renderer, dynamicTex);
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
  } else if (aldo.state & MS_JUMP) {
    movementJump();
    aldoAnim = animJump();
  } else if (aldo.state & MS_FALL) {
    movementInAir();
    if (game.aldo.airTime <= 3)
      aldoAnim = animJump();
    else
      aldoAnim = animFall();
  } else if (aldo.state & MS_LADDER_ACTION) {
    movementLadder();
    aldoAnim = animLadder();
  }

#define DEBUG_DRAW
#if defined(DEBUG_DRAW)
  debugDraw(aldo.pos); // top left
  debugDraw(
      aldo.pos +
      aldo.bottomCenter); // aldo feet center for movement and collision checks
  debugDraw(aldo.pos + position(24, -ALDO_TORSO_HEIGHT));
  debugDraw(aldo.pos + position(25, -ALDO_TORSO_HEIGHT));
  debugDraw(aldo.pos + position(4, -ALDO_TORSO_HEIGHT));
  debugDraw(aldo.pos + position(3, -ALDO_TORSO_HEIGHT));
  // debugStore();
#endif
  // if (aldo.state &
  //     (MS_MOVE_RIGHT | MS_LADDER_DOWN)) // sliding of a ledge
  // {
  //   // test if there is a collision at head height - although this checks are
  //   // 7/8 pixels offset to the left - somethings not correct yet
  //   if ((readPixel(aldo.pos + position(24, ALDO_TORSO_HEIGHT)) &
  //        staticOrLadder) != staticGeo &&
  //       (readPixel(aldo.pos + position(25, ALDO_TORSO_HEIGHT)) &
  //        staticOrLadder) != staticGeo) {
  //     if ((readPixel(aldo.pos + position(4, ALDO_TORSO_HEIGHT)) &
  //          staticOrLadder) != staticGeo) {
  //       if ((readPixel(aldo.pos + position(3, ALDO_TORSO_HEIGHT)) &
  //            staticOrLadder) != staticGeo)
  //         aldo.pos.right -= 2;
  //       else
  //         aldo.pos.right += 2;
  //     }
  //   } else
  //     aldo.pos.right -= 2;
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

void drawAnims(graphic &aldoAnim) {
  SDL_SetRenderTarget(renderer, dynamicTex);
  animAldo(aldoAnim);
  animBarrels();
}

void collisionChecks() {
  collisionCheckGems();
  if (collisionCheckChest()) {
    game.bRoundEnd = true;
    game.currentLevel++;
  }
  if (game.input.keyEscape) {
    game.bWaitForUserAcceptOnExit = false;
    game.bRoundEnd = true;
    game.bGameOver = true;
  }
  // if(!collisionCheckBarrels())
  // {
  // 	game.bRoundEnd=true;
  // 	game.currentLevel--;
  // 	game.lifesLeft--;
  // }
  // if(!collisionCheckFire())
  // {
  // 	game.bRoundEnd=true;
  // 	game.currentLevel--;
  // 	game.lifesLeft--;
  // 	game.gameTime = 0;
  // }
}

void gameLoop() {
  // do {
  game.tickTock = true; //! game.tickTock; // original does this to load balance
  // if (game.tickTock)    // barrel movement in half the loops
  //   updateBarrels();
  // countDown();
  graphic aldoAnim = moveAldo();
  drawAnims(aldoAnim);
  // collisionChecks();
  // } while(game.bRoundEnd==false);
}

void checkGameRulesAndExitOrRestart() {
  game.currentScore += game.gameTime; // uint16_t should not overflow and
                                      // meaning is changed to seconds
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
  debugTex = SDL_CreateTexture(renderer, 0, SDL_TEXTUREACCESS_STREAMING, width_,
                               height_);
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
  if (dynamicTex == NULL || surfaceTex == NULL || laddersTex == NULL ||
      lineLayTex == NULL) {
    printf("Unable to create texture : %s", SDL_GetError());
    return -6;
  }

  windowRect.h = height_;
  windowRect.w = width_;

  pRect.h = 1;
  pRect.w = 1;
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
  SDL_DestroyWindow(window);
  SDL_DestroyRenderer(renderer);
  IMG_Quit();
  TTF_Quit();
  SDL_Quit();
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
}

void composeAndRender() {
  SDL_SetRenderTarget(renderer, nullptr);
  SDL_RenderCopy(renderer, surfaceTex, nullptr, &windowRect);
  SDL_RenderCopy(renderer, laddersTex, nullptr, &windowRect);
  SDL_RenderCopy(renderer, dynamicTex, nullptr, &windowRect);
  SDL_RenderPresent(renderer);
}

void drawBackground(color c) {
  SDL_SetRenderDrawColor(renderer, c.r, c.g, c.b, c.a);
  SDL_RenderDrawRect(renderer, &windowRect);
}

int main(int argc, char **argv) {
  if (argc < 2) {
    fprintf(stderr, "\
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
    if (numChar >= '1' && numChar <= '7')       // check range 1-7
      game.numOfActiveBarrels = numChar & 0x0F; // minimum 4 barrels in aldo2
    hasBarrelArg = true;
  }
  if (argc >= 2)
    readAndExtractAldoFiles(argv[hasBarrelArg ? 2 : 1], game.data, renderer);
  else {
    fprintf(stderr, "Failed to read aldo binary");
    exit(-9);
  }
  if (game.data.version > 1) // aldo2 enforces minimum four barrels
    game.numOfActiveBarrels = std::max(game.numOfActiveBarrels, (uint8_t)4);
  game.state = GS_INTRO;
  struct levelData &lvl =
      game.data.levels[game.currentLevel % game.data.levels.size()];
  game.aldo.pos = lvl.aldoStartPos;
  game.aldo.state = MS_WALK;
  // game and render loop
  while (isRunning) {
    size_t start = SDL_GetTicks();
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
    fprintf(stderr, "Aldo Pos: %i,%i - State: 0x%X - Input: 0x%X\n",
            game.aldo.pos.right, game.aldo.pos.down, game.aldo.state,
            *(uint8_t *)&game.input);
    SDL_SetRenderTarget(renderer, nullptr);
    composeAndRender();

    int32_t end = (int32_t)SDL_GetTicks();
    int32_t frameTime = std::max(int32_t(0), end - (int32_t)start);
    // debug addition:
    int32_t sleepTime = std::max(int32_t(0), 1000 * 20 - frameTime);
    if (sleepTime != 0)
      usleep(sleepTime);
    else
      printf("Skip sleep\n");
  }
  sdlShutdown();
  return 0;
}
