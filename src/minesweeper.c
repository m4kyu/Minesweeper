#include "minesweeper.h"
#include <limits.h>


static Sound lose_sound, win_sound, tick_sound;
static Texture2D cell_up, cell_down, flag_cell,  mine_cell, blast_cell, false_mine; 
static Texture2D bottom_l, bottom_r, mid, mid_l, mid_r, top_l, top_r, top_b;
static Texture2D cells_neibers[MAX_NEIBERS];

static Texture2D nums[10];
static Texture2D faces[FACES_COUNT];
static FaceType cur_face = Default;
static float change_timer = 0.0f; 


static unsigned int cur_time;
static int game_over = 0;
static int mines_all;


enum { PICKER_WIDTH = 520, PICKER_HEIGHT = 338, TOOLBAR_HEIGHT = 40 };
enum { BEGINNER, INTERMEDIATE, EXPERT, CUSTOM };

static const Level presets[] = {{9, 9, 10}, {16, 16, 40}, {30, 16, 99}};
static const Level default_level = {24, 24, 60};
static Camera2D board_camera = {.zoom = 1.0f};
static double elapsed;

typedef struct {
  int selected;
  int focus;
  char values[3][12];
  bool allocation_failed;
} LevelPicker;

bool levelIsValid(Level level) {
  return level.width > 0 && level.width <= INT_MAX / CELL_SIZE - 2 &&
         level.height > 0 && level.height <= INT_MAX / CELL_SIZE - 6 &&
         level.width <= INT_MAX / level.height &&
         level.mines > 0 && level.mines < level.width * level.height;
}

static void resizeWindow(int width, int height) {
  int monitor = GetCurrentMonitor();
  Vector2 origin = GetMonitorPosition(monitor);
  SetWindowSize(width, height);
  SetWindowPosition((int)origin.x + (GetMonitorWidth(monitor) - width) / 2,
                    (int)origin.y + (GetMonitorHeight(monitor) - height) / 2);
}

// Nine columns leave room for two three-digit counters and the restart face.
static int frameColumns(const Field *field) {
  return field->width < 9 ? 9 : field->width;
}

static int gridLeft(const Field *field) {
  return CELL_SIZE + (frameColumns(field) - field->width) * CELL_SIZE / 2;
}

static void fitBoard(const Field *field) {
  int monitor = GetCurrentMonitor();
  int width = CELL_SIZE * (frameColumns(field) + 2);
  int height = CELL_SIZE * (field->height + 6);
  float zoom = (GetMonitorWidth(monitor) - 40) / (float)width;
  float vertical_zoom = (GetMonitorHeight(monitor) - 80 - TOOLBAR_HEIGHT) / (float)height;
  if (vertical_zoom < zoom)
    zoom = vertical_zoom;
  board_camera.zoom = zoom < 1.0f ? zoom : 1.0f;
  int scaled_width = (int)(width * board_camera.zoom);
  int scaled_height = (int)(height * board_camera.zoom);
  int window_width = scaled_width < 150 ? 150 : scaled_width;
  board_camera.offset.x = (window_width - scaled_width) / 2.0f;
  resizeWindow(window_width, scaled_height + TOOLBAR_HEIGHT);
}

static LevelPicker makePicker(Level level) {
  LevelPicker picker = {.selected = CUSTOM, .focus = -1};
  for (int i = BEGINNER; i < CUSTOM; i++) {
    if (level.width == presets[i].width && level.height == presets[i].height &&
        level.mines == presets[i].mines)
      picker.selected = i;
  }
  snprintf(picker.values[0], sizeof picker.values[0], "%d", level.width);
  snprintf(picker.values[1], sizeof picker.values[1], "%d", level.height);
  snprintf(picker.values[2], sizeof picker.values[2], "%d", level.mines);
  return picker;
}

static const Color panel_gray = {192, 192, 192, 255};
static const Color panel_shadow = {104, 104, 104, 255};
static const Color counter_ink = {255, 87, 77, 255};

static void bevel(Rectangle r, Color fill, int depth, bool inset) {
  Color light = inset ? panel_shadow : WHITE;
  Color dark = inset ? WHITE : panel_shadow;
  DrawRectangleRec(r, fill);
  DrawRectangle(r.x, r.y, r.width, depth, light);
  DrawRectangle(r.x, r.y, depth, r.height, light);
  DrawRectangle(r.x, r.y + r.height - depth, r.width, depth, dark);
  DrawRectangle(r.x + r.width - depth, r.y, depth, r.height, dark);
}

