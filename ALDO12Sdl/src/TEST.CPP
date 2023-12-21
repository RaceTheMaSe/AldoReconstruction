#include <bios.h>
#include <conio.h>
#include <stdio.h>
#include <stdlib.h>

#define INTERRUPT_DECLARE()                                                    \
  union REGS in;                                                               \
  union REGS out

#define GET_VIDEO_MODE(x)                                                      \
  in.h.ah = 0x0F;                                                              \
  int86(10, &in, x)

#define SET_VIDEO_MODE(x)                                                      \
  in.h.ah = x;                                                                 \
  int86(10, &in, &out)

#define WAIT_ANYKEY()                                                          \
  in.h.ah = 0x08;                                                              \
  int86(21, &in, &out)

#define DISPLAY_STRING(txt)                                                    \
  in.h.ah = 0x09;                                                              \
  in.x.dx = (int)txt;                                                          \
  int86(21, &in, &out)

#define SET_PALETTE_COLOR(index, color)                                        \
  in.x.ax = 0x1000;                                                            \
  in.h.bl = index;                                                             \
  in.h.bh = color;                                                             \
  int86(10, &in, &out)

#define ACCESS_PLANE_BIT_MASK(x)                                               \
  outport(0x03CE, 0x08);                                                       \
  outport(0x03CF, x)

#define WRITE_SEQUENCEER_ADDRESS_REGISTER(x)                                   \
  outport(0x03C4, 0x02);                                                       \
  outport(0x03C5, x)

int readPixel(int x, int y) {
  INTERRUPT_DECLARE();
  in.x.ax = 0x0D00;
  in.h.bh = 0;
  int86(10, &in, &out);
  return out.h.ax;
}

int get_keyboard_interrupt() {
  INTERRUPT_DECLARE();
  in.h.al = 0x09;
  in.h.ah = 0x35;
  int86(21, &in, &out);
  return out.x.bx;
}

int set_keyboard_interrupt() {
  INTERRUPT_DECLARE();
  in.h.al = 0x09;
  in.h.ah = 0x25;
  int86(21, &in, &out);
  return out.x.bx;
}

struct game {
  char time;
  union REGS videoMode; // video mode when application started
  int numBarrels;
  int keyboardHandler;
};

const char *txt1 = "BlaBlaBlaMrMax$";

// https://moddingwiki.shikadi.net/wiki/EGA_Palette
#define COLOR_BLACK 0x00
#define COLOR_BLUE 0x01
#define COLOR_GREEN 0x02
#define COLOR_RED 0x04
#define COLOR_LIGHT_GRAY 0x7
#define COLOR_YELLOW_BROWN 0x14
#define COLOR_MAGENTA 0x61

char colorBackground = COLOR_LIGHT_GRAY;
char colorForeground = COLOR_BLACK;

void newRound() {
  // ...
  colorBackground = 0x00;
  colorForeground = COLOR_LIGHT_GRAY;
  // ...
}

void setColorPalette() {
  INTERRUPT_DECLARE();
  SET_PALETTE_COLOR(0, colorBackground);
  SET_PALETTE_COLOR(1, COLOR_GREEN);
  SET_PALETTE_COLOR(2, COLOR_BLUE);
  SET_PALETTE_COLOR(3, COLOR_MAGENTA);
  SET_PALETTE_COLOR(4, colorForeground);
  SET_PALETTE_COLOR(5, colorForeground);
  SET_PALETTE_COLOR(6, colorForeground);
  SET_PALETTE_COLOR(7, colorForeground);
  SET_PALETTE_COLOR(8, COLOR_YELLOW_BROWN);
  SET_PALETTE_COLOR(9, COLOR_YELLOW_BROWN);
  SET_PALETTE_COLOR(10, COLOR_YELLOW_BROWN);
  SET_PALETTE_COLOR(11, COLOR_YELLOW_BROWN);
  SET_PALETTE_COLOR(12, COLOR_RED);
  SET_PALETTE_COLOR(13, COLOR_RED);
  SET_PALETTE_COLOR(14, COLOR_RED);
  SET_PALETTE_COLOR(15, COLOR_RED);
}

void init(struct game &g) {
  INTERRUPT_DECLARE();
  GET_VIDEO_MODE(&g.videoMode);
  SET_VIDEO_MODE(0x10); // set video mode to 640x350 16 colors
  // draw some graphics
  SET_VIDEO_MODE(0x10);
  // some init
  WAIT_ANYKEY();
  // display strings
  DISPLAY_STRING(txt1);
  // ...
  WAIT_ANYKEY();
  SET_VIDEO_MODE(0x10);
  setColorPalette();
  g.time = 0x96;
  g.keyboardHandler = get_keyboard_interrupt();
  set_keyboard_interrupt();
}

int main(int argc, char **argv) {
  game g;
  g.numBarrels = 8;
  if (argc > 1) {
    int nb = atoi(argv[1]);
    if (nb > 0 && nb < 8)
      g.numBarrels = nb;
  }
  init(g);
  return 0;
}
