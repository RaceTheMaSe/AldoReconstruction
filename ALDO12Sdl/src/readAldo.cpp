#include "readAldo.h"
#include "SDL2/SDL_image.h"
#include "SDL2/SDL_render.h"
#include "SDL2/SDL_surface.h"
#include <cctype>
#include <cstring>
#include <map>
#include <png.h>
#include <setjmp.h>
#include <sys/stat.h>

// there is still something wrong with colors and missing black as its assumed
// to be drawn on black background, but that info is not in the image data

// issues found in Aldo games:
// - Aldo2: Transition from LuckyFeeling to MazeCraze can result in jumps all
// the time when jump key is held during level transition. fix would be to reset
// the key press state after transition
// - Aldo2: Bad Barrels - when moving right after start, no boundary check is
// done, so you can fall through and after an overflow land on top again but
// without option to interact with dynamic objects. fix would be to do boundary
// check better and / or move aldo start more to the left so the existing check
// works
// - Aldo3: Transition from CityOfKong to TreasureTrap - special jump might be
// used when entering due to key presses not being reset as well

// Notes: Aldo3 binary is encrypted or whatever with a virtual machine, so this
// is not supported. If someone is interested, please try to find how this works
// and how the code can be extracted - or is this a some "loader" / "compressor"
// / "dos extender" / different compiler?

///////////////////////////
// level names
///////////////////////////
const std::vector<std::string> levelNamesAldo1 = {
    {"EasyStreet"},      {"LongIsland"}, {"GhostTown"}, {"VanishingAlly"},
    {"PointOfNoReturn"}, {"BugCity"},    {"GangLand"},  {"DragonsCave"},
    {"DizzyHeights"},    {"BlueWharf"}};

const std::vector<std::string> levelNamesAldo2 = {
    {"WetWorld"}, {"Guess1"},     {"LuckyFeeling"}, {"MazeCraze1"},
    {"Guess2"},   {"BadBarrels"}, {"FireBall"},     {"FrigidAir"},
    {"MtAldo"},   {"IcySlide"},   {"MazeCraze2"},   {"MazeCraze3"}};

const std::vector<std::string> levelNamesAldo3 = {
    {"EasyStreetII"}, {"ToThePoint"}, {"CityOfKong"}, {"TreasureTrap"},
    {"UpsAndDowns"},  {"HayWire"},    {"MineShaft"},  {"HighRisers"},
    {"ThePits"},      {"Shadowlands"}};

struct fileInfo {
  fileInfo(size_t off, std::string file) : offset(off), filename(file) {}
  size_t offset;
  std::string filename;
  SDL_Texture *texture = nullptr;
};

///////////////////////////
// aldo1 data locations:
///////////////////////////

// full memory layout (start addresses):
// 0x0 - start of executable
// 0x300 - data section / initial values
// 0x06B0 - 0x15A8 - aldo run right
// 0x16A8 - 0x25A8 - aldo run left
// 0x26A8          - aldo jump right
// 0x27A8          - aldo jump left
// 0x28B0          - chest in game
// 0x299D          - barrel source
// 0x29D6          - barrel sink
// 0x2A09 - 0x2DB1 - barrel anims
// 0x2E19          - barrier
// 0x2E40          - fire
// 0x2EE1          - gem 1
// 0x2F1A          - gem 2
// 0x2F53          - gem 4
// 0x2FF4          - gem 3
// 0x3061          - platform
// 0x3085          - ladder
// 0x30C8          - aldo fall
// 0x31D0 - 0x38D0 - aldo ladder anims
// 0x3a20          - texts
// 0x3d70          - level data ptrs
// 0x3d85 - 0x3e01 - level data - easyStreet
// 0x3e01 - 0x3ec7 - level data - long island
// 0x3ec7 - 0x3f78 - level data - ghosttown
// 0x3f78 - 0x40c4 - level data - vanishing ally
// 0x40c4 - 0x41c5 - level data - point of no return
// 0x41c5 - 0x42a8 - level data - bugcity
// 0x42a8 - 0x43d5 - level data - gangland
// 0x42a8 - 0x43d5 - level data - dragonscave
// 0x44d3 - 0x4627 - level data - dizzyheights
// 0x4627 - 0x46d2 - level data - bluewharf
// 0x46d6          - level graphics - easystreet
// 0x4750          - level graphics - longisland
// 0x47ca          - level graphics - ghosttown
// 0x4840          - level graphics - vanishingally
// 0x492c          - level graphics - pointofnoreturn
// 0x49e0          - level graphics - bugcity
// 0x4b3c          - level graphics - gangland
// 0x4f70          - level graphics - dragonscave
// 0x512e          - level graphics - dizzyheights
// 0x5336          - level graphics - bluewharf
// 0x5496          - all gone
// 0x57a0          - aldo head
// 0x8da0          - chest intro screen
// 0xc720          - aldos adventure left part
// 0xcd1f          - aldos adventure right part
// 0xd02d          - authors
// 0xd9a0          - code
// 0xed98          - eof

struct fileInfo fileLevels[] = {{0x3D70, "levels.dat"}};

// graphics with fixed screen pos
struct fileInfo graphicsWithPos[] = {
    {0x5496, "allgone.png"},         {0x57a0, "aldohead.png"},
    {0x8da0, "chestintro.png"},      {0xc720, "aldosadvanture1.png"},
    {0xcd1f, "aldosadvanture2.png"}, {0xcf2d, "authors.png"}};

// graphics that can be positioned
struct fileInfo graphics[] = {
    {0x28B0, "chest.png"},      {0x299D, "barrelsource.png"},
    {0x29D6, "barrelsink.png"}, {0x2E19, "barrier.png"},
    {0x2E40, "fire.png"},       {0x2EE1, "gem1.png"},
    {0x2F1A, "gem2.png"},       {0x2F53, "gem4.png"},
    {0x2FF4, "gem3.png"},       {0x3061, "platform.png"},
    {0x3085, "ladder.png"}};

