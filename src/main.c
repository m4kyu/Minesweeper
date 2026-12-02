#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>

#include "level.h"

static int readPositiveInt(const char *value) {
  char *end;
  errno = 0;
  long parsed = strtol(value, &end, 10);
  if (errno || end == value || *end || parsed <= 0 || parsed > INT_MAX)
    return 0;
  return (int)parsed;
}

int main(int argc, char *argv[]) {
  if (argc == 1)
    return startMinesweeper(NULL);

  if (argc != 4) {
    fprintf(stderr, "Usage: %s [width height mines]\n", argv[0]);
    return 1;
  }

  Level level = {
    readPositiveInt(argv[1]),
    readPositiveInt(argv[2]),
    readPositiveInt(argv[3])
  };
  if (!levelIsValid(level)) {
    fprintf(stderr, "Invalid level. Use positive integers and leave at least one safe cell.\n");
    return 1;
  }
  return startMinesweeper(&level);
}
