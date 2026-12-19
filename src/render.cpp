#include "main.h" // sdl
#include "render.h"
#include "sprite.h"
#include "util.h"
#include <iostream>

void SurfaceRenderer::setColors(AppContext &ctx)
{
    ctx.pink = SDL_MapRGB(ctx.screen->format, 232, 111, 148);
    ctx.red = SDL_MapRGB(ctx.screen->format, 250, 0, 0);
    ctx.beige = SDL_MapRGB(ctx.screen->format, 255, 255, 115);
    ctx.blue = SDL_MapRGB(ctx.screen->format, 0, 0, 255);
    ctx.darkblue = SDL_MapRGB(ctx.screen->format, 111, 114, 120);
    ctx.darkgreen = SDL_MapRGB(ctx.screen->format, 100, 120, 100);
}

SurfaceRenderer::SurfaceRenderer()
  : font_(nullptr)
{
  //
}

SurfaceRenderer::~SurfaceRenderer()
{
  if(font_){
    TTF_CloseFont(font_);
    font_ = nullptr;
  }
}

void SurfaceRenderer::init( int window_width, int window_height )
{
  if (SDL_InitSubSystem(SDL_INIT_VIDEO) < 0){
    std::cerr << "Video init failed: " << SDL_GetError() << std::endl;
    return;
  }

  if (SDL_InitSubSystem(SDL_INIT_AUDIO) < 0){
    std::cerr << "Audio init failed proceeding without audio: " << SDL_GetError() << std::endl;
  }

  /*
  if (IMG_Init(IMG_INIT_PNG) != 0){
    std::cerr << "IMT_Init failed: " << IMG_GetError() << std::endl;
    return;
  }
  */

  if (TTF_Init() != 0){
    std::cerr << "TTF_Init failed: " << TTF_GetError() << std::endl;
    return;
  }

  gApp.win.reset(SDL_CreateWindow( "Metadata fetcher (SurfaceRenderer)",
                              SDL_WINDOWPOS_UNDEFINED,
                              SDL_WINDOWPOS_UNDEFINED,
                              window_width, window_height,
                              SDL_WINDOW_RESIZABLE
                              //SDL_WINDOW_FULLSCREEN_DESKTOP
  ));

  if ( gApp.win == nullptr ){
    std::cerr << "SDL_CreateWindow Error: " << SDL_GetError() << std::endl;
    SDL_Quit();
    return;
  }

  SDL_SetWindowBordered(gApp.win.get(), SDL_TRUE);

  gApp.screen = SDL_GetWindowSurface(gApp.win.get());
  if ( gApp.screen == nullptr ){
    std::cerr << "SDL_GetWindowSurface Error: " << SDL_GetError() << std::endl;
    gApp.win.reset();
    SDL_Quit();
    return;
  }
}

void SurfaceRenderer::Clear()
{
  if (gApp.screen) {
    SDL_FillRect(gApp.screen, nullptr, SDL_MapRGB(gApp.screen->format, 255, 50, 255));
  }else {
    std::cout << "gApp.screen invalid during Clear, unable to clear." << std::endl;
  }
}

void SurfaceRenderer::Draw(SDL_Surface *surface,
                            const SDL_Rect *srcRect,
                            const SDL_Rect &dstRect,
                            const AppContext &ctx)
{
  if (!surface || !ctx.screen) return;

  // SDL_BlitSurface mutates the destination rect, so use a local copy.
  SDL_Rect dstRectLocal = dstRect;
  SDL_BlitSurface(surface, srcRect, ctx.screen, &dstRectLocal);
}

void SurfaceRenderer::Draw(const SurfaceSprite &sprite, const AppContext &ctx)
{
  Draw(sprite.GetDrawSurface(), sprite.GetSourceRect(), sprite.dRectSprite, ctx);
}