// partly working - no correct colors
struct fileInfo aldoAnims[] = {
    // run right
    {0x06B0, "ar01.png"},
    {0x07B0, "ar02.png"},
    {0x08B0, "ar02.png"},
    {0x09B0, "ar03.png"},
    {0x0AB0, "ar05.png"},
    {0x0BB0, "ar06.png"},
    {0x0CB0, "ar07.png"},
    {0x0DB0, "ar08.png"},
    {0x0EB0, "ar09.png"},
    {0x0FA8, "ar10.png"},
    {0x10A8, "ar11.png"},
    {0x11A8, "ar12.png"},
    {0x12A8, "ar13.png"},
    {0x13A8, "ar14.png"},
    {0x14A8, "ar15.png"},
    {0x15A8, "ar16.png"},
    // run left
    {0x16A8, "al01.png"},
    {0x17A8, "al02.png"},
    {0x18A8, "al03.png"},
    {0x19A8, "al04.png"},
    {0x1AA8, "al05.png"},
    {0x1BA8, "al06.png"},
    {0x1CA8, "al07.png"},
    {0x1DA8, "al08.png"},
    {0x1EA8, "al09.png"},
    {0x1FA8, "al10.png"},
    {0x20A8, "al11.png"},
    {0x21A8, "al12.png"},
    {0x22A8, "al13.png"},
    {0x23A8, "al14.png"},
    {0x24A8, "al15.png"},
    {0x25A8, "al16.png"},
    // jump right
    {0x26A8, "ajr.png"},
    // jump left
    {0x27A8, "ajl.png"},
    // aldo fall
    {0x30C8, "af.png"},
    // aldo ladder anims
    {0x31D0, "ac01.png"},
    {0x32D0, "ac02.png"},
    {0x33D0, "ac03.png"},
    {0x34D0, "ac04.png"},
    {0x35D0, "ac05.png"},
    {0x36D0, "ac06.png"},
    {0x37D0, "ac07.png"},
    {0x38D0, "ac08.png"}};

// partly working - no correct colors
struct fileInfo barrelAnims[] = {{0x2A09, "b01.png"}, {0x2A71, "b02.png"},
                                 {0x2AD9, "b03.png"}, {0x2B41, "b04.png"},
                                 {0x2BA9, "b05.png"}, {0x2C11, "b06.png"},
                                 {0x2C79, "b07.png"}, {0x2CE1, "b08.png"},
                                 {0x2D49, "bf.png"},  {0x2DB1, "bc.png"}};

///////////////////////////
// aldo2 data locations:
///////////////////////////

// full memory layout (start addresses):
// 0x0 - start of executable
// 0x300 - data section / initial values
// aldo movement
// 0x07B0 - 0x27A8
// static graphics ( chest, barrel source and sink )
// 0x29B0 - 0x2AD6
// barrel
// 0x2B09 - 0x2EB1
// static graphics ( rest )
// 0x2F19 - 0x3185
// aldo fall and ladder
// 0x31D0 - 0x39D0
// aldo static (lifes)
// 0x3ad0
// 0x3B20 - level data ptrs
// level data - frigid air
// 3b45 - 3c04
// level data - fireball
// 3c04 - 3d5c
// level data - guess1
// 3d5c - 3dea
// level data - guess2
// 3dee - 3ec3
// level data - maze craze 1
// 4105 - 4340
// level data - maze craze 3
// 4340 - 4596
// level data - maze craze 2
// 4596 - 47be
// level data - mtAldo
// 47be - 4846
// level data - icySlide
// 4846 - 48ed
// level data - wetWorld
// 48ed - 49bb
// level data - badBarrels
// 49bf - 4b0f
// level data - lucky feeling
// 4b0f - 4cc0
// Level graphics
// 0x4cc4 - 0x5b47 - frigidAir
// 0x5b8a          - fireball
// 0x5f25 - 0x6b30 - guess1
// 0x6b42 - 0x7454 - guess2
// 0x747c          - maze craze
// 0x75ee - 0x7b05 - mtAldo
// 0x7d5b - 0x85cd - icySlide
// 0x8797 - 0x9546 - wetWorld
// 0x95eb - 0x9896 - badBarrels
// 0x9a83 - 0x9da7 - luckyFeeling
// 0x9dda - all gone
// 0xa0f0          - text ptrs
// 0xa122 - 0xa62b - texts
// 0xa630          - code segment
// 0x0BD60 - 0x11AF3 - intros
// 0x11C94 - 0x12721 - outros
// 0x14700 - eof

struct fileInfo fileLevels2[] = {{0x3B20, "levels.dat"}};

struct fileInfo fileLevels2Variants[] = {{0x4340, "MazeCraze1.dat"},
                                         {0x4105, "MazeCraze2.dat"},
                                         {0x4596, "MazeCraze3.dat"}};

// graphics containing absolute position in the first two words
struct fileInfo graphicsWithPos2[] = {
    // codesegment starts at 0xA630 offset from given values
    {0x0BD60, "intro01.png"}, {0x0BECF, "intro02.png"},
    {0x0C0A1, "intro03.png"}, {0x0C130, "intro04.png"},
    {0x0C1C6, "intro05.png"}, {0x0C25C, "intro06.png"},
    {0x0C2C8, "intro07.png"}, {0x0C75A, "intro08.png"},
    {0x0CEB6, "intro09.png"}, {0x0D526, "intro10.png"},
    {0x0D9F2, "intro11.png"}, {0x0E26E, "intro12.png"},
    {0x0F1C5, "intro13.png"}, {0x10662, "intro14.png"},
    {0x11317, "intro15.png"}, {0x11478, "intro16.png"},
    {0x115A4, "intro17.png"}, {0x115DD, "intro18.png"},
    {0x11781, "intro19.png"}, {0x11AF3, "intro20.png"},

    {0x11C94, "outro01.png"}, {0x11FBE, "outro02.png"},
    {0x1227D, "outro03.png"}, {0x123D7, "outro04.png"},
    {0x12721, "outro05.png"},

    {0x9dda, "allgone.png"}};

// graphics that can be positioned
struct fileInfo graphics2[] = {
    {0x29B0, "chest.png"},      {0x2A9D, "barrelsource.png"},
    {0x2AD6, "barrelsink.png"}, {0x2F19, "barrier.png"},
    {0x2F40, "fire.png"},       {0x2FE1, "gem1.png"},
    {0x301A, "gem2.png"},       {0x30F4, "gem4.png"},
    {0x3053, "gem3.png"},       {0x3161, "platform.png"},
    {0x3185, "ladder.png"},     {0x3ad0, "aldoStatic.png"},
};

