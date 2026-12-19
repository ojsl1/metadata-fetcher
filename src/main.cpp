#include "main.h" // sdl
#include "metadata.h"

AppContext gApp;

int main (int argc, char *argv[]){
  Metadata metadata;
  if (!metadata.initialize(argc, argv)) return 1;
  metadata.run();
  metadata.shutdown();
  return 0;
}