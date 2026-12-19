#ifndef METADATA_H
#define METADATA_H

#include "character.h"
#include "input.h"
#include "main.h"
#include "menu.h"
#include "sprite.h"
#include "audio.h"

struct GameWorld{
  Mouse mouse;

  SurfaceSprite spritePlaceholder;
  SurfaceSprite spriteBg;
  SurfaceSprite spriteBorder;
  SurfaceSprite spriteFrame;
  SurfaceSprite spriteDrop;

  SurfaceSprite spritePause;
  SurfaceSprite spriteMute;
  SurfaceSprite spriteTests;
  SurfaceSprite spriteExit;

  Character player;
  Character player2;

  GameWorld()
    : mouse(24, 24, "assets/mouse.png"),

      spritePlaceholder("Placeholder", 0, 0, 1009, 697, "assets/race-placeholder.png", {0,0,1009,697}),
      spriteBg("Background", 0, 0, 320, 480, "assets/spritesheet.png", {0,280,480,320}),
      spriteBorder("Border", 0, 0, 320, 480, "assets/spritesheet.png", {480,280,480,320}),
      spriteFrame("Frame", 10, 10, 300, 410, "assets/spritesheet.png", {960,280,200,295}),
      spriteDrop("Drop", 120, 180, 80, 140, "assets/spritesheet.png", {0,80,120,198}),

      spritePause("Pause", 10, 430, 0, 0, "assets/spritesheet.png", {60,0,60,40}),
      spriteMute("Mute", 90, 430, 0, 0, "assets/spritesheet.png", {0,0,60,40}),
      spriteTests("Tests", 170, 430, 0, 0, "assets/spritesheet.png", {180,0,60,40}),
      spriteExit("Exit", 250, 430, 0, 0, "assets/spritesheet.png", {120,0,60,40}),

      player("Marisa", 0, 240, Character::loadAnimationConfig("Marisa", "assets/data-marisa-antinomy.json")),
      player2("Racer", 0, 240, Character::loadAnimationConfig("Racer", "assets/data-racer.json"))
  {}
};

class Metadata {
public:
  bool initialize(int argc, char* argv[]);
  void run();
  void shutdown();

private:
  // !!! HACK overwriting context with legacy handles & surfaces !!!
  // causes SurfaceRenderer and GL to initialize and render through shared mutated context!!!
  AppContext &context_ = gApp;
  // TODO WIP dont share handles, only init one context and renderer at a time!!!
  //AppContext context_;

  GameWorld world_;
  std::unique_ptr<IRenderer> ren_;

  std::unique_ptr<Menu> mainMenu_;
  SceneComposer composer_;

  Audio audio_;

  void UpdateCollisions();
  void ListenGlobalKeys(const SDL_Event &e);
  void ListenGameKeys();
  void setupSpriteCallbacks();
  void cap_framerate(double frameStart);
  void calc_framerate(Uint32 &lastFpsTime, Uint32 &frameCount, AppContext &ctx);
  void ListenMainMenuEvents(const SDL_Event &e);
};

#endif //METADATA_H