// partly working - no correct colors
struct fileInfo aldoAnims2[] = {
    // run right
    {0x07B0, "ar01.png"},
    {0x08B0, "ar02.png"},
    {0x09B0, "ar03.png"},
    {0x0AB0, "ar04.png"},
    {0x0BB0, "ar05.png"},
    {0x0CB0, "ar06.png"},
    {0x0DB0, "ar07.png"},
    {0x0EB0, "ar08.png"},
    {0x0FA8, "ar09.png"},
    {0x10A8, "ar10.png"},
    {0x11A8, "ar11.png"},
    {0x12A8, "ar12.png"},
    {0x13A8, "ar13.png"},
    {0x14A8, "ar14.png"},
    {0x15A8, "ar15.png"},
    // run left
    {0x16A8, "al01.png"},
    {0x17A8, "al02.png"},
    {0x18A8, "al03.png"},
    {0x19A8, "al04.png"},
    {0x1AA8, "al05.png"},
    {0x1BA8, "al06.png"},
    {0x1CA8, "al07.png"},
    {0x1DA8, "al08.png"},
    {0x1EA8, "al09.png"},
    {0x1FA8, "al10.png"},
    {0x20A8, "al11.png"},
    {0x21A8, "al12.png"},
    {0x22A8, "al13.png"},
    {0x23A8, "al14.png"},
    {0x24A8, "al15.png"},
    {0x25A8, "al16.png"},
    // jump right
    {0x26A8, "ajr.png"},
    // jump left
    {0x27A8, "ajl.png"},
    // aldo fall
    {0x30C8, "af.png"},
    // aldo ladder anims
    {0x31D0, "ac01.png"},
    {0x32D0, "ac02.png"},
    {0x33D0, "ac03.png"},
    {0x34D0, "ac04.png"},
    {0x35D0, "ac05.png"},
    {0x36D0, "ac06.png"},
    {0x37D0, "ac07.png"},
    {0x38D0, "ac08.png"},
    // unreferenced ladder idle anim
    {0x39D0, "acIdle.png"},
};

// partly working - no correct colors
struct fileInfo barrelAnims2[] = {{0x2B09, "b01.png"}, {0x2B71, "b02.png"},
                                  {0x2BD9, "b03.png"}, {0x2C41, "b04.png"},
                                  {0x2CA9, "b05.png"}, {0x2D11, "b06.png"},
                                  {0x2D79, "b07.png"}, {0x2DE1, "b08.png"},
                                  {0x2E49, "bf.png"},  {0x2EB1, "bc.png"}};

// notes on aldo3: - assuming a different compiler
// code starts strange and jumps to a code segment at 0x65b0 (exactly: 0x65b6)
// function at 0x6625
// "known" code segment and entry function at 0ee1:0000 ( equals 0x3bd0 in
// binary) "known" code segment and entry function at 0ee1:008e - initial setup
// "known" code segment and entry function at 0ee1:012c - static scene render
// "known" code segment and entry function at 0ee1:0534 - game loop
// "known" code segment and entry function at 0ee1:1000 -
// checkGameRulesAndExitOrRestart

std::map<uint16_t, struct graphicPositioned>
    knownGraphicsAddrs; // to extract only unique graphic addresses
std::string lastFilename;
SDL_Texture *lastTex;

// https://moddingwiki.shikadi.net/wiki/EGA_Palette
#define COLOR_BLACK 0x00
#define COLOR_BLUE 0x01
#define COLOR_GREEN 0x02
#define COLOR_RED 0x04
#define COLOR_LIGHT_GRAY 0x7
#define COLOR_YELLOW_BROWN 0x14
#define COLOR_MAGENTA 0x61
#define RGBA_TRANSPARENT 0x00000000

#define SET_PALETTE_COLOR(index, color) activeColorPalette[index] = color

uint8_t colorBackground = COLOR_LIGHT_GRAY;
uint8_t colorForeground = COLOR_BLACK;

std::array<uint8_t, 16> activeColorPalette;

void setColorPalette() {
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

  // SET_PALETTE_COLOR(0, 0);
  // SET_PALETTE_COLOR(1, 1);
  // SET_PALETTE_COLOR(2, 2);
  // SET_PALETTE_COLOR(3, 3);
  // SET_PALETTE_COLOR(4, 4);
  // SET_PALETTE_COLOR(5, 5);
  // SET_PALETTE_COLOR(6, 6); // or 20
  // SET_PALETTE_COLOR(7, 7);
  // SET_PALETTE_COLOR(8, 8);
  // SET_PALETTE_COLOR(9, 9);
  // SET_PALETTE_COLOR(10, 10);
  // SET_PALETTE_COLOR(11, 11);
  // SET_PALETTE_COLOR(12, 12);
  // SET_PALETTE_COLOR(13, 13);
  // SET_PALETTE_COLOR(14, 14);
  // SET_PALETTE_COLOR(15, 15);
}

uint32_t ega6bitTo32bitArgb(uint8_t ega) {
  // clang-format off
  /*
  Default EGA 16-Color Palette
  Color 	Name 						RGB 			Binary 	Decimal
  0 			black 					#000000 	000000 	0
  1 			blue 						#0000AA 	000001 	1
  2 			green 					#00AA00 	000010 	2
  3 			cyan 						#00AAAA 	000011 	3
  4 			red 						#AA0000 	000100 	4
  5 			magenta 				#AA00AA 	000101 	5
  6 			yellow / brown 	#AA5500 	010100 	20
  7 			white / l.gray 	#AAAAAA 	000111 	7
  8 			dark gray				#555555 	111000 	56
  9 			bright blue 		#5555FF 	111001 	57
  10 			bright green 		#55FF55 	111010 	58
  11 			bright cyan 		#55FFFF 	111011 	59
  12 			bright red 			#FF5555 	111100 	60
  13 			bright magenta 	#FF55FF 	111101 	61
  14 			bright yellow 	#FFFF55 	111110 	62
  15 			bright white 		#FFFFFF 	111111 	63
  */
  // clang-format on
  uint8_t r = 85 * (((ega >> 1) & 2) | (ega >> 5) & 1);
  uint8_t g = 85 * ((ega & 2) | (ega >> 4) & 1);
  uint8_t b = 85 * (((ega << 1) & 2) | (ega >> 3) & 1);
  uint8_t a = 255;
  return a << 24 | b << 16 | g << 8 | r << 0;
}

uint32_t colorPaletteToRgba(uint8_t ega) {
  return ega6bitTo32bitArgb(activeColorPalette[ega]);
}

