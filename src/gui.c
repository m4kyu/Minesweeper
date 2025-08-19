#include "gui.h"



static Sound lose_sound, win_sound, tick_sound;
static Texture2D cell_up, cell_down, flag_cell,  mine_cell, blast_cell, false_mine; 
static Texture2D bottom_l, bottom_r, mid, mid_l, mid_r, top_l, top_r, top_b;
static Texture2D cells_neibers[MAX_NEIBERS];

static Texture2D nums[10];
static Texture2D faces[FACES_COUNT];



void startMinesweeperGUI(int width, int height, int mines) {
  InitWindow((CELL_SIZE * width) + (CELL_SIZE * 2), (CELL_SIZE * height) + (CELL_SIZE * 2) + (CELL_SIZE * 4), "Minesweeper");    
  SetTargetFPS(30);

  InitAudioDevice();
  loadResources();
  Minesweeper game = newGame(width, height, mines);
  run(game);

  unloadResources();
  CloseAudioDevice();
  CloseWindow();
}


static void run(Minesweeper game) {
  float start = GetTime();
  float passed;
  while (!WindowShouldClose()) {  
    updateFace(&game);
    update(&game);


    if (!game.game_over) { 
      if (!game.field.mines) {
        game.game_over = 1;
        game.face = Win;
        PlaySound(win_sound);
      }

      passed = GetTime();
      if (passed - start >= 1) {
        game.time++;
        start = passed;
      }
    }
    
   
    BeginDrawing();
    ClearBackground(GRAY);
    drawBorders(&game.field);
    drawField(&game.field);
    drawHeader(game);
    EndDrawing();
  }
}


static void update(Minesweeper *game) {
  int x, y;
  if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
    if (!game->game_over && getCell(&game->field, &x, &y)) {
      PlaySound(tick_sound);
      if (msProcessCell(game, x, y))
        PlaySound(lose_sound);
    }
    else if (facePressed(&game->field)) {
      game->face = Down;
      game->last_change = time(NULL);
      PlaySound(tick_sound);
      restart(game);
    }
  }
  else if (!game->game_over && IsMouseButtonPressed(MOUSE_BUTTON_RIGHT) && getCell(&game->field, &x, &y)) {
    PlaySound(tick_sound);
    msSetFlag(game, x, y);
  }
}

static void drawField(const Field *FIELD) {
  Texture *texture;
  Vector2 pos = {CELL_SIZE, CELL_SIZE * HEADER_SIZE};

  int index = 0;
  for (int i = 0; i < FIELD->height; i++, pos.x = CELL_SIZE, pos.y += CELL_SIZE) {
    for (int j = 0; j < FIELD->width; j++, index++, pos.x += CELL_SIZE) {
      switch (FIELD->field[index]) {
        case Empty:
        case Mine:
          texture = &cell_up;
          break;
        case Checked:
          texture = &cell_down;
          break;
        case Flag:
        case Mine | Flag:
          texture = &flag_cell;
          break;
        case Blast:
          texture = &blast_cell;
          break;
        case False:
          texture = &false_mine;
          break;
        case SMine:
          texture = &mine_cell;
          break;
        default:
          if (FIELD->field[index] >= 1 && FIELD->field[index] <= MAX_NEIBERS) {
            texture = &cells_neibers[FIELD->field[index]-1];
          }
          else {
            texture = &cell_down;
          }
          break;
      }

      DrawTextureV(*texture, pos, WHITE);
    }
  }
}


static void drawHeader(Minesweeper game) {
  Vector2 pos = {
    .x = (game.field.width >> 1) * CELL_SIZE,
    .y = CELL_SIZE + (CELL_SIZE >> 1)
  };

  DrawTextureV(faces[game.face], pos, WHITE);

  pos.x = CELL_SIZE + (CELL_SIZE >> 1) + (CELL_SIZE << 1);
  drawNums(&game.field, pos, game.field.flags_left);
  
  pos.x = (game.field.width * CELL_SIZE) - (CELL_SIZE >> 1);
  drawNums(&game.field, pos, game.time);
}

static void drawNums(const Field *FIELD, Vector2 pos, unsigned int num) {
  if (num > 999) 
    num %= 999;

  
  for (int i = 0; i < 3; i++, pos.x -= CELL_SIZE) {
    DrawTextureV(nums[num%10], pos, WHITE);
    num /= 10;
  }
}

static void drawBorders(const Field *FIELD) {
  Vector2 pos = {0};


  drawHorBorder(&top_l, &top_b, &top_r, FIELD, &pos);
  drawVerBorder(&mid, 3, &pos);

  drawHorBorder(&mid_l, &top_b, &mid_r, FIELD, &pos);
  drawVerBorder(&mid, FIELD->height, &pos);
  drawHorBorder(&bottom_l, &top_b, &bottom_r, FIELD, &pos);
}


static void drawHorBorder(const Texture2D *left, const Texture2D *mid, const Texture2D *right, const Field *field, Vector2 *pos) {
  DrawTextureV(*left, *pos, WHITE);
  pos->x += CELL_SIZE;
  for (int i = 0; i < field->width; i++, pos->x += CELL_SIZE) 
    DrawTextureV(*mid, *pos, WHITE);
  DrawTextureV(*right, *pos, WHITE);

  pos->y += CELL_SIZE;
}

static void drawVerBorder(const Texture2D *mid, int height, Vector2 *pos) {
  float tmp = pos->x;

  for (int i = 0; i < height; i++, pos->y += CELL_SIZE) {
    pos->x = 0;
    DrawTextureV(*mid, *pos, WHITE);
    pos->x = tmp;
    DrawTextureV(*mid, *pos, WHITE);
  }
  pos->x = 0;
}

