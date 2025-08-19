#ifndef _GUI_H_
#define _GUI_H_

#include <stdio.h>
#include <raylib.h>
#include <string.h>
#include "minesweeper.h"


#define CELL_SIZE 30
#define HEADER_SIZE 5







void startMinesweeperGUI(int width, int height, int mines);
static void run(Minesweeper game);


static void update(Minesweeper *game);

static void drawHeader(Minesweeper game);
static void drawBorders(const Field *FIELD);
static void drawField(const Field *FIELD);

static void drawHorBorder(const Texture2D *left, const Texture2D *mid, const Texture2D *right, const Field *field, Vector2 *pos);
static void drawVerBorder(const Texture2D *mid, int height, Vector2 *pos);

static void drawNums(const Field *FIELD, Vector2 pos, unsigned int num);



static int facePressed(const Field *field);
static int getCell(const Field *FIELD, int *x, int *y);

static void loadResources();

static Sound loadSound(const char *PATH);
static Texture loadTexture(const char *PATH, int width, int height);
static void unloadResources();




#endif

