#define RAYGUI_IMPLEMENTATION
#include "raygui.h"

#define MAX(x,y) ((x) > (y) ? (x) : (y))
#define MIN(x,y) ((x) < (y) ? (x) : (y))

#define WINDOW_WIDTH 4 * 200
#define WINDOW_HEIGHT 3 * 200
#define BORDER_WIDTH 15
#define BORDER_HEIGHT 20
#define MENU_WIDTH 200

#define WALL -2
#define DEFAULT_FLOOR 0
#define WALKED_FLOOR 1
#define SOLVED_FLOOR -1

#define NORMAL_MAZE 0
#define BEST_MAZE 1
#define CLEAN_MAZE 2

typedef struct{
    int x;
    int y;
} Position;

typedef struct{
    int columns;
    int lines;
    int tiles;
    int **maze;
} Maze;

typedef struct{
    Position *walked;
    int index;
    int capacity;
} WalkedPath;
void pushPosition(Position start, WalkedPath *path);
//pushes positions dinamically into the path
void popPosition(WalkedPath *path);
//not an actual pop, just sets the index back
//https://youtu.be/95M6V3mZgrI

Maze convertFileToMaze(FILE *f);
//returns a Maze struct from the given file
void freeMaze(Maze *m);
//frees the allocated maze
void calcSizes(Maze *m, Position *startPos, Position *sqSize);
//calculates the proportional sizes to draw the maze
void drawMaze(Maze *m, Position *startPos, Position *sqSize, int mazeType);
//draws a maze in the window
bool insideMaze(Vector2 *mousePos, Position *startPos, Position *sqSize, Maze *maze);
//returns true if the cursor is inside the maze area
bool convertFromCursor(Position *pos, Vector2 *mousePos, Position *startPos, Position *sqSize, Maze *maze);
//returns a X/Y position relative to the maze
void printPosCursor(Vector2 *mousePos, Position *pos);
//prints a position around the mouse
bool solveMaze(Maze *m, WalkedPath *path, Position start, Position end, int floorPass, Position *startPos, Position *sqSize, bool *skip);
//it solves the maze <shrug>
void resetMaze(Maze *m);
//resets every tile that's not WALL to DEFAULT_FLOOR
Maze createMaze(Position *size);
//creates a new maze filled with WALLs to be edited by the user
void mazeToFile(Maze *m, char *name);
//printfs a maze to a specific file