static bool button(Rectangle bounds, const char *label, bool enabled, bool primary) {
  bool hovered = CheckCollisionPointRec(GetMousePosition(), bounds);
  bool pressed = enabled && hovered && IsMouseButtonDown(MOUSE_BUTTON_LEFT);
  if (primary && enabled)
    DrawRectangleLinesEx((Rectangle){bounds.x-1, bounds.y-1, bounds.width+2, bounds.height+2}, 1, BLACK);
  bevel(bounds, enabled && hovered ? LIGHTGRAY : panel_gray, 2, pressed);
  DrawText(label, (int)(bounds.x + (bounds.width - MeasureText(label, 16)) / 2) + pressed,
           (int)(bounds.y + (bounds.height - 16) / 2) + pressed, 16, enabled ? BLACK : DARKGRAY);
  return enabled && hovered && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

static int pickerNumber(const char *value) {
  long long number = strtoll(value, NULL, 10);
  return number > INT_MAX ? 0 : (int)number;
}

static bool drawPicker(LevelPicker *picker, bool has_board, Level *choice, bool *cancel) {
  static const char *labels[] = {"Beginner", "Intermediate", "Expert", "Custom"};
  static const char *fields[] = {"Width", "Height", "Mines"};

  bevel((Rectangle){0, 0, PICKER_WIDTH, PICKER_HEIGHT}, panel_gray, 4, false);
  bevel((Rectangle){14, 14, 492, 60}, panel_gray, 3, true);
  DrawTexture(faces[Default], 23, 19, WHITE);
  DrawText("Choose a level", 86, 31, 26, BLACK);
  for (int i = BEGINNER; i <= CUSTOM; i++) {
    Rectangle tile = {16 + i * 124, 90, 116, 70};
    bool hovered = CheckCollisionPointRec(GetMousePosition(), tile);
    if (hovered && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
      picker->selected = i;
      picker->focus = i == CUSTOM ? 0 : -1;
      picker->allocation_failed = false;
    }
    bool selected = picker->selected == i;
    bevel(tile, hovered || selected ? LIGHTGRAY : panel_gray, 3, selected);
    Texture2D icon = i == CUSTOM ? flag_cell : cells_neibers[i];
    int center = (int)tile.x + 58 + selected;
    DrawTexture(icon, center - 15, 98 + selected, WHITE);
    DrawText(labels[i], center - MeasureText(labels[i], 16) / 2, 134 + selected, 16, BLACK);
    if (selected)
      DrawRectangleLinesEx((Rectangle){tile.x+5, tile.y+5, tile.width-10, tile.height-10},
                           1, DARKGRAY);
  }

  const char *error = NULL;
  if (picker->selected == CUSTOM) {
    if (IsKeyPressed(KEY_TAB))
      picker->focus = (picker->focus + 1) % 3;
    for (int i = 0; i < 3; i++) {
      Rectangle bounds = {20 + i * 164, 196, 152, 42};
      if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
          CheckCollisionPointRec(GetMousePosition(), bounds))
        picker->focus = i;
    }
    if (picker->focus >= 0) {
      char *value = picker->values[picker->focus];
      size_t length = strlen(value);
      if (IsKeyPressed(KEY_BACKSPACE) && length > 0) {
        value[--length] = '\0';
        picker->allocation_failed = false;
      }
      for (int key = GetCharPressed(); key > 0; key = GetCharPressed()) {
        if (key >= '0' && key <= '9' && length < sizeof picker->values[0] - 1) {
          value[length++] = (char)key;
          value[length] = '\0';
          picker->allocation_failed = false;
        }
      }
    }
    *choice = (Level){pickerNumber(picker->values[0]), pickerNumber(picker->values[1]),
                      pickerNumber(picker->values[2])};
    if (choice->width < 9 || choice->width > 30 || choice->height < 1 || choice->height > 30)
      error = "Width must be 9-30 and height must be 1-30.";
    else if (!levelIsValid(*choice))
      error = "Enter at least one mine and leave at least one safe cell.";
  } else {
    *choice = presets[picker->selected];
  }

  int counts[] = {choice->width, choice->height, choice->mines};
  for (int i = 0; i < 3; i++) {
    Rectangle bounds = {20 + i * 164, 196, 152, 42};
    bool custom = picker->selected == CUSTOM;
    bool focused = custom && picker->focus == i;
    DrawText(fields[i], bounds.x, 174, 16, DARKGRAY);
    bevel(bounds, (Color){31, 22, 22, 255}, 2, true);
    const char *value = custom ? picker->values[i] : TextFormat("%d", counts[i]);
    int size = MeasureText(value, 24) > bounds.width - 20 ? 18 : 24;
    int right = bounds.x + bounds.width - 12;
    DrawText(value, right - MeasureText(value, size), bounds.y + (42-size)/2, size, counter_ink);
    if (focused && (int)(GetTime() * 2) % 2 == 0)
      DrawRectangle(right + 2, bounds.y + 10, 2, 22, counter_ink);
  }

  DrawLine(16, 273, 504, 273, panel_shadow);
  DrawLine(16, 274, 504, 274, WHITE);
  if (error || picker->allocation_failed)
    DrawText(error ? error : "Could not allocate the board. Try again.", 20, 248, 16, MAROON);
  *cancel = IsKeyPressed(KEY_ESCAPE);
  if (has_board && button((Rectangle){20, 286, 100, 36}, "Cancel", true, false))
    *cancel = true;
  bool start = button((Rectangle){364, 286, 136, 36}, "Start game", !error, true);
  return !*cancel && !error && (start || IsKeyPressed(KEY_ENTER));
}

