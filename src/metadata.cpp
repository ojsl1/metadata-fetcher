#include "../include/metadata.h"
#include "../include/menu.h"
#include "../include/util.h"
#include "../include/gl_render.h"

Mix_Chunk *gBell;
Mix_Music *gBgm;

//Time tracking
Uint32 gLastFpsTime = 0; //fps measurement timing
Uint32 gLastDeltaTime = 0; //simulation timing
Uint32 gFrameCount = 0;

void printProgramLog(GLuint){ }
void printShaderLog(GLuint){ }

// edge padding 10px
// inner padding 5px
// buttons 60x40
// button_wide 125x40
// infoframe 200x295
// window size see main() 320x480

/* @brief Sprite interactions/collisions (AppState-specific)
 * @todo: make mouse sprite use the switch too
 * @todo: move these into Sprite constructors as bools,
 * may need to abstract DetectCollisions(x,y,z) more
 * or, make it so the collision-pairs are also defined
 * on construction
 */
void Metadata::UpdateCollisions(){
  // Update mouse position
  world_.mouse.GetXY();

  // Update sprite<->mouse collisions
  switch (context_.mode) {
    case AppState::MAIN_MENU:
      world_.spriteMute.DetectCollisions(world_.mouse);
      world_.spritePause.DetectCollisions(world_.mouse);
      world_.spriteTests.DetectCollisions(world_.mouse);
      world_.spriteExit.DetectCollisions(world_.mouse);
      break;
    case AppState::MINIGAME:
      //player2.DetectCollisions(player, enemy);
      break;
    case AppState::EXIT:
      break;
    default: throw std::invalid_argument("Undefined AppState from DetectCollisions()");
  }
}

void Metadata::ListenGlobalKeys(const SDL_Event &e)
{
  //Reacquire window surface if it for some reason becomes invalid
  if (e.type == SDL_WINDOWEVENT && e.window.event == SDL_WINDOWEVENT_RESIZED) {
    context_.screen = SDL_GetWindowSurface(context_.win.get());
    if (!context_.screen) {
      std::cerr << "SDL_GetWindowSurface failed during resize: "
          << SDL_GetError() << std::endl;
    }
  }

  // X
  if (e.type == SDL_QUIT) {
    context_.mode = AppState::EXIT;
    return;
  }

  if (e.type == SDL_KEYUP) {
    // Ctrl+q
    if (e.key.keysym.sym == SDLK_q && e.key.keysym.mod & KMOD_CTRL) {
      context_.mode = AppState::EXIT;
      return;
    }
    // Esc
    if (e.key.keysym.sym == SDLK_ESCAPE) {
      context_.mode = AppState::EXIT;
      return;
    }
    // m
    if (e.key.keysym.sym == SDLK_m) {
      Mix_VolumeMusic(0);
      //TODO: Set mainmenu MUTE sprite to UNMUTE
      std::cerr << "Mixer muted via m." << std::endl;
    }
  }

  switch (context_.mode)
  {
    case AppState::MAIN_MENU:
        ListenMainMenuEvents(e);
        break;
    case AppState::MINIGAME:
    case AppState::EXIT:
        break;
    default: throw std::invalid_argument("Undefined appstate from ListenGlobalKeys()!");
  }
}

void Metadata::ListenGameKeys()
{
  // Player movement and continuous controls
  // TODO playAnimation shouldn't be called when player is racer
  const Uint8* keys = SDL_GetKeyboardState(nullptr);

  if (keys[SDL_SCANCODE_W]) world_.player.move(0, -1);
  if (keys[SDL_SCANCODE_S]) world_.player.move(0, 1);
  if (keys[SDL_SCANCODE_A]) { world_.player.move(-2, 0); world_.player.playAnimation(AnimationState::MOVE_BACK, 10); }
  if (keys[SDL_SCANCODE_D]) { world_.player.move(2, 0); world_.player.playAnimation(AnimationState::MOVE_FORWARD, 10); }
  if (keys[SDL_SCANCODE_Q]) /*{player.attack_up_b(?)};*/ world_.player.playAnimation(AnimationState::ATTACK_UP_B, 50);
  if (keys[SDL_SCANCODE_E]) /*{player.attack_b(?)};*/world_.player.playAnimation(AnimationState::ATTACK_B, 50);
  if (keys[SDL_SCANCODE_1]) /*{player.cleanse_state(?)};*/world_.player.playAnimation(AnimationState::IDLE, 0);

  if (keys[SDL_SCANCODE_UP]) world_.player2.move(0, -1);
  if (keys[SDL_SCANCODE_DOWN]) world_.player2.move(0, 1);
  if (keys[SDL_SCANCODE_LEFT]) world_.player2.move(-2, 0);
  if (keys[SDL_SCANCODE_RIGHT]) world_.player2.move(2, 0);
}

