/*A lot of below code has been heavily borrowed from Lazy Foo' Productions (http://lazyfoo.net/)*/

#include "../include/main.h" // sdl
#include <GL/glew.h>
#include "../include/gl_render.h"

void GLRenderer::setColors(AppContext &ctx) {
  //
}

bool GLRenderer::initGL() {
  //Success flag
  bool success = true;

  //Generate program
  gApp.gProgramID = glCreateProgram();

  //Create Vertex shader
  GLuint vertexShader = glCreateShader( GL_VERTEX_SHADER );

  //Get Vertex source
  const GLchar *vertexShaderSource[] =
  {
    "#version 140\nin vec2 LVertexPos2D; void main() { gl_Position = vec4( LVertexPos2D.x, LVertexPos2D.y, 0, 1 ); }"
  };

  //Set Vertex source
  glShaderSource( vertexShader, 1, vertexShaderSource, nullptr );

  //Compile Vertex source
  glCompileShader ( vertexShader );

  //Check vertex shader for errors
  GLint vShaderCompiled = GL_FALSE;
  glGetShaderiv( vertexShader, GL_COMPILE_STATUS, &vShaderCompiled );
  if( vShaderCompiled != GL_TRUE )
  {
    std::cout << "Unable to compile vertex shader %d!" << vertexShader << std::endl;
    printShaderLog( vertexShader );
    success = false;
  }
  else
  {
    //Attach vertex shader to program
    glAttachShader( gApp.gProgramID, vertexShader );

    //Create fragment shader
    GLuint fragmentShader = glCreateShader ( GL_FRAGMENT_SHADER );

    //Get fragment source
    const GLchar *fragmentShaderSource[] =
    {
      "#version 140\nout vec4 LFragment; void main() { LFragment = vec4( 1.0, 1.0, 1.0, 1.0 ); }"
    };

    //Set fragment source
    glShaderSource( fragmentShader, 1, fragmentShaderSource, nullptr );

    //Compile fragment source
    glCompileShader ( fragmentShader );

    //Check fragment shader for errors
    GLint fShaderCompiled = GL_FALSE;
    glGetShaderiv( fragmentShader, GL_COMPILE_STATUS, &fShaderCompiled );
    if( fShaderCompiled != GL_TRUE )
    {
      std::cout << "Unable to compile fragment shader %d!" << fragmentShader << std::endl;
      printShaderLog( fragmentShader );
      success = false;
    }
    else
    {
      //Attach fragment shader to program
      glAttachShader( gApp.gProgramID, fragmentShader );

      //Link program
      glLinkProgram( gApp.gProgramID );

      //Check for errors
      GLint programSuccess = GL_TRUE;
      glGetProgramiv( gApp.gProgramID, GL_LINK_STATUS, &programSuccess );
      if( programSuccess != GL_TRUE )
      {
        std::cout << "Error linking program: " << gApp.gProgramID << std::endl;
        printProgramLog( gApp.gProgramID );
        success = false;
      }
      else
      {
        //Get vertex attribute location
        gApp.gVertexPos2DLocation = glGetAttribLocation( gApp.gProgramID, "LVertexPos2D" );
        if( gApp.gVertexPos2DLocation == -1 )
        {
          std::cout << "LVertexPos2D is not a valid glsl program variable!" << std::endl;
          success = false;
        }
        else
        {
          //Initialize clear color
          glClearColor( 0.f, 0.f, 0.f, 1.f );

          //VBO data
          GLfloat vertexData[] =
          {
            -0.5f, -0.5f,
             0.5f, -0.5f,
             0.5f,  0.5f,
            -0.5f,  0.5f
          };

          //IBO data
          GLuint indexData[] = { 0, 1, 2, 3 };

          //Create VBO
          glGenBuffers( 1, &gApp.gVBO );
          glBindBuffer( GL_ARRAY_BUFFER, gApp.gVBO );
          glBufferData( GL_ARRAY_BUFFER, 2 * 4 * sizeof(GLfloat), vertexData, GL_STATIC_DRAW );

          //Create IBO
          glGenBuffers( 1, &gApp.gIBO );
          glBindBuffer( GL_ELEMENT_ARRAY_BUFFER, gApp.gIBO );
          glBufferData( GL_ELEMENT_ARRAY_BUFFER, 4 * sizeof(GLuint), indexData, GL_STATIC_DRAW );
        }
      }
    }
  }
  return success;
}

