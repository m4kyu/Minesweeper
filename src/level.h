#ifndef LEVEL_H
#define LEVEL_H

#include <stdbool.h>

typedef struct {
  int width;
  int height;
  int mines;
} Level;

bool levelIsValid(Level level);
int startMinesweeper(const Level *initial);

#endif