int main(int argc, char **argv)
{
    bool startMenu = true;
    char mazeName[16] = {'\0'};
    bool nameEdit = false;
    bool fileError = false;
    bool newMazeButton = false;
    bool variableLinesMode = false;
    bool variableColumnsMode = false;
    Position newMazeSize = {0};
    bool drawMode = false;
    FILE *mazeIn = NULL;
    Maze maze = {0};

    Position sqSize, startPos;

    WalkedPath solvedPath = {0};
    bool solved = false;

    Position start;
    bool startButtonSelected = false;
    bool startSetd = false;

    Position end;
    bool endButtonSelected = false;
    bool endSetd = false;

    bool goSetd = false;
    bool skip = false;
    bool wentWrong = false;

    bool showBestMaze = false;
    bool showCleanMaze = false;

    InitWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "maze");
    SetTargetFPS(60);
    GuiSetStyle(DEFAULT, TEXT_SIZE, 20);
    GuiSetStyle(VALUEBOX, TEXT_ALIGNMENT, TEXT_ALIGN_RIGHT);

    while (startMenu && !WindowShouldClose()){
        Vector2 mousePos = GetMousePosition();
        BeginDrawing();
        ClearBackground(BLACK);
        if (fileError) DrawText("Invalid filename", MENU_WIDTH + BORDER_WIDTH, BORDER_HEIGHT*4,  BORDER_WIDTH*2, RED);

        if(!drawMode){
            if(GuiTextBox((Rectangle){BORDER_WIDTH, BORDER_HEIGHT*2, MENU_WIDTH - BORDER_WIDTH, BORDER_WIDTH*2}, mazeName, 16, nameEdit)) nameEdit = !nameEdit;
            if(GuiButton((Rectangle){BORDER_WIDTH, BORDER_HEIGHT*4, MENU_WIDTH - BORDER_WIDTH, BORDER_WIDTH*2}, "Load Maze")){
                newMazeButton = false;
                mazeIn = fopen(mazeName, "r");
                if (mazeIn == NULL) fileError = true;
                else{
                    maze = convertFileToMaze(mazeIn);
                    calcSizes(&maze, &startPos, &sqSize);
                    startMenu = false;
                }
            }
            if(GuiButton((Rectangle){BORDER_WIDTH, BORDER_HEIGHT*6, MENU_WIDTH - BORDER_WIDTH, BORDER_WIDTH*2}, "New Maze")){ newMazeButton = !newMazeButton; }

            if(newMazeButton){
                if(GuiValueBox((Rectangle){BORDER_WIDTH, BORDER_HEIGHT*8, MENU_WIDTH - BORDER_WIDTH, BORDER_WIDTH*2}, "Lines", &newMazeSize.y, 2, 99, variableLinesMode))
                    variableLinesMode = !variableLinesMode; 
                if(GuiValueBox((Rectangle){BORDER_WIDTH, BORDER_HEIGHT*10, MENU_WIDTH - BORDER_WIDTH, BORDER_WIDTH*2},"Columns",&newMazeSize.x,2,99,variableColumnsMode))
                    variableColumnsMode = !variableColumnsMode; 
                if (GuiButton((Rectangle){BORDER_WIDTH, BORDER_HEIGHT*12, MENU_WIDTH - BORDER_WIDTH, BORDER_WIDTH*2}, "Draw")){
                    maze = createMaze(&newMazeSize);
                    calcSizes(&maze, &startPos, &sqSize);
                    drawMode = true;
                }
            }
        }

        if(drawMode){
            drawMaze(&maze, &startPos, &sqSize, NORMAL_MAZE);
            if(GuiTextBox((Rectangle){BORDER_WIDTH, BORDER_HEIGHT*2, MENU_WIDTH - BORDER_WIDTH, BORDER_WIDTH*2}, mazeName, 16, nameEdit)) nameEdit = !nameEdit;
            if(GuiButton((Rectangle){BORDER_WIDTH, BORDER_HEIGHT*4, MENU_WIDTH - BORDER_WIDTH, BORDER_WIDTH*2}, "Save & Load")){
                mazeToFile(&maze, mazeName); 
                mazeIn = fopen(mazeName, "r");
                maze = convertFileToMaze(mazeIn);
                calcSizes(&maze, &startPos, &sqSize);
                startMenu = false;
            }

            if(GuiButton((Rectangle){BORDER_WIDTH, BORDER_HEIGHT*6, MENU_WIDTH - BORDER_WIDTH, BORDER_WIDTH*2}, "Reset")) drawMode = false;

            if(insideMaze(&mousePos, &startPos, &sqSize, &maze)){
                if (convertFromCursor(&start, &mousePos, &startPos, &sqSize, &maze)) {
                    SetMouseCursor(3);
                    printPosCursor(&mousePos, &start);
                    if (IsMouseButtonDown(MOUSE_RIGHT_BUTTON)) maze.maze[start.y][start.x] = WALL;
                }else {
                    SetMouseCursor(3);
                    printPosCursor(&mousePos, &start);
                    if (IsMouseButtonDown(MOUSE_LEFT_BUTTON)) maze.maze[start.y][start.x] = DEFAULT_FLOOR;
                }
            }
        }

        EndDrawing();
    }

    while (!WindowShouldClose()){
        Vector2 mousePos = GetMousePosition();

        if (!solved && startSetd && endSetd && goSetd){
            if (!solveMaze(&maze, &solvedPath, start, end, WALKED_FLOOR, &startPos, &sqSize, &skip)){
                goSetd = false;
                wentWrong = true;
                drawMaze(&maze, &startPos, &sqSize, CLEAN_MAZE);
            } else 
                solved = true;

            for(int i = 0; i < solvedPath.index; i++)
                maze.maze[solvedPath.walked[i].y][solvedPath.walked[i].x] = SOLVED_FLOOR;

            skip = false;
        }


        BeginDrawing();

        ClearBackground(BLACK);

        if(solved){
            if(showCleanMaze) drawMaze(&maze, &startPos, &sqSize, CLEAN_MAZE);
            else if(showBestMaze) drawMaze(&maze, &startPos, &sqSize, BEST_MAZE);
            else drawMaze(&maze, &startPos, &sqSize, NORMAL_MAZE);
        } else
            drawMaze(&maze, &startPos, &sqSize, NORMAL_MAZE);

        if (wentWrong)
            DrawText(" !! SOLUTION NOT FOUND !!\nCHOOSE OTHER POSITIONS", 
                    startPos.x, startPos.y + (WINDOW_HEIGHT/2) - BORDER_HEIGHT*2, BORDER_HEIGHT * 2, RED);

        if(GuiButton((Rectangle){BORDER_WIDTH, BORDER_HEIGHT*2, MENU_WIDTH - BORDER_WIDTH, BORDER_WIDTH*2}, "Start position") && !startButtonSelected){
            endButtonSelected = false;
            startButtonSelected = !startButtonSelected;
        }

        if(GuiButton((Rectangle){BORDER_WIDTH, BORDER_HEIGHT*6, MENU_WIDTH - BORDER_WIDTH, BORDER_WIDTH*2}, "End Position") && !endButtonSelected){
            startButtonSelected = false;
            endButtonSelected = !endButtonSelected;
        }


        if (insideMaze(&mousePos, &startPos, &sqSize, &maze) && (startButtonSelected || endButtonSelected)){
            SetMouseCursor(3);
            if (startButtonSelected){
                if (convertFromCursor(&start, &mousePos, &startPos, &sqSize, &maze)){;
                    printPosCursor(&mousePos, &start);
                    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)){
                        startButtonSelected = false;
                        startSetd = true;
                    }
                }
            }

            if (endButtonSelected){
                if (convertFromCursor(&end, &mousePos, &startPos, &sqSize, &maze)){;
                    printPosCursor(&mousePos, &end);
                    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)){
                        endButtonSelected = false;
                        endSetd = true;
                    }
                }
            }
        } else SetMouseCursor(1);

        if(startSetd){
            char startext[10];
            snprintf(startext, 10, "X:%2d Y:%2d", start.x, start.y);
            DrawText(startext, BORDER_WIDTH, BORDER_HEIGHT*4, BORDER_HEIGHT, RED);
        }

        if(endSetd){
            char entxt[10];
            snprintf(entxt, 10, "X:%2d Y:%2d", end.x, end.y);
            DrawText(entxt, BORDER_WIDTH, BORDER_HEIGHT*8, BORDER_HEIGHT, RED);
        }

        if(startSetd && endSetd && !solved){
            if (GuiButton((Rectangle){BORDER_WIDTH, BORDER_HEIGHT*10, MENU_WIDTH - BORDER_WIDTH, BORDER_WIDTH*2}, "Solve Maze")){
                goSetd = true;
                if(wentWrong){
                    resetMaze(&maze);
                    wentWrong = false;
                }
            }
        }

        if(solved){
            if(GuiCheckBox((Rectangle){BORDER_WIDTH, BORDER_HEIGHT*10, BORDER_WIDTH, BORDER_HEIGHT}, "Clear", &showCleanMaze))
                showBestMaze = false; 
            if(GuiCheckBox((Rectangle){BORDER_WIDTH, BORDER_HEIGHT*12, BORDER_WIDTH, BORDER_HEIGHT}, "Walk", &showBestMaze))
                showCleanMaze = false;
        }

        EndDrawing();
    }

    freeMaze(&maze);
    CloseWindow();
    return 0;
}