void Metadata::setupSpriteCallbacks()
{
  world_.spriteMute.SetToggleCallback([](bool toggled){
      if(toggled){
        Mix_VolumeMusic(0);
        std::cout << "Mixer muted." << std::endl;
        // std::cout << "mouse clicked at xy pos: " << world_.mouse.point.x << "," << world_.mouse.point.y
        //           << " toggled was: " << spriteMute.toggled << std::endl;
        // std::cout << "got spriteMute wh bounds as: " << world.spriteMute.w << "," << world_.spriteMute.h << std::endl;
      } else {
        Mix_VolumeMusic(20);
        std::cout << "Mixer unmuted." << std::endl;
      }
  });

  world_.spritePause.SetToggleCallback([](bool toggled){
      if(toggled){
        Mix_PauseMusic();
        std::cout << "Mixer paused." << std::endl;
      } else {
        Mix_ResumeMusic();
        std::cout << "Mixer resumed." << std::endl;
      }
  });
}

void Metadata::ListenMainMenuEvents(const SDL_Event &e)
{
  switch(e.type)
  {
    case SDL_MOUSEBUTTONUP:
      switch (e.button.button) {
        case SDL_BUTTON_LEFT:
          if (world_.spriteExit.hasCollisions) {
            context_.mode = AppState::EXIT;
          } else if (world_.spriteMute.hasCollisions) {
            world_.spriteMute.Toggle();
          } else if (world_.spritePause.hasCollisions) {
            world_.spritePause.Toggle();
          } else if (world_.spriteTests.hasCollisions) {
            context_.mode = AppState::MINIGAME;
          }
          break;
        default: throw std::invalid_argument("Undefined SDL_MOUSEBUTTONUP event!");
      }
      break;

    case SDL_DROPFILE:{
      char* droppedfile = e.drop.file;
      if (droppedfile && droppedfile[0] != '\0') {
          std::cout << "File dropped: " << droppedfile << std::endl;
          PrintPNGInfo(droppedfile); SDL_Log("printpnginfo success");
          pngInfo = ExtractPNGInfo(droppedfile); SDL_Log("extractpnginfo success");
          SDL_free(droppedfile);
      }else{
          std::cerr << "Error: Dropped file was null or empty." << std::endl; }
      break;
    }
    default: break;
  }
}


/**
 * @brief Calculates the FPS at regular intervals.
 *
 * Computes the frame rate by counting the number of frames rendered
 * within a specified time window (100 ms).
 *
 * `ctx` is an alias (reference) to an existing AppContext object.
 * No copy is performed and changes apply to the original instance.
 *
 * @param lastFpsTime Reference to the last recorded time (in milliseconds).
 * @param frameCount Reference to the frame count within the interval.
 * @param ctx application context containing the fps,
 *
 * @comment The logic ensures that `lastFpsTime` is only updated when an FPS calculation occurs,
 * preventing constant resets and allowing a stable frame rate measurement.
 */
void Metadata::calc_framerate(Uint32 &lastFpsTime, Uint32 &frameCount, AppContext &ctx)
{
  Uint32 currentTime = SDL_GetTicks64();
  Uint32 elapsed = currentTime - lastFpsTime;

  if (elapsed >= 100) // every 100ms
  {
    ctx.fps = frameCount / (elapsed / 1000.0f);

    frameCount = 0; // reset framecounter for the next iteration
    lastFpsTime = currentTime; // update reference time
  }
}

/**
 * @brief cap framerate to FPSCAP
 *
 * Calculate the time taken for the current frame and if necessary introduce
 * a delay using SDL_Delay. SDL_Delay takes Uint32, not double,
 * this is what leads to the loss of precision i.e. 60.0->62.5fps
 *
 */
void Metadata::cap_framerate(double frameStart)
{
  double frameTime = SDL_GetTicks64() - frameStart;

  // 1000 / 60 = 16.666 ms per frame
  double target = 1000.0 / FPSCAP;

  // delay = 16.666 - (GetTicks - currentTime)
  double delay = target - frameTime;

  // 1000 / 16.666 = 60.0
  // 1000 / 16     = 62.5
  if (delay > 0)
  {
    SDL_Delay(delay);
  }
}