void loadTexture(struct fileInfo *fi, SDL_Renderer *renderer) {
  SDL_Surface *surface = IMG_Load(fi->filename.c_str());
  fi->texture = SDL_CreateTextureFromSurface(renderer, surface);
  if (fi->texture == NULL)
    fprintf(stderr, "Error creating texture %s: %s", fi->filename.c_str(),
            IMG_GetError());
  SDL_FreeSurface(surface);
}

SDL_Texture *loadPngTexture(const char *filename, SDL_Renderer *renderer) {
  SDL_Surface *surface = IMG_Load(filename);
  SDL_Texture *tex = SDL_CreateTextureFromSurface(renderer, surface);
  if (tex == NULL)
    fprintf(stderr, "Error creating texture %s: %s", filename, IMG_GetError());
  SDL_FreeSurface(surface);
  return tex;
}

struct graphicPositioned
readImageBarrels(FILE *image, long fileOffset, const char *filename,
                 bool hasPositionInfo, int sizeX, int sizeY, int vgaDirectDraw,
                 int aldoVersion, SDL_Renderer *renderer,
                 std::vector<uint8_t> &raw) {
  // barrel anims - original uses the bit mask register of VGA, to either take
  // the previous value of the pipeline or the one encoded is ANDed with some
  // latch register ... have not found out whats in there, but palette zero
  // would be plausible
  png_structp png_ptr = NULL;
  png_infop info_ptr = NULL;
  struct graphicPositioned graphic;
  int clrs = 0, palette = 0;
  int returnCode = 0;
  if (image) {
    fseek(image, fileOffset, SEEK_SET);
    graphic.dim.height = sizeX;
    graphic.dim.width = sizeY;

    // generate RGBA pixel format
    std::vector<std::vector<uint32_t>> rows(graphic.dim.height);
    for (int y = 0; y < graphic.dim.height; ++y)
      rows[y] = std::vector<uint32_t>(graphic.dim.width);

    // convert image data into rgba rows
    for (int l = 0; l < graphic.dim.height; ++l) {
      auto &row = rows[l];
      for (int c = 0; c < 4; ++c) {
        uint8_t eightPixels;
        uint8_t palette = 0;
        fread(&eightPixels, 1, 1, image);
        for (int i = 0; i < 8; ++i) // 8 pixels encoded
        {
          if ((eightPixels >> (7 - i)) & 1) // black (palette index 0) or not
          {
            row[c * 8 + i] = colorPaletteToRgba(palette);
            raw.push_back(palette);
          } else
            raw.push_back(-1);
        }
      }
    }

    // Initialize png structures
    png_ptr = png_create_write_struct(PNG_LIBPNG_VER_STRING, NULL, NULL, NULL);
    if (png_ptr == NULL) {
      fprintf(stderr, "Could not allocate write struct\n");
      returnCode = -1;
      goto finalise;
    }
    info_ptr = png_create_info_struct(png_ptr);
    if (info_ptr == NULL) {
      fprintf(stderr, "Could not allocate info struct\n");
      returnCode = -1;
      goto finalise;
    }
    if (setjmp(png_jmpbuf(png_ptr))) {
      fprintf(stderr, "Error during png creation\n");
      returnCode = -1;
      goto finalise;
    }

    // Open file for writing (binary mode)
    FILE *fp = fopen(filename, "wb");
    if (fp == NULL) {
      // Creating directory if it may not exist - thanks geeksforgeeks for
      // code sample

      if (mkdir(aldoVersion == 1 ? "aldo1" : "aldo2"
#if !defined(_WIN32)
                ,
                0777
#endif
                ) == -1) {
        fprintf(stderr, "Could not open file %s for writing\n", filename);
        returnCode = -1;
        goto finalise;
      } else {
        fp = fopen(filename, "wb");
      }
      if (fp == 0) {
        fprintf(stderr, "Could not open file %s for writing\n", filename);
        returnCode = -1;
        goto finalise;
      }
    }
    // Write png
    png_init_io(png_ptr, fp);
    png_set_IHDR(png_ptr, info_ptr, graphic.dim.width, graphic.dim.height, 8,
                 PNG_COLOR_TYPE_RGBA, PNG_INTERLACE_NONE,
                 PNG_COMPRESSION_TYPE_DEFAULT, PNG_FILTER_TYPE_BASE);
    png_write_info(png_ptr, info_ptr);
    for (const auto &r : rows)
      png_write_row(png_ptr, (png_bytep)r.data());
    png_write_end(png_ptr, NULL);
    if (fp)
      fclose(fp);
  }
finalise:
  if (info_ptr != NULL)
    png_free_data(png_ptr, info_ptr, PNG_FREE_ALL, -1);
  if (png_ptr != NULL)
    png_destroy_write_struct(&png_ptr, (png_infopp)NULL);
  graphic.tex = loadPngTexture(filename, renderer);
  knownGraphicsAddrs.emplace(fileOffset, graphic);
  return graphic;
}

