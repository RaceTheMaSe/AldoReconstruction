#pragma once
#include "readAldo.h"
#include <SDL2/SDL_image.h>
#include <SDL2/SDL_render.h>

#define DEBUG_DRAW
#define DEBUG_LOG
// #define DEBUG_SLOWMOTION

#if defined(DEBUG_DRAW)
extern SDL_Renderer *renderer;
extern SDL_Texture *composeTex;
extern SDL_Texture *surfaceTex;
extern SDL_Texture *laddersTex;
extern SDL_Texture *dynamicTex;
extern SDL_Texture *lineLayTex;
extern SDL_Texture *debugTex;
#endif

void debugDraw(const position &pos) {
#if defined(DEBUG_DRAW)
  uint8_t r, g, b, a;
  SDL_GetRenderDrawColor(renderer, &r, &g, &b, &a);
  SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
  SDL_Texture *target = SDL_GetRenderTarget(renderer);
  SDL_SetRenderTarget(renderer, debugTex);
  SDL_RenderDrawPoint(renderer, pos.right, pos.down);
  SDL_SetRenderTarget(renderer, target);
  SDL_SetRenderDrawColor(renderer, r, g, b, a);
#endif
}

void drawRect(const SDL_Rect &rect, color color) {
#if defined(DEBUG_DRAW)
  uint8_t r, g, b, a;
  SDL_GetRenderDrawColor(renderer, &r, &g, &b, &a);
  SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
  SDL_RenderDrawRect(renderer, &rect);
  SDL_SetRenderDrawColor(renderer, r, g, b, a);
#endif
}