static bool replaceBoard(Field *field, Level level) {
  Field replacement = fdInit(level.width, level.height, level.mines);
  if (!replacement.field)
    return false;

  fdClear(field);
  *field = replacement;
  mines_all = level.mines;
  cur_time = 0;
  elapsed = 0;
  game_over = 0;
  cur_face = Default;
  change_timer = 0;
  fitBoard(field);
  return true;
}

int startMinesweeper(const Level *initial) {
  InitWindow(PICKER_WIDTH, PICKER_HEIGHT, "Minesweeper");
  SetTargetFPS(30);
  SetExitKey(KEY_NULL);
  InitAudioDevice();
  loadResources();

  Field field = {0};
  Level active = initial ? *initial : default_level;
  LevelPicker picker = makePicker(active);
  bool choosing = !initial;
  int result = 0;
  if (initial && !replaceBoard(&field, active)) {
    fprintf(stderr, "Could not allocate the board.\n");
    result = 1;
  }

  while (!result && !WindowShouldClose()) {
    bool cancel = false;
    bool start = false;
    bool change = false;
    Level choice;
    if (!choosing && IsKeyPressed(KEY_ESCAPE))
      break;

    BeginDrawing();
    ClearBackground(choosing ? RAYWHITE : GRAY);
    if (choosing) {
      start = drawPicker(&picker, field.field != NULL, &choice, &cancel);
    } else {
      update(&field);
      if (!game_over) {
        elapsed += GetFrameTime();
        cur_time = (unsigned int)elapsed;
      }
      BeginMode2D(board_camera);
      drawBorders(&field);
      drawField(&field);
      drawHeader(&field);
      EndMode2D();
      change = button((Rectangle){(GetScreenWidth() - 136) / 2, GetScreenHeight() - 35,
                                  136, 30}, "Change level", true, false);
    }
    EndDrawing();

    if (change) {
      picker = makePicker(active);
      choosing = true;
      resizeWindow(PICKER_WIDTH, PICKER_HEIGHT);
    } else if (cancel) {
      if (!field.field)
        break;
      choosing = false;
      fitBoard(&field);
    } else if (start) {
      if (replaceBoard(&field, choice)) {
        active = choice;
        choosing = false;
      } else {
        picker.allocation_failed = true;
      }
    }
  }

  fdClear(&field);
  unloadResources();
  CloseAudioDevice();
  CloseWindow();
  return result;
}

static Rectangle restartBounds(const Field *field) {
  int width = (frameColumns(field) + 2) * CELL_SIZE;
  Texture2D face = faces[cur_face];
  return (Rectangle){(width - face.width) / 2, CELL_SIZE + (3 * CELL_SIZE - face.height) / 2,
                     face.width, face.height};
}

static void drawHeader(const Field *field) {
  int right = (frameColumns(field) + 1) * CELL_SIZE;
  int inset = CELL_SIZE / 3;
  float y = CELL_SIZE * 1.5f;
  Rectangle face = restartBounds(field);
  DrawTextureV(faces[cur_face], (Vector2){face.x, face.y}, WHITE);
  drawNums((Vector2){CELL_SIZE + inset + 2 * CELL_SIZE, y}, field->flags_left);
  drawNums((Vector2){right - inset - CELL_SIZE, y}, cur_time);
}