struct graphicPositioned readImageAldo(FILE *image, long fileOffset,
                                       const char *filename,
                                       bool hasPositionInfo, int sizeX,
                                       int sizeY, int vgaDirectDraw,
                                       int aldoVersion, SDL_Renderer *renderer,
                                       std::vector<uint8_t> &raw) {
  // aldo anims - original directly writes to vga memory planes 2
  // and 3 out of [0,3], read them both and derive the palette index
  png_structp png_ptr = NULL;
  png_infop info_ptr = NULL;
  struct graphicPositioned graphic;
  int clrs = 0, palette = 0;
  int returnCode = 0;
  if (image) {
    fseek(image, fileOffset, SEEK_SET);
    graphic.dim.height = sizeX;
    graphic.dim.width = sizeY;

    // generate RGBA pixel format
    graphic.dim.width *= 8;
    const int rowbytes = graphic.dim.width * 4; // * 4 for rgba
    std::vector<std::vector<uint8_t>> rows(graphic.dim.height);
    for (int y = 0; y < graphic.dim.height; ++y)
      rows[y] = std::vector<uint8_t>(rowbytes);

    // convert image data into rgba rows
    for (int c = 0; c < 2; ++c) {
      for (int l = 0; l < graphic.dim.height; ++l) {
        const auto &row = rows[l];
        for (int p = 0; p < graphic.dim.width / 8; ++p) {
          png_byte eightPixels;
          fread(&eightPixels, 1, 1, image);
          for (size_t i = 0; i < 8; ++i) {
            const bool isColored = (eightPixels >> (7 - i) & 0x1) != 0;
            uint32_t *asRgba = (uint32_t *)&row[p * 8 * 4 + i * 4];
            if (isColored)
              *asRgba |= isColored << (3 - c); // NOTE: c0 == vga plane 2 and
                                               // c1 == vga plane 3 (of [0,3])
            if (c == 1) {
              if (*asRgba != 0) {
                *asRgba = colorPaletteToRgba(*asRgba);
                raw.push_back(*asRgba);
              } else // skip background color so it stays transparent
              {
                *asRgba = RGBA_TRANSPARENT;
                raw.push_back(-1);
              }
            }
          }
        }
      }
    }

    // Initialize png structures
    png_ptr = png_create_write_struct(PNG_LIBPNG_VER_STRING, NULL, NULL, NULL);
    if (png_ptr == NULL) {
      fprintf(stderr, "Could not allocate write struct\n");
      returnCode = -1;
      goto finalise;
    }
    info_ptr = png_create_info_struct(png_ptr);
    if (info_ptr == NULL) {
      fprintf(stderr, "Could not allocate info struct\n");
      returnCode = -1;
      goto finalise;
    }
    if (setjmp(png_jmpbuf(png_ptr))) {
      fprintf(stderr, "Error during png creation\n");
      returnCode = -1;
      goto finalise;
    }

    // Open file for writing (binary mode)
    FILE *fp = fopen(filename, "wb");
    if (fp == NULL) {
      // Creating directory if it may not exist - thanks geeksforgeeks for
      // code sample

      if (mkdir(aldoVersion == 1 ? "aldo1" : "aldo2"
#if !defined(_WIN32)
                ,
                0777
#endif
                ) == -1) {
        fprintf(stderr, "Could not open file %s for writing\n", filename);
        returnCode = -1;
        goto finalise;
      } else {
        fp = fopen(filename, "wb");
      }
      if (fp == 0) {
        fprintf(stderr, "Could not open file %s for writing\n", filename);
        returnCode = -1;
        goto finalise;
      }
    }
    // Write png
    png_init_io(png_ptr, fp);
    png_set_IHDR(png_ptr, info_ptr, graphic.dim.width, graphic.dim.height, 8,
                 PNG_COLOR_TYPE_RGBA, PNG_INTERLACE_NONE,
                 PNG_COMPRESSION_TYPE_DEFAULT, PNG_FILTER_TYPE_BASE);
    png_write_info(png_ptr, info_ptr);
    for (const auto &r : rows)
      png_write_row(png_ptr, (png_bytep)r.data());
    png_write_end(png_ptr, NULL);
    if (fp)
      fclose(fp);
  }
finalise:
  if (info_ptr != NULL)
    png_free_data(png_ptr, info_ptr, PNG_FREE_ALL, -1);
  if (png_ptr != NULL)
    png_destroy_write_struct(&png_ptr, (png_infopp)NULL);
  graphic.tex = loadPngTexture(filename, renderer);
  knownGraphicsAddrs.emplace(fileOffset, graphic);
  return graphic;
}

struct graphicPositioned readImage(FILE *image, long fileOffset,
                                   const char *filename, bool hasPositionInfo,
                                   int sizeX, int sizeY, int vgaDirectDraw,
                                   int aldoVersion, SDL_Renderer *renderer,
                                   std::vector<uint8_t> &raw) {
  png_structp png_ptr = NULL;
  png_infop info_ptr = NULL;
  struct graphicPositioned graphic;
  int clrs = 0, palette = 0;
  int returnCode = 0;
  if (image) {
    fseek(image, fileOffset, SEEK_SET);
    // read and skip position info
    if (hasPositionInfo) {
      fread(&graphic.pos.right, 1, 2, image);
      fread(&graphic.pos.down, 1, 2, image);
    }
    if (sizeX == 0 &&
        sizeY == 0) // static graphics with dimensions and color channels given
    {
      fread(&graphic.dim.height, 1, 2, image);
      if (aldoVersion == 2 &&
          graphic.dim.height == 0xFFFF) // multiple graphics referenced
      {
        fread(&fileOffset, 1, 2, image);
        fileOffset += 0x300;
        for (const auto &k : knownGraphicsAddrs)
          if (fileOffset == k.first)
            return k.second;
        fseek(image, fileOffset, SEEK_SET);
        fread(&graphic.dim.height, 1, 2, image);
      }
      fread(&graphic.dim.width, 1, 2, image); // multiple of 8
      fread(&clrs, 1, 1, image);
    } else { // aldo and barrel anims - direct write to vga memory planes 2
             // and 3 out of [0,3] for aldo and plane 3 only for barrels
      // barrels are foreground color so 0x00 as palette
      graphic.dim.height = sizeX;
      graphic.dim.width = sizeY;
      clrs = 2;
    }

    // generate RGBA pixel format
    graphic.dim.width *=
        8; // * 8 for eight pixels per byte and color/palette channel
    const int rowbytes = graphic.dim.width * 4; // * 4 for rgba
    std::vector<std::vector<uint8_t>> rows(graphic.dim.height);
    for (int y = 0; y < graphic.dim.height; ++y)
      rows[y] = std::vector<uint8_t>(rowbytes);

    // convert image data into rgba rows
    for (int c = 0; c < clrs; ++c) {
      fread(&palette, 1, 1, image);
      uint32_t rgb_color = colorPaletteToRgba(palette);
      for (int l = 0; l < graphic.dim.height; ++l) {
        const auto &row = rows[l];
        for (int p = 0; p < graphic.dim.width / 8;
             ++p) // width * 8 because implicity its 1 bit per pixel for this
                  // color channel
        {
          png_byte eightPixels;
          fread(&eightPixels, 1, 1, image);
          for (size_t i = 0; i < 8; ++i) {
            const bool isColored = (eightPixels >> (7 - i) & 0x1) != 0;
            uint32_t *asRgba = (uint32_t *)&row[p * 8 * 4 + i * 4];
            if (isColored)
              *asRgba |= rgb_color;
            raw.push_back(palette);
          }
        }
      }
    }

    // Initialize png structures
    png_ptr = png_create_write_struct(PNG_LIBPNG_VER_STRING, NULL, NULL, NULL);
    if (png_ptr == NULL) {
      fprintf(stderr, "Could not allocate write struct\n");
      returnCode = -1;
      goto finalise;
    }
    info_ptr = png_create_info_struct(png_ptr);
    if (info_ptr == NULL) {
      fprintf(stderr, "Could not allocate info struct\n");
      returnCode = -1;
      goto finalise;
    }
    if (setjmp(png_jmpbuf(png_ptr))) {
      fprintf(stderr, "Error during png creation\n");
      returnCode = -1;
      goto finalise;
    }

    // Open file for writing (binary mode)
    FILE *fp = fopen(filename, "wb");
    if (fp == NULL) {
      // Creating directory if it may not exist - thanks geeksforgeeks for
      // code sample

      if (mkdir(aldoVersion == 1 ? "aldo1" : "aldo2"
#if !defined(_WIN32)
                ,
                0777
#endif
                ) == -1) {
        fprintf(stderr, "Could not open file %s for writing\n", filename);
        returnCode = -1;
        goto finalise;
      } else {
        fp = fopen(filename, "wb");
      }
      if (fp == 0) {
        fprintf(stderr, "Could not open file %s for writing\n", filename);
        returnCode = -1;
        goto finalise;
      }
    }
    // Write png
    png_init_io(png_ptr, fp);
    png_set_IHDR(png_ptr, info_ptr, graphic.dim.width, graphic.dim.height, 8,
                 PNG_COLOR_TYPE_RGBA, PNG_INTERLACE_NONE,
                 PNG_COMPRESSION_TYPE_DEFAULT, PNG_FILTER_TYPE_BASE);
    png_write_info(png_ptr, info_ptr);
    for (const auto &r : rows)
      png_write_row(png_ptr, (png_bytep)r.data());
    png_write_end(png_ptr, NULL);
    if (fp)
      fclose(fp);
  }
finalise:
  if (info_ptr != NULL)
    png_free_data(png_ptr, info_ptr, PNG_FREE_ALL, -1);
  if (png_ptr != NULL)
    png_destroy_write_struct(&png_ptr, (png_infopp)NULL);
  graphic.tex = loadPngTexture(filename, renderer);
  knownGraphicsAddrs.emplace(fileOffset, graphic);
  return graphic;
}

