#include "minesweeper.h"



Minesweeper newGame(int width, int height, int mines) {
  Minesweeper game = {0};


  game.field = fdInit(width, height, mines);
  if (game.field.field == NULL) {
    printf("ERROR: Cant allocate field\n");
    exit(1);
  } 


  game.mines = mines;
  return game;
}

void updateFace(Minesweeper *game) {
  if (game->face == Default) 
    return;

  if (time(NULL) - game->last_change >= FACE_CHANGE_TIME) {
    game->face = Default;
    game->last_change = 0.0f;
  }
}



int msProcessCell(Minesweeper *game, int x, int y) {
  int index = (y * game->field.width) + x;
    
  game->face = Click;
  game->last_change = time(NULL);
  if (game->field.field[index] == Mine) {
    game->game_over = 1;
    
    game->field.field[index] = Blast;
    show(&game->field);
    game->face = Lost;
    return 1;
  }

  if (game->field.field[index] == Empty)
    countMines(&game->field, x, y);

  return 0;
}

void msSetFlag(Minesweeper *game, int x, int y) {
  game->face = Click;
  game->last_change = time(NULL);
  setFlag(game, x, y);
} 

static void countMines(const Field *FIELD, int x, int y) {
  int mines = 0, neibers_count = 0;
  int neibersx[MAX_NEIBERS];
  int neibersy[MAX_NEIBERS];


  int cur = (y * FIELD->width) + x;
  FIELD->field[cur] = Checked;
  for (int i = -1; i < 2; i++) {
    int new_y = y + i;
    if (new_y < 0 || new_y >= FIELD->height)
      continue;

    for (int j = -1; j < 2; j++) {
      int new_x = x + j;
      if (new_x < 0 || new_x >= FIELD->width)
        continue;

      int index = (new_y * FIELD->width) + new_x;
      if (FIELD->field[index] & Mine) {
        mines++;
      }
      else if (mines == 0 && FIELD->field[index] == Empty) {
        neibersx[neibers_count] = new_x;
        neibersy[neibers_count++] = new_y;
      }
    }
  }

  if (mines > 0) {
    FIELD->field[cur] = mines;
    return;
  }

  for (int i = 0; i < neibers_count; i++) 
    countMines(FIELD, neibersx[i], neibersy[i]);
}


static void show(Field *field) {
  for (int i = 0; i < field->size; i++) {
    switch (field->field[i]) {
      case Mine:
        field->field[i] = SMine;
        break;
      case Flag:
        field->field[i] = False;
        break;
    }
  }
}



void restart(Minesweeper *game) {
  memset(game->field.field, 0, game->field.size);
  game->field.mines = game->mines;
  game->field.flags_left = game->mines;
  fdGenerateMines(&game->field);

  game->game_over = 0;
  game->time = 0;
}

static void setFlag(Minesweeper *game, int x, int y) {
  int cur = (y * game->field.width) + x;
  if (game->field.field[cur] & Flag) {
    game->field.field[cur] ^= Flag;
    if (game->field.field[cur] == Mine)  
      game->field.mines++;
    game->field.flags_left++;
  }
  else if (game->field.flags_left && game->field.field[cur] == Empty || game->field.field[cur] == Mine) {
    if (game->field.field[cur] == Mine)
      game->field.mines--;
    game->field.field[cur] |= Flag;
    game->field.flags_left--;
  }
}


