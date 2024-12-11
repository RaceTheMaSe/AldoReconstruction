#include <limits>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vector>


#pragma pack(1)

struct barrelMoveState {
  bool isSolidGround : 1;
  bool isFallingMaybe : 1;
  bool unkown0;
  bool unkown1;
  bool solid2;
  bool unkown3;
  bool dir2;
  bool unkown5;
};

struct inputState {
  bool keyRight : 1;
  bool keyLeft : 1;
  bool keyUp : 1;
  bool keyDown : 1;
  bool unused2 : 1;
  bool keySpace : 1;
  bool keyEscape : 1;
};

enum barrelSpawnMode : uint8_t {
  SM_NONE = 0,
  SM_DELAYING = 1,
  SM_ACTIVE = 2,
  SM_FINISHED = 8
};

struct position {
  int x;
  int y;
};

struct dimension {
  dimension(size_t w, size_t h) : width(w), height(h) {}
  size_t width;
  size_t height;
};

struct offset {
  offset(int x_, int y_) : x(x_), y(y_) {}
  int x;
  int y;
};
struct platform {
  size_t numOfSegments;
  position pos;
};

struct ladder {
  size_t numOfStruts;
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
};

struct logo {
  position pos;
};

struct barrier {
  position pos;
};

struct fire {
  size_t numOfSegments;
  position pos;
  dimension dim = dimension(0, 8);
};

struct vanishingPlatform {
  size_t width;
  position pos;
};

struct barrel {
  position pos;
  dimension dim = dimension(15, 11);
  offset off = offset(5, 2);
  barrelMoveState state;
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

enum moveStateMask {
  MS_NONE = 0x0,
  MS_LEFT = 0x1,
  MS_LADDER = 0x2,
  MS_SOLID = 0x4,
  MS_JUMP = 0x8,
  MS_LADDER2 = 0x10,
  MS_FALL = 0x20,
  MS_LADDERDOWN = 0x40,
  MS_ORIENTATION_RIGHT = 0x80
};

struct aldo {
  position pos;
  dimension dim = dimension(20, 8);
  moveState state;
};

struct levelData {
  std::vector<platform> platforms;
  std::vector<ladder> ladders;
  std::vector<chest> chests;
  std::vector<barrelSource> barrelSources;
  std::vector<barrelSink> barrelSinks;
  std::vector<gem> gems;
  std::vector<logo> logos;
  std::vector<barrier> barriers;
  std::vector<fire> fires;
  std::vector<vanishingPlatform> vanishingPlatforms;
  position aldoStartPos;
};

struct gameData {
  std::vector<levelData> levels;
};

#define ALDO_TORSO_HEIGHT 19;
#define BARREL_HEIGHT 13;

#pragma pack(default)

size_t g_numOfActiveBarrels = 8;

struct game {
  bool bGameOver = false;
  uint8_t currentLevel = std::numeric_limits<uint8_t>::max();
  int b0;
  int b1 = 150;
  int b2;
  int b3;
  bool tickTock = false;
  bool bRoundEnd = false;
  uint8_t barrelSpawnMode = SM_ACTIVE;
  size_t numOfActiveBarrels = 0;
  size_t numberOfLevels = 10; // should be read from data
  size_t levelRound = 0;
  aldo player;
  time_t lastTimeCheckSecond;
  bool bWaitForUserAcceptOnExit = true;

  // runtime information
  std::vector<platform> platforms;
  std::vector<ladder> ladders;
  std::vector<chest> chests;
  std::vector<barrelSource> barrelSources;
  std::vector<barrelSink> barrelSinks;
  std::vector<gem> gems;
  std::vector<logo> logos;
  std::vector<barrier> barriers;
  std::vector<fire> fires;
  std::vector<vanishingPlatform> vanishingPlatforms;