static int facePressed(const Field *FIELD) {
  Vector2 pos = GetMousePosition();
  if ((pos.x >= (FIELD->width >> 1) * CELL_SIZE && pos.x <= ((FIELD->width >> 1) * CELL_SIZE) + 50) 
      && (pos.y >= CELL_SIZE + (CELL_SIZE >> 1) && pos.y <= CELL_SIZE + (CELL_SIZE >> 1) + 50))
      return 1;

  return 0;
}



static int getCell(const Field *FIELD, int *x, int *y) {
  const Vector2 MOUSE_POS = GetMousePosition();
  if (!(MOUSE_POS.x >= CELL_SIZE && MOUSE_POS.x < CELL_SIZE + (CELL_SIZE * FIELD->width)) ||
      !(MOUSE_POS.y >= CELL_SIZE*HEADER_SIZE && MOUSE_POS.y < CELL_SIZE * HEADER_SIZE + (CELL_SIZE * FIELD->height)))
      return 0;

  *x = (MOUSE_POS.x - CELL_SIZE) / CELL_SIZE;
  *y = (MOUSE_POS.y - CELL_SIZE * HEADER_SIZE) / CELL_SIZE;
  return 1;
}




static void loadResources() {
    lose_sound = loadSound("./assets/sounds/lose.wav");
    win_sound  = loadSound("./assets/sounds/win.wav");
    tick_sound = loadSound("./assets/sounds/tick.wav");



    cell_up    = loadTexture("./assets/textures/cells/cellup.png", CELL_SIZE, CELL_SIZE);
    cell_down  = loadTexture("./assets/textures/cells/celldown.png", CELL_SIZE, CELL_SIZE);
    flag_cell  = loadTexture("./assets/textures/cells/cellflag.png", CELL_SIZE, CELL_SIZE);
    mine_cell  = loadTexture("./assets/textures/cells/cellmine.png", CELL_SIZE, CELL_SIZE);
    blast_cell = loadTexture("./assets/textures/cells/blast.png", CELL_SIZE, CELL_SIZE);
    false_mine = loadTexture("./assets/textures/cells/falsemine.png", CELL_SIZE, CELL_SIZE);


    bottom_l = loadTexture("./assets/textures/borders/bottomleft.png", CELL_SIZE, CELL_SIZE);
    bottom_r = loadTexture("./assets/textures/borders/bottomright.png", CELL_SIZE, CELL_SIZE);
    mid      = loadTexture("./assets/textures/borders/leftright.png", CELL_SIZE, CELL_SIZE); 
    mid_l    = loadTexture("./assets/textures/borders/middleleft.png", CELL_SIZE, CELL_SIZE);
    mid_r    = loadTexture("./assets/textures/borders/middleright.png", CELL_SIZE, CELL_SIZE);
    top_l    = loadTexture("./assets/textures/borders/topleft.png", CELL_SIZE, CELL_SIZE);
    top_r    = loadTexture("./assets/textures/borders/topright.png", CELL_SIZE, CELL_SIZE);
    top_b    = loadTexture("./assets/textures/borders/topbottom.png", CELL_SIZE, CELL_SIZE);

    char cell_path[] = "assets/textures/cells/cell1.png";
    int path_len = strlen(cell_path);
    for (int i = 1; i <= MAX_NEIBERS; i++) {
        cell_path[path_len-5] = (char)i + '0'; 
        cells_neibers[i-1] = loadTexture(cell_path, CELL_SIZE, CELL_SIZE);
    }



    faces[Default] = loadTexture("assets/textures/faces/smileface.png", 50, 50);
    faces[Down] = loadTexture("assets/textures/faces/smilefacedown.png", 50, 50);
    faces[Click] = loadTexture("assets/textures/faces/clickface.png", 50, 50);
    faces[Lost] = loadTexture("assets/textures/faces/lostface.png", 50, 50);
    faces[Win] = loadTexture("assets/textures/faces/winface.png", 50, 50);




    char counters_path[] = "assets/textures/counter/counter0.png";
    path_len = strlen(counters_path);
    for (int i = 0; i < 10; i++) {
      counters_path[path_len-5] = (char)i + '0';
      nums[i] = loadTexture(counters_path, CELL_SIZE, CELL_SIZE << 1);
    }
}

static Sound loadSound(const char *PATH) {
    Wave wave = LoadWave(PATH);
    Sound sound = LoadSoundFromWave(wave);
    UnloadWave(wave);

    return sound;
}


static Texture loadTexture(const char *PATH, int width, int height) {
    Image texture_image = LoadImage(PATH);
    ImageResize(&texture_image, width, height);
    Texture2D res = LoadTextureFromImage(texture_image);
    SetTextureFilter(res, TEXTURE_FILTER_BILINEAR);
    UnloadImage(texture_image);

    return res;
}


static void unloadResources() {
    UnloadSound(lose_sound);
    UnloadSound(win_sound);
    UnloadSound(tick_sound);


    UnloadTexture(cell_up);
    UnloadTexture(flag_cell);
    UnloadTexture(mine_cell);
    UnloadTexture(blast_cell);
    UnloadTexture(false_mine);

    for (int i = 0; i <= MAX_NEIBERS; i++) 
        UnloadTexture(cells_neibers[i]);

    for (int i = 0; i < FACES_COUNT; i++)
        UnloadTexture(faces[i]);
}