void readLevel(FILE *binary, struct levelData &lvl, int aldoVersion,
               size_t levelNumber, SDL_Renderer *renderer) {
  uint8_t nElements;
  long startAdr = ftell(binary);
  if (aldoVersion == 2)
    fread(&lvl.colors, 1, sizeof(struct palette), binary);
  std::string aldoFolder = aldoVersion == 1 ? "aldo1/" : "aldo2/";

  // platforms
  fread(&nElements, 1, 1, binary);
  for (size_t i = 0; i < nElements; ++i) {
    platform p;
    fread(&p.numOfSegments, 1, 1, binary);
    fread(&p.pos.down, 1, 2, binary);
    fread(&p.pos.right, 1, 2, binary);
    lvl.platforms.emplace_back(p);
  }
  // ladders
  fread(&nElements, 1, 1, binary);
  for (size_t i = 0; i < nElements; ++i) {
    ladder ld = {};
    fread(&ld.numOfStruts, 1, 1, binary);
    fread(&ld.pos.down, 1, 2, binary);
    fread(&ld.pos.right, 1, 2, binary);
    ld.dim.height = ld.dim.height * ld.numOfStruts + 3;
    lvl.ladders.emplace_back(ld);
  }
  // chests
  fread(&nElements, 1, 1, binary);
  for (size_t i = 0; i < nElements; ++i) {
    chest c;
    fread(&c.pos.down, 1, 2, binary);
    fread(&c.pos.right, 1, 2, binary);
    lvl.chests.emplace_back(c);
  }
  // barrel sources
  fread(&nElements, 1, 1, binary);
  for (size_t i = 0; i < nElements; ++i) {
    barrelSource bsrc;
    fread(&bsrc.pos.down, 1, 2, binary);
    fread(&bsrc.pos.right, 1, 2, binary);
    lvl.barrelSources.emplace_back(bsrc);
  }
  // barrel sinks
  fread(&nElements, 1, 1, binary);
  for (size_t i = 0; i < nElements; ++i) {
    barrelSink bsnk;
    fread(&bsnk.pos.down, 1, 2, binary);
    fread(&bsnk.pos.right, 1, 2, binary);
    lvl.barrelSinks.emplace_back(bsnk);
  }
  // gems
  fread(&nElements, 1, 1, binary);
  for (size_t i = 0; i < nElements; ++i) {
    gem g;
    fread(&g.pos.down, 1, 2, binary);
    fread(&g.pos.right, 1, 2, binary);
    lvl.gems.emplace_back(g);
  }
  // logos
  fread(&nElements, 1, 1, binary);
  lvl.miscellaneous.reserve(nElements + 1);
  for (size_t i = 0; i < nElements; ++i) {
    logo lg;
    long graphicAddr = 0;
    fread(&graphicAddr, 1, 2, binary);
    graphicAddr += 0x300; // section offset in binary image
    size_t currOffset = ftell(binary);
    std::string logoName = aldoVersion == 1 ? levelNamesAldo1[levelNumber]
                                            : levelNamesAldo2[levelNumber];
    if (nElements > 1)
      logoName += std::to_string(i);
    logoName += std::string(".png");
    lg.filename = logoName;
    fseek(binary, graphicAddr, SEEK_SET);
    fread(&lg.pos.right, 1, 2, binary);
    fread(&lg.pos.down, 1, 2, binary);
    graphicAddr += 4;
    struct graphicPositioned res =
        readImage(binary, graphicAddr, logoName.c_str(), false, 0, 0, 0,
                  aldoVersion, renderer, lg.rawImg);
    if (res.tex == nullptr) // FIXME: this is probably a source of error
    {
      lg.filename = lastFilename;
      lg.tex = lastTex;
    } else {
      lastFilename = logoName;
      lg.tex = res.tex;
    }
    lg.dim = res.dim;
    lg.renderer = renderer;
    lg.filename = aldoFolder + lg.filename;
    fseek(binary, currOffset, SEEK_SET);
    lvl.miscellaneous.emplace_back(lg);
  }
  // barriers
  fread(&nElements, 1, 1, binary);
  lvl.barriers.resize(nElements);
  for (size_t i = 0; i < nElements; ++i) {
    barrier b;
    fread(&b.pos.down, 1, 2, binary);
    fread(&b.pos.right, 1, 2, binary);
    lvl.barriers[i] = b;
  }
  // fires
  fread(&nElements, 1, 1, binary);
  for (size_t i = 0; i < nElements; ++i) {
    fire f;
    fread(&f.numOfSegments, 1, 1, binary);
    fread(&f.pos.down, 1, 2, binary);
    fread(&f.pos.right, 1, 2, binary);
    lvl.fires.emplace_back(f);
  }
  // vanishing platforms(straight lines)
  fread(&nElements, 1, 1, binary);
  for (size_t i = 0; i < nElements; ++i) {
    line vp;
    fread(&vp.color, 1, 1, binary);
    fread(&vp.width, 1, 2, binary);
    fread(&vp.pos.down, 1, 2, binary);  // vertical pos
    fread(&vp.pos.right, 1, 2, binary); // horizontal pos
    lvl.lines.emplace_back(vp);
  }
  // aldo start pos
  fread(&lvl.startPos.right, 1, 2, binary);
  fread(&lvl.startPos.down, 1, 2, binary);
}