void mazeToFile(Maze *m, char *name)
{
    FILE *f = fopen(name, "w");
    fprintf(f, "%d\n%d\n", m->lines, m->columns);

    for(int i = 0; i < m->lines; i++){
        for(int j = 0; j < m->columns; j++){
            if(m->maze[i][j] == WALL) fputc('X', f);
            else fputc(' ', f);
        }fputc('\n', f);
    }

    fclose(f);
}

Maze createMaze(Position *size)
{
    Maze out = {0};
    out.lines= size->y;
    out.columns = size->x;

    out.maze = (int **)malloc(sizeof(int *)*out.lines);
    for (int i = 0; i < out.lines; i++){
        *(out.maze + i) = (int *)malloc(sizeof(int)*out.columns);
    }

    for (int i = 0; i < out.lines; i++){
        for(int j = 0; j < out.columns; j++){
            out.maze[i][j] = WALL;
        }
    }

    return out;
}

void resetMaze(Maze *m)
{
    for (int i = 0; i < m->lines; i++)
        for (int j = 0; j < m->columns; j++)
            if (m->maze[i][j] != WALL) m->maze[i][j] = DEFAULT_FLOOR;
}

void printPosCursor (Vector2 *mousePos, Position *pos)
{
    char position[12];
    snprintf(position, 12, "X: %d\n"
            "Y: %d\n", pos->x, pos->y);
    DrawText(position, mousePos->x + 5, mousePos->y + 5, BORDER_HEIGHT, ORANGE);
}