bool Metadata::initialize(int argc, char *argv[]) {
  std::cerr << "FPSCAP: " << FPSCAP << std::endl;
  ren_ = std::make_unique<SurfaceRenderer>();
  std::cout << "Defaulting to SDL surface hardware renderer" << std::endl;

  for (int i = 1; i < argc; i++){
    if (strcmp(argv[i], "--sdl-cpu") == 0) {
      ren_ = std::make_unique<SurfaceRenderer>();
      std::cout << "Using SDL surface hardware renderer" << std::endl;
      break;
    }
    if (strcmp(argv[i], "--opengl") == 0) {
      std::cout << "OpenGL is WIP;" << std::endl;
      ren_ = std::make_unique<GLRenderer>();
      break;
    }
  }

  std::cerr << "Initializing subsystems..." << std::endl;
  ren_->init(320,480);
  if (!context_.win) {
    std::cerr << "Renderer initialization failed: " << SDL_GetError() << std::endl;
    return false;
  }
  if (!context_.screen) {
    // SurfaceRenderer provides a window surface; OpenGL intentionally does not.
    if (dynamic_cast<SurfaceRenderer *>(ren_.get()) != nullptr) {
      std::cerr << "Renderer initialization failed: window surface is null: "
                << SDL_GetError() << std::endl;
      return false;
    }
  }
  ren_->setColors(context_);

  std::cerr << "Initializing mixer..." << std::endl;
  audio_.initMixer();

  std::cerr << "Initializing sprite callbacks..." << std::endl;
  setupSpriteCallbacks();

  std::cerr << "Loading media..." << std::endl;
  ren_->LoadFont("assets/arial.ttf", 24);

  std::cerr << "Setting up menus..." << std::endl;
  //Menu mainMenu(*ren_,world_.mouse,false);
  mainMenu_ = std::make_unique<Menu>(*ren_, world_.mouse, false);
  composer_ = SceneComposer{};

  audio_.playMusic();
  world_.spritePause.Toggle();
  SDL_ShowCursor(SDL_DISABLE);

  context_.mode = AppState::MAIN_MENU;

  return true;
}

void Metadata::run(){
  MainMenuAssets mainmenuAssets{
    &world_.spriteExit,
    &world_.spriteTests,
    &world_.spriteDrop,
    &world_.spriteMute,
    &world_.spritePause,
    &world_.spriteBorder,
    &world_.spriteFrame,
    &world_.spriteBg,
    &world_.player
  };

  MinigameAssets minigameAssets{
    &world_.spritePause,
    &world_.spritePlaceholder,
    &world_.player2
  };

  SDL_Event e;

  while (context_.mode != AppState::EXIT){
    //loopdyloop
      // -- Frame sequence --
      // In SDL-style double buffering the canonical frame sequence is:
      // 1. Handle input 2. Update gamestate (physics, collisions, etc.)
      // 3. Clear render target(s) 4. Draw everything 5. Present (swap buffers)
      // WARN: The order "UpdateCollisons->Clear->Update->Render" only shows the recently Cleared buffer.

      gFrameCount++;
      double currentTime = SDL_GetTicks64(); // current loop iteration time (ms)

      //Calculate deltatime i.e. tickrate for animations:
      //i.e. how long it took for last loop iter to reach this iter
      double deltaTime = ( currentTime - gLastDeltaTime) / 1000.0;

      gLastDeltaTime = currentTime;

      while (SDL_PollEvent(&e)){
          ListenGlobalKeys(e);
      }

      calc_framerate(gLastFpsTime,gFrameCount,context_);

      //Update gamestates
      switch(context_.mode)
      {
        case AppState::MAIN_MENU:
          UpdateCollisions();
          ListenGameKeys(); //use SDL_GetKeyBoardState
          world_.player.Update(deltaTime,"p1");
          //DEBUG RECT:
          //std::cout << "Racer pos: " << player2.srcRect.x << ", " << player2.srcRect.y << std::endl;
          break;

        case AppState::MINIGAME:
          UpdateCollisions();
          ListenGameKeys(); //use sdl_SDL_GetKeyBoardState
          world_.player2.Update(deltaTime,"p2");
          break;

        case AppState::EXIT:
          return;
          break;
        default: throw std::invalid_argument("Undefined appstate from loopdyloop gamestates!");
      }

      //Clear
      ren_->Clear();

      //Render
      switch(context_.mode)
      {
        case AppState::MAIN_MENU:
          composer_.composeMainMenu(world_.mouse,mainmenuAssets,*ren_);
          mainMenu_->setBackground(*mainmenuAssets.spriteBg);
          mainMenu_->setFrame(*mainmenuAssets.spriteFrame);
          mainMenu_->setVisible(false);
          mainMenu_->Render();
          break;

        case AppState::MINIGAME:
          composer_.composeMinigame(world_.mouse,minigameAssets,*ren_);
          break;

        case AppState::EXIT:
          std::cerr << "Skipped EXIT from earlier, this is a bug!" << std::endl;
          break;
        default: throw std::invalid_argument("Undefined appstate from loopdyloop render!");
      }

      //Present
      ren_->Update();

      cap_framerate(currentTime);
    }
}

void Metadata::shutdown(){
  audio_.Shutdown(audio_.bell, audio_.bgm);
  ren_->Shutdown(context_);
}
