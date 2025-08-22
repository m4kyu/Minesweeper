#include "minesweeper.h"


Minesweeper msNewGame(int width, int height, int mines) {
  Minesweeper game = {0};
  int size = width * height;
  if (size <= mines) {
    printf("ERROR: Amount of mines is bigger than the field\n");
    exit(1);
  }
  

  
  game.field = calloc(sizeof(char), size); 
  if (game.field == NULL) {
    printf("ERROR: Cant allocate field\n");
    exit(1);
  }

  game.width = width,
  game.height = height,
  game.size = size,
  game.mines = mines,
  game.flags_left = mines;
  generateMines(&game);


  game.mines_totall = mines;
  gettimeofday(&game.start, NULL);
  return game;
}

void msUpdate(Minesweeper *game) {
  if (game->state)
    return;

  updateFace(game);

  if (!game->mines) {
    game->state = MS_Win;
    game->face = FT_Win;
  }

  struct timeval now;
  gettimeofday(&now, NULL);
  double elapsed = (now.tv_sec - game->start.tv_sec) + (now.tv_usec - game->start.tv_usec) / 1000000.0;

  if (elapsed >= 1.0f) {
    game->time++;
    game->start = now;
  }
}


int msProcessCell(Minesweeper *game, int x, int y) {
  int index = (y * game->width) + x;
    
  game->face = FT_Click;
  gettimeofday(&game->last_change, NULL);
  if (game->field[index] == Mine) {
    game->state = MS_Lose;
    game->face = FT_Lost;
    game->field[index] = Blast;
    show(game);
    
    return 1;
  }

  if (game->field[index] == Empty)
    countMines(game, x, y);

  return 0;
}

void msSetFlag(Minesweeper *game, int x, int y) {
  game->face = FT_Click;
  gettimeofday(&game->last_change, NULL);

  int cur = (y * game->width) + x;
  if (game->field[cur] & Flag) {
    game->field[cur] ^= Flag;
    if (game->field[cur] == Mine)  
      game->mines++;
    game->flags_left++;
  }
  else if (!game->state && game->flags_left && game->field[cur] == Empty || game->field[cur] == Mine) {
    if (game->field[cur] == Mine)
      game->mines--;
    game->field[cur] |= Flag;
    game->flags_left--;
  }
} 

void msRestart(Minesweeper *game) {
  memset(game->field, 0, game->size);
  game->mines = game->mines_totall;
  game->flags_left = game->mines_totall;
  generateMines(game);

  game->time = 0;
  game->state = MS_Play;
  game->face = FT_Down;
  gettimeofday(&game->start, NULL);
  gettimeofday(&game->last_change, NULL);  
}

void msClear(Minesweeper *game) {
  free(game->field);
}


static void updateFace(Minesweeper *game) {
  if (game->face == FT_Default) 
    return;

  struct timeval now;
  gettimeofday(&now, NULL);
  double elapsed = (now.tv_sec - game->last_change.tv_sec) + (now.tv_usec - game->last_change.tv_usec) / 1000000.0;

  if (elapsed >= FACE_CHANGE_TIME) 
    game->face = FT_Default;
}


static void generateMines(Minesweeper *game) {
  srand(time(NULL));
  for (int i = 0; i < game->mines; i++) {
    int index = rand() % game->size;

    if (game->field[index] == Mine) {
      i--;
    }
    else {
      game->field[index] = Mine;
    }
  }
}


static void countMines(const Minesweeper *game, int x, int y) {
  int mines = 0, neibers_count = 0;
  int neibersx[MAX_NEIBERS];
  int neibersy[MAX_NEIBERS];


  int cur = (y * game->width) + x;
  game->field[cur] = Checked;
  for (int i = -1; i < 2; i++) {
    int new_y = y + i;
    if (new_y < 0 || new_y >= game->height)
      continue;

    for (int j = -1; j < 2; j++) {
      int new_x = x + j;
      if (new_x < 0 || new_x >= game->width)
        continue;

      int index = (new_y * game->width) + new_x;
      if (game->field[index] & Mine) {
        mines++;
      }
      else if (mines == 0 && game->field[index] == Empty) {
        neibersx[neibers_count] = new_x;
        neibersy[neibers_count++] = new_y;
      }
    }
  }

  if (mines > 0) {
    game->field[cur] = mines;
    return;
  }

  for (int i = 0; i < neibers_count; i++) 
    countMines(game, neibersx[i], neibersy[i]);
}


static void show(Minesweeper *game) {
  for (int i = 0; i < game->size; i++) {
    switch (game->field[i]) {
      case Mine:
        game->field[i] = SMine;
        break;
      case Flag:
        game->field[i] = False;
        break;
    }
  }
}