bool insideMaze (Vector2 *mousePos, Position *startPos, Position *sqSize, Maze *maze)
{
    if(mousePos->x > startPos->x && mousePos->y > startPos->y &&
            mousePos->y < (sqSize->y * maze->lines) + BORDER_HEIGHT &&
            mousePos->x < (sqSize->x * maze->columns) + MENU_WIDTH + BORDER_WIDTH){
        return true;
    }

    return false;
}

bool convertFromCursor(Position *pos, Vector2 *mousePos, Position *startPos, Position *sqSize, Maze *m)
{
    pos->x = (mousePos->x - MENU_WIDTH - BORDER_WIDTH) / sqSize->x;
    pos->y = (mousePos->y - BORDER_HEIGHT) / sqSize->y;

    if(m->maze[pos->y][pos->x] != WALL) return true;

    return false;
}

bool solveMaze (Maze *m, WalkedPath *path, Position start, Position end, int floorPass, Position *startPos, Position *sqSize, bool *skip)
{
    if(path->index == m->tiles) return false;

    if(!(*skip)){
        BeginDrawing();
        drawMaze(m, startPos , sqSize, NORMAL_MAZE);
        if (GuiButton((Rectangle){BORDER_WIDTH, BORDER_HEIGHT*10, MENU_WIDTH - BORDER_WIDTH, BORDER_WIDTH*2}, "Skip"))
            *skip = true;
        EndDrawing();
    }

    if(start.x < 0 || start.x >= m->columns || start.y < 0 || start.y >= m->lines){
        return false;
    }

    if(m->maze[start.y][start.x] != DEFAULT_FLOOR){
        return false;
    }

    m->maze[start.y][start.x] = floorPass;
    pushPosition(start, path);

    if(start.y == end.y && start.x == end.x) return true;

    if (solveMaze(m, path, (Position){start.x + 1, start.y}, end, floorPass + 1, startPos, sqSize, skip)) return true;
    if (solveMaze(m, path, (Position){start.x - 1, start.y}, end, floorPass + 1, startPos, sqSize, skip)) return true;
    if (solveMaze(m, path, (Position){start.x, start.y + 1}, end, floorPass + 1, startPos, sqSize, skip)) return true;
    if (solveMaze(m, path, (Position){start.x, start.y - 1}, end, floorPass + 1, startPos, sqSize, skip)) return true;

    popPosition(path);
    return false;
}

void popPosition(WalkedPath *path)
{
    if(path->index == 0) return;

    path->index--;
}

void pushPosition(Position start, WalkedPath *path)
{
    if(path->capacity == 0){
        path->walked = (Position *)malloc(sizeof(Position *));
        path->capacity = 1;
    }
    if(path->capacity <= path->index){
        path->capacity *= 2;
        path->walked = (Position *)realloc(path->walked, sizeof(Position *)*path->capacity);
    }

    path->walked[path->index++]= start;
}

void calcSizes (Maze *m, Position *startPos, Position *sqSize)
{
    startPos->x = MENU_WIDTH + BORDER_WIDTH;
    startPos->y = BORDER_HEIGHT;

    sqSize->x = (float)(WINDOW_WIDTH - BORDER_WIDTH - startPos->x) / m->columns;
    sqSize->y = (float)(WINDOW_HEIGHT - BORDER_HEIGHT - startPos->y) / m->lines;
}