  std::vector<barrel> barrels;

} gameInstance;

void introScreenAndInitialSetup(struct game *ds);
void sceneSetup(struct game *ds);
void gameLoop(struct game *ds);
void checkGameRulesAndProgressTime(struct game *ds);

int main(int argc, char *argv[]) {
  if (argc > 1 && strlen(argv[1]) == 1) {
    char numChar = *argv[1];
    if (numChar >= '1' && numChar <= '7') // check range 1-7
      g_numOfActiveBarrels = numChar & 0x0F;
  }
  introScreenAndInitialSetup(&gameInstance);
  do // the game loop
  {
    sceneSetup(&gameInstance);
    gameLoop(&gameInstance);
    checkGameRulesAndProgressTime(&gameInstance);
  } while (!gameInstance.bGameOver);
  if (gameInstance.bWaitForUserAcceptOnExit) {
    drawGraphic(gameInstance.allGone);
    int16_t aCounter = gameInstance.bWaitForUserAcceptOnExit;
    sleep(100);
  }
  if (gameInstance.bWaitForUserAcceptOnExit)
    getchar();
  return 0;
}

void introScreenAndInitialSetup(
    struct game *ds) // draws graphic intro screen, swaps buffer, draws text
                     // intro screen and then swaps buffer again
{
  drawGraphic(0x57a0, es); // intro screen graphic - aldo's head
  drawGraphic(0x8da0, es); // intro screen graphic - chest
  drawGraphic(0xc720, es); // intro screen graphic - aldos adventure part 1
  drawGraphic(0xcd1f, es); // intro screen graphic - aldos adventure part 2
  drawGraphic(0xd02d,
              es); // intro screen graphic - produced by dave and ben ibach
  int c = getchar();
  if (c != EOF) {
    // second intro screen when other key than arrow keys are pressed
    msdos_display_string(&ds->b3720); // " \r\n"
    msdos_display_string(
        &ds->b3724); // "  Object:   Get to the treasure chest.\r\n"
    msdos_display_string(&ds->b374D); // " \r\n"
    msdos_display_string(
        &ds->b3751); // "  Scoring:  When you get to the treasure chest before
                     // time expires,\r\n"
    msdos_display_string(&ds->b3797); // "            the remaining time is
                                      // added to your score.  Picking up\r\n"
    msdos_display_string(&ds->b37DC); // "            prizes along the way adds
                                      // to your remaining time.\r\n"
    msdos_display_string(&ds->b381C); // " \r\n"
    msdos_display_string(&ds->b3820); // "  Controls: Run and climb by using the
                                      // cursor control keys.\r\n"
    msdos_display_string(&ds->b385E); // "            Jump with the space bar.
                                      // Note that you can jump\r\n"
    msdos_display_string(&ds->b389D); // "            onto a higher level by
                                      // releasing the cursor key\r\n"
    msdos_display_string(&ds->b38DB); // "            to land.  ESC takes you
                                      // out of the game immediately.\r\n"
    msdos_display_string(&ds->b391E); // " \r\n"
    msdos_display_string(&ds->b3922); // "  Problem:  SLOW MOTION.  If things
                                      // suddenly seem to go into slow\r\n"
    msdos_display_string(&ds->b3966); // "            motion, your processor
                                      // isn't fast enough to update\r\n"
    msdos_display_string(&ds->b39A7); // "            all eight barrels during
                                      // vertical retrace.  Try\r\n"
    msdos_display_string(
        &ds->b39E5); // "            invoking the game like this:\r\n"
    msdos_display_string(&ds->b3A10); // "                >aldo 6\r\n"
    msdos_display_string(&ds->b3A2A); // "            to limit the number of
                                      // barrels to 6 (minimum is 4).\r\n"
    msdos_display_string(&ds->b3A6C); // " \r\n"
    setVideoPalette(0x07, 0x00);
    ds->b1 = 150;
  }
  getchar();
}

// struct levelData {
// std::vector<platform>          platforms;
// std::vector<ladder>            ladders;
// std::vector<chest>             chests;
// std::vector<barrelSource>      barrelSources;
// std::vector<barrelSink>        barrelSinks;
// std::vector<gem>               gems;
// std::vector<logo>              logos;
// std::vector<barrier>           barriers;
// std::vector<fire>              fires;
// std::vector<vanishingPlatform> vanishingPlatforms;
// position                       aldoPos;
// };

void read_levelData(FILE *binary, long levelDataOffset) {
  size_t numOfLevels = 10;
  size_t *levelPtr[numOfLevels] = malloc(numOfLevels * sizeof(size_t));
  levels.resize(numOfLevels);
  fseek(binary, levelDataOffset, SEEK_SET);
  for (size_t i = 0; i < numOfLevels; ++i)
    fread(levelPtr[i], 1, 2, binary);
  for (size_t l = 0; l < numOfLevels; ++l) {
    auto &lvl = levels[l];
    fseek(binary, levelPtr[l], SEEK_SET);
    size_t numOfElements;
    // platforms
    fread(numOfElements, 1, 1, 1, binary);
    for (size_t i = 0; i < numOfElements; ++i) {
      platform p;
      fread(p.numOfSegments, 1, 1, binary);
      fread(p.pos.x, 1, 2, binary);
      fread(p.pos.y, 1, 2, binary);
      lvl.platforms.emplace_back(p);
    }
    // ladders
    fread(numOfElements, 1, 1, binary);
    for (size_t i = 0; i < numOfElements; ++i) {
      ladder ld;
      fread(ld.numOfStruts, 1, 1, binary);
      fread(ld.pos.x, 1, 2, binary);
      fread(ld.pos.y, 1, 2, binary);
      lvl.ladders.emplace_back(ld);
    }
    // chests
    fread(numOfElements, 1, 1, binary);
    for (size_t i = 0; i < numOfElements; ++i) {
      chest c;
      fread(c.pos.x, 1, 2, binary);
      fread(c.pos.y, 1, 2, binary);
      lvl.chests.emplace_back(c);
    }
    // barrel sources
    fread(numOfElements, 1, 1, binary);
    for (size_t i = 0; i < numOfElements; ++i) {
      barrelSource bsrc;
      fread(bsrc.pos.x, 1, 2, binary);
      fread(bsrc.pos.y, 1, 2, binary);
      lvl.barrelSources.emplace_back(bsrc);
    }
    // barrel sinks
    fread(numOfElements, 1, 1, binary);
    for (size_t i = 0; i < numOfElements; ++i) {
      barrelSink bsnk;
      fread(bsnk.pos.x, 1, 2, binary);
      fread(bsnk.pos.y, 1, 2, binary);
      lvl.barrelSinks.emplace_back(bsnk);
    }
    // gems
    fread(numOfElements, 1, 1, binary);
    for (size_t i = 0; i < numOfElements; ++i) {
      gem g;
      fread(g.pos.x, 1, 2, binary);
      fread(g.pos.y, 1, 2, binary);
      lvl.gems.emplace_back(g);
    }
    // logos
    fread(numOfElements, 1, 1, binary);
    for (size_t i = 0; i < numOfElements; ++i) {
      logo lg;
      size_t *graphicAddr;
      fread(graphicAddr, 2, binary);
      lg.graphic = read_graphic(graphicAddr); // extract position
      lvl.logos.emplace_back(lg);
    }
    // barriers
    fread(numOfElements, 1, 1, binary);
    for (size_t i = 0; i < numOfElements; ++i) {
      barrier b;
      fread(b.pos.x, 1, 2, binary);
      fread(b.pos.y, 1, 2, binary);
      lvl.barriers.emplace_back(b);
    }
    // fires
    fread(numOfElements, 1, 1, binary);
    for (size_t i = 0; i < numOfElements; ++i) {
      fire f;
      fread(f.numOfSegments, 1, 1, binary);
      fread(f.pos.x, 1, 2, binary);
      fread(f.pos.y, 1, 2, binary);
      lvl.fires.emplace_back(f);
    }
    // vanishing platforms
    fread(numOfElements, 1, 1, binary);
    for (size_t i = 0; i < numOfElements; ++i) {
      vanishingPlatform vp;
      fread(vp.width, 1, 1, binary);
      fread(vp.pos.x, 1, 2, binary);
      fread(vp.pos.y, 1, 2, binary);
      lvl.vanishingPlatforms.emplace_back(vp);
    }
    // aldo start pos
    fread(lvl.aldoPos.x, 1, 2, binary);
    fread(lvl.aldoPos.y, 1, 2, binary);
  }
}

void sceneSetup(struct game *ds) {
  byte al_31 =
      ds->b1 -
      ds->b2; // 96-3=93 on start, of couse differnt on every other call - b2 is
              // probably maximum time of this level ... 99 is the limit anyway
  ds->b1 = al_31;
  ds->b0 = al_31;
  setVideoPalette(0x07, 0x00);
  if (ds->currentLevel + 1 == numberOfLevels) {
    levelRound++;
    if (ds->levelRound == 1)
      ; // non-visible bug in original code according to disassembly, where this
        // setVideoPalette call is done in every new round
    setVideoPalette(0x00, 0x07);
  }
  ds->currentLevel++;
  struct gameData ld = read_levelData(data);
  if (ld.levels.size() < ds->currentLevel)
    exit(1); // error
  size_t currentLevel = ld.levels.size() % ds->currentLevel;
  struct levelData *lvl = ld.levels[currentLevel];
  for (const auto &p : lvl->platforms) {
    ds->platforms.emplace_back(p);
    for (size_t i = 0; i < p.numOfSegments; ++i)
      drawRectangle(p.pos + position(0, i * 40), &gameGraphics::platform);
  }
  for (const auto &l : lvl->ladders) {
    ds->ladders.emplace_back(l);
    ladders.back().dim.x = l.numOfStruts * 12 + 3;
    for (size_t i = 0; i < l.numOfStruts; ++i)
      drawRectangle(l.pos + position(i * 12), &gameGraphics::ladder);
  }
  for (const auto &c : lvl->chests) {
    ds->chests.emplace_back(c);
    drawRectangle(c.pos, &gameGraphics::barrelSource);
  }
  for (const auto &s : lvl->barrelSources) {
    ds->barrelSources.emplace_back(s);
    drawRectangle(s.pos, &gameGraphics::barrelSource);
  }
  for (const auto &s : lvl->barrelSinks) {
    ds->barrelSinks.emplace_back(s);
    drawRectangle(s.pos, &gameGraphics::barrelSinks);
  }
  for (const auto &c : lvl->gems) {
    ds->gems.emplace_back(c);
    size_t type = rand() % 4; // FIXME: rng
    void *gem = gameGraphics::gem0;
    if (type == 1)
      gem = gameGraphics::gem1;
    else if (type == 2)
      gem = gameGraphics::gem2;
    else if (type == 3)
      gem = gameGraphics::gem3;
    drawRectangle(c.pos, gem);
  }
  for (const auto &l : lvl->logos) {
    ds->logos.emplace_back(l);
    drawGraphic(l);
  }
  for (const auto &b : lvl->barriers) {
    ds->barriers.emplace_back(s);
    for (size_t i = 0; i < b.numOfSegments; ++i)
      drawRectangle(b.pos + i * 16, &gameGraphics::barrier);
  }
  for (const auto &f : lvl->fires) {
    ds->fires.emplace_back(s);
    ds->fires.back().dim.y = f.numOfSegments * 32;
    for (size_t i = 0; i < f.numOfSegments; ++i)
      drawRectangle(f.pos, &gameGraphics::fire);
  }
  for (const auto &v : lvl->vanishingPlatforms) {
    ds->vanishingPlatforms.emplace_back(v);
    ds->vanishingPlatforms.back().dim.y = v.numOfSegments;
    for (size_t i = 0; i < v.numOfSegments; ++i)
      drawPixel(v.pos + position(0, i));
    for (size_t i = 0; i < v.numOfSegments; ++i)
      drawPixel(v.pos + position(0, i) + position(0, 1));
  }
  ds->aldo.pos = lvl->aldoStartPos;
  ds->aldo.state.isSolidGround = true;
  ds->scoreString = std::toString(ds->time) + std::string(" ");
  if (ds->score < 10)
    ds->scoreString += std::string("  ");
  else if (ds->score < 100)
    ds->scoreString += std::string(" ");
  ds->scoreString += std::toString(ds->score)
      drawString(ds->timeString, 1, 1); // FIXME: not screen size aware
  drawString(ds->scoreString, 1, 25);   // FIXME: not screen size aware
  size_t yPos = 100;                    // FIXME: not screen size aware
  for (size_t i = 0; i < ds->lifesLeft; ++i) {
    drawRectangle(psoition(1, yPos), &gameGraphics::aldoStatic);
    yPos += 24;
  }
}

void gameLoop(struct game *ds) {
  do {
    ds->tickTock = !ds->tickTock;
    if (ds->tickTock) // barrel movement in half the loops
    {
      if (ds->barrelSpawnMode == SM_DELAYING) {
        ds->spawnDelay--;
        if (ds->spawnDelay == 0)
          ds->barrelSpawnMode == SM_ACTIVE;
        goto barrelSpawnHandled;
      } else if (ds->barrelSpawnMode == SM_ACTIVE) {
        spawnBarrel(ds);
        if (ds->numOfActiveBarrels == 0)
          goto barrelSpawnHandled;
      }
      for (size_t i = 0; i < barrels.size();) {
        auto &b = barrels[i];
        if (b.state & BS_GROUND_BIT) {
          if (!isOnLadder(b) && ds->currentTime & 0xC /* */)
            b.state = BS_GROUND; // what about after spawning?
          else {
            uint8_t rp = readPixel(b.pos + position(9, BARREL_HEIGHT)) & 0x3;
            if (rp != 1 ||
                rp != 3) // 2 seems to be the layer of solids probably
            {
              uint8_t rp2 == readPixel(b.pos + position(11, BARREL_HEIGHT)) &
                  0x3;
              if (rp2 == 1 || rp2 == 3)
                goto moveOn;
              uint8_t rp3 == readPixel(b.pos + position(13, BARREL_HEIGHT)) &
                  0x3;
              if (rp3 == 1 || rp3 == 3)
                goto moveOn;
              b.state = BS_FALLING; // not sure of 0x2 is falling
            } else {
              if (b.state & BS_DIR_MASK) // right
              {
                if (readPixel(b.pos + position(0, 8)) == 1 ||
                    readPixel(b.pos + position(-1, 8)) == 1 ||
                    b.state == BS_GROUND_LEFT) {
                  b.pos.x--;
                }
              } else {
                if (readPixel(b.pos + position(14, 8)) == 1 ||
                    readPixel(b.pos + position(15, 8)) == 1 ||
                    b.state == BS_GROUND_RIGHT) {
                  b.pos.x++;
                }
              }
            }
          }
        } else if (b.state & BS_GROUND_LEFT) {
          uint8_t rp = readPixel(b.pos + position(9, BARREL_HEIGHT)) & 0x3;
          if (rp != 0x1 || rp != 0x3) {
            uint8_t rp2 = readPixel(b.pos + position(11, BARREL_HEIGHT)) & 0x3;
            uint8_t rp3 = readPixel(b.pos + position(13, BARREL_HEIGHT)) & 0x3;
            if (!(rp2 == 0x1 || rp2 == 0x3) && !(rp2 == 0x1 || rp2 == 0x3))
              b.pos.x++;
          } else {
            size_t r = rand() & size_t;
            if (r & 0x1)
              b.state = BS_DIR_LEFT;
            else
              b.state = BS_DIR_RIGHT;
          }
        } else {
          b.pos.x++;
          if (!isOnLadder(b)) {
            b.pos.x--;
            if (readPixel(b.pos + position(11, 11)) != 0x1)
              b.state == BS_WHATEVER;
            else {
              size_t r = rand() & size_t;
              if (r & 0x1)
                b.state = BS_DIR_LEFT;
              else
                b.state = BS_DIR_RIGHT;
            }
          }
        }
        bool isFinished = false;
        for (const auto &s : ds->barrelSinks) {
          if (isOutsideSink(b)) {
            b.pos.x -= 0xA;
            b.pos.y -= 0xC;
            clearBarrel(b.pos);
            ds->numOfActiveBarrels--;
            if (ds->numOfActiveBarrels == 0) {
              ds->barrelSpawnMode = SM_DELAYING;
              ds->barrelSpawnDelay = 100;
              barrels.erase[i];
              isFinished = true;
              break;
            }
          }
        }
        if (!isFinished)
          ++i;
      }
      // skip the sync wait from original
    }
    time_t timeSinceEpoch = time(nullptr);
    if (timeSinceEpoch != ds->lastTimeCheckSecond) // time
    {
      size_t time = ds->time;
      ds->time--;
      if (time == 1) // time is up
      {
        ds->bRoundEnd = true;
        ds->currLevel--;
        ds->lifesLeft--;
      }
      drawString(ds->timeString, 1, 1);
    }
    ds->cycleCounter++;
    // aldo movement
    auto &aldo = ds->player;
    if (aldo.moveState & MS_SOLID) {
      movementSolid(ds);
      animRun(ds);
    } else if (aldo.moveState & MS_JUMP) {
      movementJump(ds);
      animJump(ds);
    } else if (aldo.moveState & MS_FALL) {
      movementInAir(ds) if (ds->fallHeight <= 3) animJump(ds);
      else animFall();
    } else if (aldo.moveState & MS_LADDER) {
      movementLadder(ds);
      animLadder(ds);
    }

    if (!(aldo.moveState &
          (MS_ORIENTATION_RIGHT && MS_LADDERDOWN))) // sliding of a ledge
    {
      if (readPixel(aldo.pos + position(18, ALDO_TORSO_HEIGHT)) & 0x3 != 1 &&
          readPixel(aldo.pos + position(19, ALDO_TORSO_HEIGHT)) & 0x3 != 1) {
        if (readPixel(aldo.pos + position(-2, ALDO_TORSO_HEIGHT)) & 0x3 != 1) {
          if (readPixel(aldo.pos + position(-3, ALDO_TORSO_HEIGHT)) & 0x3 != 1)
            aldo.pos.x -= 2;
          else
            aldo.pos.x += 2;
        }
      } else
        aldo.pos.x -= 2;
    }
    // moved bound check to always be run, as there can be situations, like in
    // aldo3 when spawned at the border, you can walk off the platform and break
    // the game by falling through the floor and with a buffer overflow land on
    // the top platform unable to interact with objects, so basically half-dead
    // until time is up
    ds->aldo.pos.x = std::max(0, std::min(ds->screenSizeX, ds->aldo.pos.x));
    ds->aldo.pos.y = std::max(0, std::min(ds->screenSizeX, ds->aldo.pos.y));

    animAldo();
    animBarrels();
    collisionCheckGems(ds);
    if (collisionCheckChests(ds))
      ds->bRoundEnd = true;
    if (ds->inputState.keyEscape) {
      ds->bWaitForUserAcceptOnExit = false;
      ds->bRoundEnd = true;
      ds->bGameOver = true;
    }
    if (!collisionCheckBarrels(ds)) {
      ds->bRoundEnd = true;
      ds->currLevel--;
      ds->lifesLeft--;
    }
    if (!collisionCheckFire(ds)) {
      ds->bRoundEnd = true;
      ds->currLevel--;
      ds->lifesLeft--;
      ds->time = 0;
    }
  } while (ds->bRoundEnd == false)
}

void movementWalk(ds) {
  auto &aldo = ds->aldo;
  if (ds->inputState.keyJump == false) {
    uint8_t rp = readPixel(aldo.pos + position(15, 30)) & 0x3;
    if (rp == 3)
      animUpdateLeftRight(ds);
    else if (rp == 0 && readPixel(aldo.pos + position(13, 30)) & 0x3 &&
             readPixel(aldo.pos + position(17, 30) & 0x3)) {
      aldo.state = MS_FALL;
      return;
    }
    if (ds->inputState.keyUp) {
      aldo.pos.y -= 2;
      bool bIsOnLadder = isOnLadderAldo(ds);
      aldo.pos.y += 2;
      if (!bIsOnLadder) {
        aldo.state = MS_MS_LADDER | MS_LADDER2;
        aldo.pos.y -= 2;
        return;
      }
    }
    if (ds->inputState.keyDown) {
      aldo.pos.y += 2;
      bool bIsOnLadder = isOnLadderAldo(ds);
      aldo.pos.y -= 2;
      if (!bIsOnLadder) {
        aldo.state =
            MS_LADDER2 | MS_LADDERDOWN; // FIXME: naming of states seems wrong
        aldo.pos.y += 2;
        return;
      }
    }
    if (ds->inputState.keyRight) {
      aldo.pos.x += 2;
      aldo.state = MS_ORIENTATION_RIGHT | MS_SOLID;
    } else if (ds->inputState.keyLeft) {
      aldo.pos.x -= 2;
      aldo.state = MS_LEFT | MS_SOLID;
    }
  } else // jump input
  {
    ds->fallHeight = 0xFF;
    if (ds->inputState.keyRight == false)
      aldo.state = MS_JUMP | MS_LEFT;
    else
      aldo.state = MS_JUMP | MS_ORIENTATION_RIGHT;
  }
}

void movementJump(struct game *ds) {
  auto &aldo = ds->aldo;
  if (ds->inputState.keyRight) {
    aldo.state = MS_JUMP | MS_ORIENTATION_RIGHT;
  } else if (ds->inputState.keyLeft) {
    aldo.state = MS_JUMP | MS_LEFT;
  } else {
    if (!isOnLadderAldo(ds) && ds->fallHeight > 0xF) {
      aldo.state ^= MS_JUMP;
      aldo.state |= MS_FALL;
      return;
    }
    aldo.state = MS_JUMP;
  }
  int fh = ds->fallHeight;
  if (fh != 30) {
    ds->fallHeight++;
    int ladderHeight =
        ds->ladders[fallHeight + 1 << 1]; // FIXME: whats this supposed to do?
    if (ladderHeight) {
      if (ladderHeight < 0) {
        int resultHeight = -ladderHeight;
        do {
          if (readPixel(
                  aldo.pos +
                  position(15, 1 + resultHeight))) // probably wrong offset
          {
            ds->fallHeight = 0x1F - ds->fallHeight;
            break;
          }
          resultHeight++;
        } while (resultHeight)
      } else if (aldo.state & (MS_ORIENTATION_RIGHT | MS_LEFT)) {
        int resultHeight = ladderHeight;
        do {
          if (readPixel(aldo.pos + position(15, 1 + resultHeight)) &
              0x3) // probably wrong offset
          {
            ds->fallHeight = 0x1F - ds->fallHeight;
            goto fallingDown;
          }
          resultHeight--;
        } while (resultHeight)
      }
    }
    aldo.pos.y += ladderHeight;
  }
}

void movementInAir(struct game *ds) {
  auto &aldo = ds->aldo;
  ds->fallHeight++;
  if (readPixel(aldo.pos + position(14, 30)) & 0x3 ||
      readPixel(aldo.pos + position(16, 30)) & 0x3 ||
      readPixel(aldo.pos + position(18, 30)) & 0x3) {
    ds->fallHeight = 0;
    if (ds->inputState.keyRight == false)
      aldo.state = MS_SOLID | MS_LEFT;
    else
      aldo.state = MS_SOLID | MS_ORIENTATION_RIGHT;
  } else {
    aldo.pos.y += 2;
  }
}

void movementLadder(struct game *ds) {
  auto &aldo = ds->aldo;
  if (ds->inputState.keyUp) {
    if (!isOnLadderAldo(ds)) {
      aldo.pos.y -= 2;
      aldo.state = MS_LADDER | MS_LADDER2;
      return;
    }
  } else if (ds->inputState.keyDown) {
    if (!isOnLadderAldo(ds)) {
      aldo.pos.y += 2;
      aldo.state = MS_LADDERDOWN | MS_LADDER2;
      return;
    }
    aldo.pos.y -= 2;
  }
  aldo.state = MS_SOLID;
}

bool collisionCheckBarrels(struct game *ds) {
  ds->bHasBarrelCollision = false;
  const auto &apos = ds->aldo.pos;
  for (const auto &b : ds->barrels) {
    if ((apos.y + 4 <= b.pos.y + b.dim.y + b.off.y &&
         apos.y + 27 >= b.pos.y + b.off.y) &&
        (apos.x + 14 <= b.pos.x + b.dim.x + b.off.y &&
         apos.x + 24 >= b.pos.x + b.off.x)) {
      ds->bHasBarrelCollision = true;
      return true;
    }
  }
  retrun false;
}

bool collisionCheckChest(struct game *ds) {
  ds->bHasChestCollsion = false;
  const auto &apos = ds->aldo.pos;
  for (const auto &c : ds->chests) {
    if ((apos.y + 4 <= c.pos.y + c.dim.y + c.off.y &&
         apos.y + 27 >= c.pos.y + c.off.y) &&
        (apos.x + 14 <= c.pos.x + c.dim.x + c.off.y &&
         apos.x + 24 >= c.pos.x + c.off.x)) {
      ds->bHasChestCollsion = true;
      return true;
    }
  }
  retrun false;
}

bool collisionCheckGems(struct game *ds) {
  ds->bHasGemCollision = false;
  const auto &apos = ds->aldo.pos;
  for (size_t i = 0; i < ds->gems.size();) {
    const auto &g = ds->gems[i];
    if ((apos.y + 16 <= g.pos.y + g.dim.y &&
         apos.y + 16 >= g.pos.y + g.off.y) &&
        (apos.x + 16 <= g.pos.x + g.dim.x &&
         apos.x + 16 >= g.pos.x + g.off.x)) {
      ds->bHasGemCollision = true;
      ds->gems.erase(i);
      return;
    }
    ++i;
  }
  retrun false;
}

bool collisionCheckFire(struct game *ds) {
  ds->bHasFireCollision = false;
  const auto &apos = ds->aldo.pos;
  for (const auto &f = ds->fires) {
    if ((apos.y + 26 <= f.pos.y + g.dim.y &&
         apos.y + 26 >= g.pos.y + g.off.y) &&
        (apos.x + 16 <= f.pos.x + g.dim.x &&
         apos.x + 16 >= g.pos.x + g.off.x)) {
      ds->bHasFireCollision = true;
      return;
    }
    ++i;
  }
  retrun false;
}

void spawnBarrel(struct game *ds) {
  if (ds->barrels.size() != 8) {
    time_t currTime = time(nullptr);
    if (currTime == ds->time)
      return;
    if (ds->cycleCounter & 0x1)
      return;
    BarrelSource *from = &ds->barrelSources[0];
    if (ds->barrelSources.size() != 1 && ds->time & 0x2) {
      from = &ds->barrelSources[1];
      if (ds->barrelSources.size() != 2 && ds->cycleCounter & 0x2)
        from = &ds->barrelSources[2]; // FIXME: what about more than three in
                                      // other aldo versions?
    }
    Barrel b;
    b.pos = from->pos;
    ds->barrels.emplace_back(b);
  }
}

int32_t mapPaletteToRgbColor(uint8_t paletteIdx) {
  /* src: http://www.techhelpmanual.com/89-video_memory_layouts.html
   0H black     8H gray
   1H blue      9H bright blue
   2H green     aH bright green
   3H cyan      bH bright cyan
   4H red       cH bright red
   5H magenta   dH bright magenta
   6H brown     eH yellow
   7H white     fH bright white
  #000000 // black
  #000080 // blue
  #008000 // green
  #008080 // cyan
  #800000 // red
  #800080 // magenta
  #808000 // brown
  #808080 // light gray / white
  #c0c0c0 // bright gray
  #0000ff // bright blue
  #00ff00 // bright green
  #00ffff // bright cyan
  #ff0000 // bright red
  #ff00ff // bright magenta
  #ffff00 // bright yellow
  #ffffff // bright white
  */
  switch (paletteIdx) {
  case 0:
    return 0x00000000; // black
  case 1:
    return 0x00000080; // blue
  case 2:
    return 0x00008000; // green
  case 3:
    return 0x00008080; // cyan
  case 4:
    return 0x00800000; // red
  case 5:
    return 0x00800080; // magenta
  case 6:
    return 0x00808000; // brown
  case 7:
    return 0x00808080; // light gray / white
  case 8:
    return 0x00c0c0c0; // bright gray
  case 9:
    return 0x000000ff; // bright blue
  case 10:
    return 0x0000ff00; // bright green
  case 11:
    return 0x0000ffff; // bright cyan
  case 12:
    return 0x00ff0000; // bright red
  case 13:
    return 0x00ff00ff; // bright magenta
  case 14:
    return 0x00ffff00; // bright yellow
  case 15:
    return 0x00ffffff; // bright white
  default:
    return 0xffffffff;
  }
}

inline png_bytep readImage(int offsetIntoBinary, file *image) {
  int xpos = 0, ypos = 0;
  fread(&xpos, 1, 2, image);
  fread(&ypos, 1, 2, image);
  readGraphic(xpos, ypos, offsetIntoBinary, image);
}

inline png_bytep readGraphic(file *image) {
  int heightin = 0, widthin = 0, xin = 0, yin = 0, clrs = 0, palette = 0;
  uint8_t eightPixels = 0; // packaging so every bit represents one pixel being
                           // either on or off for this color channel
  fread(&heightin, 1, 2, image);
  fread(&widthin, 1, 2, image);
  fread(&clrs, 1, 1, image);
  int32_t *dst =
      malloc(sizeof(char) * widthin * heightin * 3); // rgba 32bit buffer
  png_bytep ret = dst;
  for (int c = 0; c < clrs; ++c) {
    fread(&palette, 1, 1, image);
    int32_t rgb_color = mapPaletteToRgbColor(palette);
    clrs[c] = rgb_color;
    for (int l = 0; l < heightin; ++l) {
      for (int p = 0; p < widthin; ++p) {
        fread(&eightPixels, 1, 1, image);
        for (size_t i = 0; i < 8; ++i) {
          bool isColored = (eightPixels >> i & 0x1) != 0;
          dst[widthin * heightin + i] =
              isColored
                  ? rgb_color
                  : 0x00; // not sure if correct, but with this approach later
                          // color-values overwrite existing colors for a pixel
        }
      }
    }
  }
  return ret;
}