void GLRenderer::init( int window_width, int window_height ) {
  //Use OpenGL 3.1 core (according to lazyfoo this version gets rid of "old" functionality)
  SDL_GL_SetAttribute( SDL_GL_CONTEXT_MAJOR_VERSION, 3 );
  SDL_GL_SetAttribute( SDL_GL_CONTEXT_MINOR_VERSION, 1 );
  SDL_GL_SetAttribute( SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE );

  if (SDL_InitSubSystem(SDL_INIT_VIDEO) < 0){
      std::cerr << "Video init failed: " << SDL_GetError() << std::endl;
      return;
  }

  if (SDL_InitSubSystem(SDL_INIT_AUDIO) < 0){
    std::cerr << "Audio init failed proceeding without audio: " << SDL_GetError() << std::endl;
  }

  if (TTF_Init() != 0){
    std::cerr << "TTF_Init failed: " << TTF_GetError() << std::endl;
    return;
  }

  gApp.win.reset(SDL_CreateWindow("Metadata fetcher (GLRenderer)",
                                  0, 0, window_width, window_height,
                                  SDL_WINDOW_HIDDEN|SDL_WINDOW_OPENGL
  ));

  if ( gApp.win == nullptr ){
    std::cerr << "SDL_CreateWindow Error: " << SDL_GetError() << std::endl;
    SDL_Quit();
    return;
  }

  glContext = SDL_GL_CreateContext(gApp.win.get());
  if (glContext == nullptr)
  {
    std::cerr << "SDL_GL_CreateContext Error: " << SDL_GetError() << std::endl;
    SDL_Quit();
    return;
  }
  else
  {
    //Initialize GLEW
    glewExperimental = GL_TRUE;
    GLenum glewError = glewInit();
    if ( glewError != GLEW_OK )
    {
      std::cerr << "glewInit Error: " << glewGetErrorString( glewError ) << std::endl;
    }

    //Use VSYNC
    if ( SDL_GL_SetSwapInterval( 1 ) < 0 )
    {
      std::cerr << "Warning: Unable to set VSYNC" << SDL_GetError() << std::endl;
    }

    //Initialize OpenGL
    if (!initGL())
    {
      std::cerr << "initGL error: " << SDL_GetError() << std::endl;
      return;
    }
  }
}

void GLRenderer::SwapBuffers(AppContext &ctx) {
  SDL_GL_SwapWindow(gApp.win.get());
}

void GLRenderer::Draw(const SurfaceSprite &sprite, const AppContext &ctx) {
  //TODO stub
}

void GLRenderer::DrawScaled(const SurfaceSprite &sprite, const AppContext &ctx) {
  //TODO stub
}

void GLRenderer::DrawText(const AppContext &, int, int, const std::string &) const
{
  //TODO stub
}

void GLRenderer::DrawText(const AppContext &, int, int, const std::string &, SDL_Color) const
{
  //TODO stub
}

void GLRenderer::DrawText(const AppContext &, int, int, const std::string &, SDL_Rect, SDL_Color) const
{
  //TODO stub
}

bool GLRenderer::LoadFont(const char *filePath, int fontSize) {
  std::cerr << "Loadfont not implemented for GLRenderer" << std::endl;
  // TODO rasterize via freetype (and shape via harfbuzz) because sdl_ttf creates sdl_surfaces and opengl needs textures
  // https://learnopengl.com/In-Practice/Text-Rendering
  // https://forum.odin-lang.org/t/what-is-currently-the-best-smoothest-way-to-render-fonts/1853/3
  // https://www.reddit.com/r/opengl/comments/16a68lt/best_way_to_render_text_for_ui_in_opengl/
  // https://discourse.libsdl.org/t/draw-text-with-opengl-sdl-sdl-ttf/9314/7
  return false;
}

void GLRenderer::Update() {
  //TODO stub
}

void GLRenderer::Clear() {
  //TODO stub
}

void GLRenderer::Shutdown(AppContext &ctx)
{
  SDL_GetWindowPosition( ctx.win.get(), &ctx.window.x, &ctx.window.y );
  std::cout << "Exit Position: " << ctx.window.x << "," << ctx.window.y << std::endl;
  std::cout << "Exit Size: " << ctx.window.w << "," << ctx.window.h << std::endl;

  //Deallocate program
  glDeleteProgram( gApp.gProgramID );

  //Free fonts
  //via freetype+harfbuzz

  //Destroy window
  ctx.win.reset();

  //Quit subsystems TODO quitting subsystems completely WILL block renderer swapping
  IMG_Quit();
  SDL_Quit();

  std::cout << "Exit successfully" << std::endl;
}
