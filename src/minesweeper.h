#ifndef _MINESWEEPER_H_
#define _MINESWEEPER_H_

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>
#include <time.h>


#define MAX_NEIBERS 8 
#define FACES_COUNT 5

#define FACE_CHANGE_TIME 0.3f


typedef enum {
  Empty = 0,    // From 1 to 8 field contain mines count   
  Checked = 9,
  Mine = 16,
  Flag = 32,
  Blast,
  False,
  SMine,
} CellType;



typedef enum {
  FT_Default,
  FT_Down,
  FT_Click,
  FT_Lost,
  FT_Win
} FaceType;

typedef enum {
  MS_Play,
  MS_Lose,
  MS_Win
} GameState;


typedef struct {
  char *field;
  
  int width;
  int height;
  int size;

  int mines;
  int flags_left;


  int face;
  int mines_totall; // Used for msRestart 
  
  GameState state;
  unsigned int time;
  struct timeval start;
  struct timeval last_change;
} Minesweeper;



Minesweeper msNewGame(int width, int height, int mines);
void msUpdate(Minesweeper *game);


int msProcessCell(Minesweeper *game, int x, int y);
void msSetFlag(Minesweeper *game, int x, int y); 

void msRestart(Minesweeper *game);
void msClear(Minesweeper *game);


static void generateMines(Minesweeper *game);
static void countMines(const Minesweeper *game, int x, int y);
static void show(Minesweeper *game);
static void updateFace(Minesweeper *game);


#endif