void drawMaze (Maze *m, Position *startPos, Position *sqSize, int mazeType)
{
    for (int i = 0; i < (m->lines); i++){
        for (int j = 0; j < (m->columns); j++){
            if (m->maze[i][j] == WALL)
                DrawRectangle(startPos->x + sqSize->x*j, startPos->y + sqSize->y*i,
<<<<<<< HEAD
                        sqSize->x + 1, sqSize->y + 1, DARKBROWN);

            else if (m->maze[i][j] == DEFAULT_FLOOR)
                DrawRectangle(startPos->x + sqSize->x*j, startPos->y + sqSize->y*i,
                        sqSize->x + 1, sqSize->y + 1, GRAY);

            else if (m->maze[i][j] == SOLVED_FLOOR && mazeType != CLEAN_MAZE)
                DrawRectangle(startPos->x + sqSize->x*j, startPos->y + sqSize->y*i,
                        sqSize->x + 1, sqSize->y + 1, VIOLET);

            else if (m->maze[i][j] > DEFAULT_FLOOR && mazeType != CLEAN_MAZE && mazeType != BEST_MAZE)
                DrawRectangle(startPos->x + sqSize->x*j, startPos->y + sqSize->y*i,
                        sqSize->x + 1, sqSize->y + 1, (Color){0, 255, 0, MIN(10 + m->maze[i][j] * 2, 255)});

            else if (m->maze[i][j] > WALL && (mazeType == CLEAN_MAZE || mazeType == BEST_MAZE))
                DrawRectangle(startPos->x + sqSize->x*j, startPos->y + sqSize->y*i,
                        sqSize->x + 1, sqSize->y + 1, GRAY);
=======
                        sqSize->x - 0, sqSize->y - 0, DARKBROWN);

            else if (m->maze[i][j] == DEFAULT_FLOOR)
                DrawRectangle(startPos->x + sqSize->x*j, startPos->y + sqSize->y*i,
                        sqSize->x - 0, sqSize->y - 0, GRAY);

            else if (m->maze[i][j] == SOLVED_FLOOR && mazeType != CLEAN_MAZE)
                DrawRectangle(startPos->x + sqSize->x*j, startPos->y + sqSize->y*i,
                        sqSize->x - 0, sqSize->y - 0, VIOLET);

            else if (m->maze[i][j] > DEFAULT_FLOOR && mazeType != CLEAN_MAZE && mazeType != BEST_MAZE)
                DrawRectangle(startPos->x + sqSize->x*j, startPos->y + sqSize->y*i,
                        sqSize->x - 0, sqSize->y - 0, (Color){0, 255, 0, MIN(10 + m->maze[i][j] * 2, 255)});

            else if (m->maze[i][j] > WALL && (mazeType == CLEAN_MAZE || mazeType == BEST_MAZE))
                DrawRectangle(startPos->x + sqSize->x*j, startPos->y + sqSize->y*i,
                        sqSize->x - 0, sqSize->y - 0, GRAY);
>>>>>>> windows
        }
    }
}

Maze convertFileToMaze(FILE *f)
{
    Maze out = {0};
    fscanf(f, "%d%d", &out.lines, &out.columns);

    /*This is wasteful but it's easier to understand*/
    out.maze = (int **)malloc(sizeof(int *)*out.lines);
    for (int i = 0; i < out.lines; i++){
        *(out.maze + i) = (int *)malloc(sizeof(int)*out.columns);
    }

    char ch;
    for (int i = 0; i < out.lines; i++){
        for(int j = 0; j < out.columns; j++){
            ch = getc(f);
            if (ch == '\n') ch = getc(f);
            if (ch == 'X') out.maze[i][j] = WALL;
            if (ch == ' '){
                out.maze[i][j] = DEFAULT_FLOOR;
                out.tiles++;
            }
        }
    }

    fclose(f);
    return out;
}

void freeMaze(Maze *m)
{
    for(int i = 0; i < m->lines; i++){
        free(m->maze[i]);
    }

    free(m->maze);
}