void readLevels(FILE *binary, long levelDataOffset, size_t aldoVersion,
                SDL_Renderer *renderer, struct gameData &linfo) {
  uint8_t numOfLevels = 10;
  std::vector<long> levelPtr;
  fseek(binary, levelDataOffset, SEEK_SET);
  // read number of levels and the pointer list
  fread(&numOfLevels, 1, 1, binary);
  levelPtr.resize(numOfLevels);
  linfo.levels.resize(numOfLevels);
  for (size_t i = 0; i < numOfLevels; ++i) {
    fread(&levelPtr[i], 1, 2, binary);
    levelPtr[i] += 0x300; // section offset in binary image
  }
  if (aldoVersion == 2) {
    levelPtr.resize(numOfLevels);
    linfo.levels.resize(numOfLevels + 2); // maze craze 3 variants
    // maze craze: code at bb70 (0x1540 in assembly) gets called as init fct
    // guess2    : code at bbAC (0x158C in assembly) - init function seems to
    // only change color palette maybe or yet unciphered data further
    // redirection at 0x3B27 -> 0x3EC3 that loads code at 3b35 -> 3bc7 +
    // (cs:0x28 & 0xE) (time maybe?) - with cs:0x28==0x8 its 3b3d -> resulting
    // in 0x4040 (0x4340 in binary) being the levelData, possible other
    // addresses: 0x4040 (0x4340), 0x3E05 (0x4105), 0x4296 (0x4596) ... no
    // this cannot be reached ... 0x3B07 (0x3E07), 0x3D01 (0x4001)
  }
  // read each level data
  for (size_t l = 0; l < numOfLevels; ++l) {
    auto &lvl = linfo.levels[l];
    fseek(binary, levelPtr[l], SEEK_SET);
    if (aldoVersion == 2) {
      uint16_t word;
      fread(&word, 1, 2, binary);
      if (word == 0xFFFF) // 0xFF indicates a pointer to an initFct() in the
                          // next two bytes and therefore possibly multiple
                          // instances of this level in case of maze craze
      {
        uint16_t introFct;
        fread(&introFct, 1, 2, binary);
        linfo.levels[l].introFct = introFct;
      } else
        fseek(binary, -2, SEEK_CUR);
      if (aldoVersion == 2 &&
          l == 3) { // maze craze - append two variants to the back
        fseek(binary, fileLevels2Variants[1].offset, SEEK_SET);
        readLevel(binary, linfo.levels[linfo.levels.size() - 2], aldoVersion, l,
                  renderer);
        fseek(binary, fileLevels2Variants[2].offset, SEEK_SET);
        readLevel(binary, linfo.levels[linfo.levels.size() - 1], aldoVersion, l,
                  renderer);
        fseek(binary, fileLevels2Variants[0].offset, SEEK_SET);
      }
    }
    readLevel(binary, linfo.levels[l], aldoVersion, l, renderer);
  }
  const std::vector<std::string> *namesPtr = nullptr;
  switch (aldoVersion) {
  case 1:
    namesPtr = &levelNamesAldo1;
    break;
  case 2:
    namesPtr = &levelNamesAldo2;
    break;
  case 3:
    namesPtr = &levelNamesAldo3;
    break;
  default:
    break;
  }
  if (namesPtr) {
    for (size_t i = 0; i < namesPtr->size(); ++i)
      linfo.levels[i].name = namesPtr->at(i);
  }
}

std::string dosToStdString(FILE *binary, uint16_t addr) {
  std::string result;
  char c;
  fseek(binary, addr, SEEK_SET);
  do {
    fread(&c, 1, 1, binary);
    result += c;
  } while (c != '$');
  result.pop_back();
  if (result.back() == '\n')
    result.pop_back();
  if (result.back() == '\r')
    result.pop_back();
  return result;
}

std::vector<std::string> dostextlist(FILE *binary, uint16_t addr) {
  size_t currAddr = ftell(binary);
  fseek(binary, addr, SEEK_SET);
  std::vector<std::string> result;
  std::vector<uint16_t> addresses;
  uint8_t numOfEntries = 0;
  fread(&numOfEntries, 1, 1, binary);
  result.resize(numOfEntries);
  uint8_t unknown;
  fread(&unknown, 1, 1, binary); // dummy, alignment, ... don't know
  addresses.resize(numOfEntries);
  for (size_t i = 0; i < numOfEntries; ++i)
    fread(&addresses[i], 1, 2, binary);
  for (size_t i = 0; i < numOfEntries; ++i)
    result[i] = dosToStdString(binary, addresses[i]);
  fseek(binary, currAddr, SEEK_SET);
  return result;
}

std::vector<int16_t> readJumpTrajectory(FILE *binary, size_t addr) {
  size_t currAddr = ftell(binary);
  fseek(binary, addr, SEEK_SET);
  const size_t numOfEntries = 32;
  std::vector<int16_t> result(numOfEntries);
  for (size_t i = 0; i < numOfEntries; ++i)
    fread(&result[i], 1, 2, binary);
  fseek(binary, currAddr, SEEK_SET);
  return result;
}