void SurfaceRenderer::DrawScaled(const SurfaceSprite &sprite, const AppContext &ctx)
{
  SDL_Surface *currentSprite = sprite.GetDrawSurface();
  const SDL_Rect *srcRect = sprite.GetSourceRect();

  if (!currentSprite || !ctx.screen){
      //SDL_Log("Invalid input surface (draw surface or screen is null)\n");
      return;
  }

  #if DEBUG
  // Log and check draw surface bpp.
  SDL_Log("draw surface BitsPerPixel: %d\n", currentSprite->format->BitsPerPixel);
  if (currentSprite->format->BitsPerPixel != 32 &&
      currentSprite->format->BitsPerPixel != 16 &&
      currentSprite->format->BitsPerPixel != 8) {
      SDL_Log("Unsupported draw surface format: %d bpp\n", currentSprite->format->BitsPerPixel);
      return;
  }
  // Log draw surface pixel format details.
  SDL_Log("draw surface Pixel Format: Rmask: 0x%X, Gmask: 0x%X, Bmask: 0x%X, Amask: 0x%X\n",
          currentSprite->format->Rmask,
          currentSprite->format->Gmask,
          currentSprite->format->Bmask,
          currentSprite->format->Amask);
  #endif

  // Create a 32bpp scaled surface
  SDL_Surface *scaledSpriteLocal = SDL_CreateRGBSurface(
      currentSprite->flags,
      sprite.dRectSprite.w,
      sprite.dRectSprite.h,
      32,
      currentSprite->format->Rmask,
      currentSprite->format->Gmask,
      currentSprite->format->Bmask,
      currentSprite->format->Amask);

  if (!scaledSpriteLocal){
    SDL_Log("SDL_CreateRGBSurface failed: %s\n", SDL_GetError()); // e.g. "Unknown pixel format"
    return;
  }

  /**
   * @brief Create a local destination rectangle for custom scaling
   * @param Replace the fourth arg of SDL_BlitScaled with &scaleRect
   * @details If you want to scale only a portion of the rawSprite or
   * scale it to a specific region of the destination surface, e.g. if
   * scaleRect.w and scaleRect.h differ from scaledSprite.
   * @notes If the entire rawSprite is scaled to the exact dimensions of
   * scaledSpriteLocal, you don't need scaleRect. SDL_BlitScaled automatically matches
   * the size of the source surface to the destination surface if NULL is passed.
   */
   //SDL_Rect scaleRect = {0, 0, dRectSprite.w, dRectSprite.h}; // x,y,w,h

  // Scale the selected source onto scaledSpriteLocal.
  if (SDL_BlitScaled(currentSprite, srcRect, scaledSpriteLocal, nullptr) < 0){
      // NB: scaledSpriteLocal is 32bpp, the images have to also be 32bpp.
      SDL_Log("SDL_BlitScaled failed: %s\n", SDL_GetError()); // e.g. "Blit combination not supported"
      SDL_FreeSurface(scaledSpriteLocal);
      return;
  }

  // const SDL_Rect is not allowed, create local:
  SDL_Rect dstRect = sprite.dRectSprite;

  // Blit scaledSpriteLocal onto the screen.
  if (SDL_BlitSurface(scaledSpriteLocal, nullptr, ctx.screen, &dstRect) < 0){
      std::cout << "draw surface BitsPerPixel: " << currentSprite->format->BitsPerPixel << std::endl;
      std::cout << "scaledSprite BitsPerPixel: " << scaledSpriteLocal->format->BitsPerPixel << std::endl;
      SDL_Log("SDL_BlitSurface failed: %s\n", SDL_GetError());
  }

  // Free the local surface
  SDL_FreeSurface(scaledSpriteLocal);
}

// Overload #1 with default color
void SurfaceRenderer::DrawText(const AppContext &app,
                int x, int y,
                const std::string &message) const
{
  if (!font_) return;
  SDL_Color color = {0,0,0,255};
  SDL_Rect dstRect = {x,y,0,0};
  DrawText(app, x, y, message, dstRect, color);
}

// Overload #2 with custom color
void SurfaceRenderer::DrawText(const AppContext &app,
                int x, int y,
                const std::string &message,
                SDL_Color color) const
{
  if (!font_) return;
  SDL_Rect dstRect = {x,y,0,0};
  DrawText(app, x, y, message, dstRect, color);
}

// Overload #3 with bounding box and alignment
void SurfaceRenderer::DrawText(const AppContext &app,
                int x, int y,
                const std::string &message,
                SDL_Rect dstRect,
                SDL_Color color) const
{
  if(!font_) return;

  //Alternatively: for antialiased text use TTF_RenderText_Blended:
  //SDL_Surface *textSurface = TTF_RenderText_Blended(font_, message.c_str(), color_);

  SDL_Surface *textSurface = TTF_RenderText_Solid(font_, message.c_str(), color);
  if(!textSurface){
    std::cerr << "TTF_RenderText_Solid failed: " << TTF_GetError() << std::endl;
    return;
  }

  dstRect.x = x;
  dstRect.y = y;

  if (SDL_BlitSurface(textSurface, nullptr, app.screen, &dstRect) < 0){
    SDL_Log("SDL_BlitSurface failed: %s", SDL_GetError());
  }

  SDL_FreeSurface(textSurface);
}

bool SurfaceRenderer::LoadFont(const char *filePath, int fontSize){
  // Open the font style
  font_ = TTF_OpenFont(filePath, fontSize);
  if(!font_){
    SDL_Log("TTF_OpenFont failed '%s' : %s", filePath, TTF_GetError());
    return false;
  }
  return true;
}

void SurfaceRenderer::Update()
{
  SDL_UpdateWindowSurface(gApp.win.get());
}

void SurfaceRenderer::Shutdown(AppContext &ctx)
{
    //SDL_SetWindowPosition( gApp.windowHandle, gApp.window.x, gApp.window.y ); //enforce position
    //SDL_SetWindowSize( gApp.windowHandle, gApp.window.w, gApp.window.h ); //enforce size
    SDL_GetWindowPosition( ctx.win.get(), &ctx.window.x, &ctx.window.y );
    std::cout << "Exit Position: " << ctx.window.x << "," << ctx.window.y << std::endl;
    std::cout << "Exit Size: " << ctx.window.w << "," << ctx.window.h << " [FIXME: Doesnt update after resizing]" << std::endl;

    //Free fonts
    if(font_){
      TTF_CloseFont(font_);
      font_ = nullptr;
    }

    //Destroy window
    ctx.screen = nullptr;
    ctx.win.reset();

    //Quit subsystems TODO quitting subsystems completely WILL block renderer swapping
    TTF_Quit(); // NB. only SurfaceRenderer will use SDL_ttf so its safe to quit here
    IMG_Quit();
    SDL_Quit();

    std::cout << "Exit successfully" << std::endl;
}
