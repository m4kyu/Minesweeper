#ifndef _MINESWEEPER_H_
#define _MINESWEEPER_H_

#include <stdio.h>
#include <string.h>
#include <time.h>
#include "field.h"



#define MAX_NEIBERS 8 
#define FACES_COUNT 5

#define FACE_CHANGE_TIME 0.3f

typedef enum {
  Default,
  Down,
  Click,
  Lost,
  Win
} FaceType;



typedef struct {
  Field field;


  int face;
  int mines;
  int game_over;
  unsigned int time;
  unsigned int last_change;
} Minesweeper;



Minesweeper newGame(int width, int height, int mines);


int msProcessCell(Minesweeper *game, int x, int y);
void msSetFlag(Minesweeper *game, int x, int y); 


static void countMines(const Field *FIELD, int x, int y);
static void show(Field *field);
void updateFace(Minesweeper *game);
void restart(Minesweeper *game);

static void setFlag(Minesweeper *game, int x, int y);

#endif
