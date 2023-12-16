#pragma once
#include "readAldo.h"
#include <SDL2/SDL_image.h>
#include <SDL2/SDL_render.h>

#define DEBUG_DRAW

#if defined(DEBUG_DRAW)
extern SDL_Renderer *renderer;
extern SDL_Texture *surfaceTex;
extern SDL_Texture *laddersTex;
extern SDL_Texture *dynamicTex;
extern SDL_Texture *lineLayTex;
extern SDL_Texture *debugTex;
#endif
// from: https://stackoverflow.com/questions/34255820/save-sdl-texture-to-file
void save_texture(const char *file_name, SDL_Renderer *renderer,
                  SDL_Texture *texture) {
#if defined(DEBUG_DRAW)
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
#endif
}

void debugStore() {
#if defined(DEBUG_DRAW)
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
#endif
}

void debugDraw(const position &pos) {
#if defined(DEBUG_DRAW)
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
#endif
}