static void drawNums(Vector2 pos, unsigned int num) {
  if (num > 999)
    num %= 1000;

  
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
  for (int i = 0; i < frameColumns(field); i++, pos->x += CELL_SIZE)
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

static void drawField(const Field *FIELD) {
  Texture *texture;
  int left = gridLeft(FIELD);
  Vector2 pos = {left, CELL_SIZE * HEADER_SIZE};

  int index = 0;
  for (int i = 0; i < FIELD->height; i++, pos.x = left, pos.y += CELL_SIZE) {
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

static void updateFace() {
  if (cur_face == Default) 
    return;

  change_timer += GetFrameTime();
  if (change_timer >= FACE_CHANGE_TIME) {
    cur_face = Default;
    change_timer = 0.0f;
  }
}

static void update(Field *field) {
  if (!game_over) {  
    updateFace();
    if (!field->flags_left) {
      game_over = 1;
      PlaySound(win_sound);
      cur_face = Win;

      return;
    }
  }

 
  int x, y;
  if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
    if (!game_over && getCell(field, &x, &y)) {
      int index = (y * field->width) + x;
      
      cur_face = Click;
      change_timer = 0.0f;
      PlaySound(tick_sound);
      if (field->field[index] == Mine) {
        game_over = 1;
        
        field->field[index] = Blast;
        show(field);
        cur_face = Lost;
        PlaySound(lose_sound);
        return;
      }

      if (field->field[index] == Empty)
        countMines(field, x, y);
    }
    else if (facePressed(field)) {
      cur_face = Down;
      PlaySound(tick_sound);
      restart(field);
    }
  }
  else if (!game_over && IsMouseButtonPressed(MOUSE_BUTTON_RIGHT) && getCell(field, &x, &y)) {
    cur_face = Click;
    change_timer = 0.0f;
    PlaySound(tick_sound);
    setFlag(field, x, y);
  }
}


static void restart(Field *field) {
  memset(field->field, 0, field->size);
  field->mines = mines_all;
  field->flags_left = mines_all;
  fdGenerateMines(field);

  game_over = 0;
  cur_time = 0;
  elapsed = 0;
  change_timer = 0;
}

static int facePressed(const Field *FIELD) {
  Vector2 pos = GetScreenToWorld2D(GetMousePosition(), board_camera);
  return CheckCollisionPointRec(pos, restartBounds(FIELD));
}

static void setFlag(Field *field, int x, int y) {
  int cur = (y * field->width) + x;
  if (field->field[cur] & Flag) {
    field->field[cur] ^= Flag;
    if (field->field[cur] == Mine)  
      field->mines++;
    field->flags_left++;
  }
  else if (field->field[cur] == Empty || field->field[cur] == Mine) {
    if (field->field[cur] == Mine)
      field->mines--;
    field->field[cur] |= Flag;
    field->flags_left--;
  }
}


static int getCell(const Field *FIELD, int *x, int *y) {
  const Vector2 MOUSE_POS = GetScreenToWorld2D(GetMousePosition(), board_camera);
  int left = gridLeft(FIELD);
  if (!(MOUSE_POS.x >= left && MOUSE_POS.x < left + (CELL_SIZE * FIELD->width)) ||
      !(MOUSE_POS.y >= CELL_SIZE*HEADER_SIZE && MOUSE_POS.y < CELL_SIZE * HEADER_SIZE + (CELL_SIZE * FIELD->height)))
      return 0;

  *x = (MOUSE_POS.x - left) / CELL_SIZE;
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
    UnloadTexture(cell_down);
    UnloadTexture(flag_cell);
    UnloadTexture(mine_cell);
    UnloadTexture(blast_cell);
    UnloadTexture(false_mine);

    UnloadTexture(bottom_l);
    UnloadTexture(bottom_r);
    UnloadTexture(mid);
    UnloadTexture(mid_l);
    UnloadTexture(mid_r);
    UnloadTexture(top_l);
    UnloadTexture(top_r);
    UnloadTexture(top_b);

    for (int i = 0; i < 10; i++)
        UnloadTexture(nums[i]);

    for (int i = 0; i < MAX_NEIBERS; i++)
        UnloadTexture(cells_neibers[i]);

    for (int i = 0; i < FACES_COUNT; i++)
        UnloadTexture(faces[i]);
}
