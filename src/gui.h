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


static void input(Minesweeper *game);

static void draw(const Minesweeper *game);
static void drawHeader(const Minesweeper *game);
static void drawBorders(const Minesweeper *game);
static void drawField(const Minesweeper *game);

static void drawHorBorder(const Texture2D *left, const Texture2D *mid, const Texture2D *right, int width, Vector2 *pos);
static void drawVerBorder(const Texture2D *mid, int height, Vector2 *pos);

static void drawNums(Vector2 pos, unsigned int num);



static int facePressed(const Minesweeper *field);
static int getCell(const Minesweeper *game, int *x, int *y);

static void loadResources();

static Sound loadSound(const char *path);
static Texture loadTexture(const char *path, int width, int height);
static void unloadResources();




#endif

