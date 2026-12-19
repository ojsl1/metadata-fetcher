#ifndef GL_RENDERER_H
#define GL_RENDERER_H

#include "main.h" // sdl
#include "render.h" // base ren

class GLRenderer : public IRenderer {
public:
  GLRenderer() : glContext(nullptr) {}

  bool initGL();

  void init(int window_width, int window_height) override;

  void SwapBuffers(AppContext &ctx);
  void Update() override;
  void Clear() override;

  void Draw(const SurfaceSprite &sprite, const AppContext &ctx) override;
  void DrawScaled(const SurfaceSprite &sprite, const AppContext &ctx) override;

  void Shutdown(AppContext &ctx) override;

  void DrawText(const AppContext &app, int x, int y, const std::string &message) const override;
  void DrawText(const AppContext &app, int x, int y, const std::string &message, SDL_Color color) const override;
  void DrawText(const AppContext &app, int x, int y, const std::string &message, SDL_Rect dstRect, SDL_Color color) const override;
  bool LoadFont(const char *filePath, int fontSize) override;

  void setColors(AppContext &ctx) override;

private:
  SDL_GLContext glContext;
};

#endif //GL_RENDERER_H