int readAndExtractAldoFiles(const char *filename, struct gameData &target,
                            SDL_Renderer *renderer) {
  target.image = fopen(filename, "rb");
  if (!target.image) {
    fprintf(stderr, "Cannot open input file %s\n", filename);
    return 1;
  }
  if (strlen(filename) > 7) // aldo version from binary name
  {
    int num = atoi(filename + strlen(filename) - 5);
    if (num > 1)
      target.version = num;
    fprintf(stderr, "Aldo version %i\n", target.version);
  }
  target.renderer = renderer;
  std::string aldoFolder = target.version == 1 ? "aldo1/" : "aldo2/";
  if (target.version == 1) {
    setColorPalette();
    target.chest = graphic(0x28B0);
    target.barrelSource = graphic(0x299D);
    target.barrelSinks = graphic(0x29D6);
    target.barrier = graphic(0x2E19);
    target.fire = graphic(0x2E40);
    target.platform = graphic(0x3061);
    target.ladder = graphic(0x3085);
    target.aldoStatic = graphic(0x39d0);
    target.gems.emplace_back(graphic(0x2EE1));
    target.gems.emplace_back(graphic(0x2F1A));
    target.gems.emplace_back(graphic(0x2F53));
    target.gems.emplace_back(graphic(0x2FF4));
    target.allGone = graphicPositioned(0x5496);
    target.introGraphics.emplace_back(graphicPositioned(0x57a0));
    target.introGraphics.emplace_back(graphicPositioned(0x8da0));
    target.introGraphics.emplace_back(graphicPositioned(0xc720));
    target.introGraphics.emplace_back(graphicPositioned(0xcd1f));
    target.introGraphics.emplace_back(graphicPositioned(0xcf2d));
    target.aldoAnims =
        textureAtlasAldo(0x06B0, 16, 8, 0x30C8, 0x31D0, renderer);
    target.barrelAnims = textureAtlasBarrel(0x2A09, 8, renderer);
    target.introTexts.emplace_back(dosToStdString(target.image, 0x3A20));
    target.introTexts.emplace_back(dosToStdString(target.image, 0x3A24));
    target.introTexts.emplace_back(dosToStdString(target.image, 0x3A4D));
    target.introTexts.emplace_back(dosToStdString(target.image, 0x3A51));
    target.introTexts.emplace_back(dosToStdString(target.image, 0x3A97));
    target.introTexts.emplace_back(dosToStdString(target.image, 0x3ADC));
    target.introTexts.emplace_back(dosToStdString(target.image, 0x3B1C));
    target.introTexts.emplace_back(dosToStdString(target.image, 0x3B20));
    target.introTexts.emplace_back(dosToStdString(target.image, 0x3B5E));
    target.introTexts.emplace_back(dosToStdString(target.image, 0x3B9D));
    target.introTexts.emplace_back(dosToStdString(target.image, 0x3BDB));
    target.introTexts.emplace_back(dosToStdString(target.image, 0x3C1E));
    target.introTexts.emplace_back(dosToStdString(target.image, 0x3C22));
    target.introTexts.emplace_back(dosToStdString(target.image, 0x3C66));
    target.introTexts.emplace_back(dosToStdString(target.image, 0x3CA7));
    target.introTexts.emplace_back(dosToStdString(target.image, 0x3CE5));
    target.introTexts.emplace_back(dosToStdString(target.image, 0x3D10));
    target.introTexts.emplace_back(dosToStdString(target.image, 0x3D2A));
    target.introTexts.emplace_back(dosToStdString(target.image, 0x3D6C));
    readLevels(target.image, fileLevels[0].offset, target.version, renderer,
               target);
  } else if (target.version == 2) {
    setColorPalette(); // FIXME: this changes with each level / some levels!
    target.chest = graphic(0x29B0);
    target.barrelSource = graphic(0x2A9D);
    target.barrelSinks = graphic(0x2AD6);
    target.barrier = graphic(0x2F19);
    target.fire = graphic(0x2F40);
    target.platform = graphic(0x3161);
    target.ladder = graphic(0x3185);
    target.aldoStatic = graphic(0x3ad0);
    target.gems.emplace_back(graphic(0x2FE1));
    target.gems.emplace_back(graphic(0x301A));
    target.gems.emplace_back(graphic(0x30F4));
    target.gems.emplace_back(graphic(0x3053));
    target.allGone = graphicPositioned(0x9dda);
    target.introGraphics.emplace_back(graphicPositioned(0x0BD60));
    target.introGraphics.emplace_back(graphicPositioned(0x0BECF));
    target.introGraphics.emplace_back(graphicPositioned(0x0C0A1));
    target.introGraphics.emplace_back(graphicPositioned(0x0C130));
    target.introGraphics.emplace_back(graphicPositioned(0x0C1C6));
    target.introGraphics.emplace_back(graphicPositioned(0x0C25C));
    target.introGraphics.emplace_back(graphicPositioned(0x0C2C8));
    target.introGraphics.emplace_back(graphicPositioned(0x0C75A));
    target.introGraphics.emplace_back(graphicPositioned(0x0CEB6));
    target.introGraphics.emplace_back(graphicPositioned(0x0D526));
    target.introGraphics.emplace_back(graphicPositioned(0x0D9F2));
    target.introGraphics.emplace_back(graphicPositioned(0x0E26E));
    target.introGraphics.emplace_back(graphicPositioned(0x0F1C5));
    target.introGraphics.emplace_back(graphicPositioned(0x10662));
    target.introGraphics.emplace_back(graphicPositioned(0x11317));
    target.introGraphics.emplace_back(graphicPositioned(0x11478));
    target.introGraphics.emplace_back(graphicPositioned(0x115A4));
    target.introGraphics.emplace_back(graphicPositioned(0x115DD));
    target.introGraphics.emplace_back(graphicPositioned(0x11781));
    target.introGraphics.emplace_back(graphicPositioned(0x11AF3));
    target.outroGraphics.emplace_back(graphicPositioned(0x11C94));
    target.outroGraphics.emplace_back(graphicPositioned(0x11FBE));
    target.outroGraphics.emplace_back(graphicPositioned(0x1227D));
    target.outroGraphics.emplace_back(graphicPositioned(0x123D7));
    target.outroGraphics.emplace_back(graphicPositioned(0x12721));
    target.aldoAnims =
        textureAtlasAldo(0x07B0, 16, 8, 0x30C8, 0x31D0, renderer);
    target.barrelAnims = textureAtlasBarrel(0x2B09, 8, renderer);
    target.introTexts = dostextlist(target.image, 0xA0f0);
    readLevels(target.image, fileLevels2[0].offset, target.version, renderer,
               target);
  } else {
    fprintf(stderr, "Unsupported aldo version %d - abort reading level data",
            target.version);
    fclose(target.image);
    return 1;
  }
  target.jumpTrajectory = readJumpTrajectory(target.image, 0x0340);
  target.load();
  fclose(target.image);
  target.image = nullptr;
  return 0;
}
