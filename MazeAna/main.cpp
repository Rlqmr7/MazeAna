#include "DxLib.h"
#include <vector>
#include <ctime>
#include <algorithm>
#include <queue>

const int STAGE_W = 51;
const int STAGE_H = 39;
const int CHIP_SIZE = 16;
const int SCREEN_W = STAGE_W * CHIP_SIZE;
const int SCREEN_H = STAGE_H * CHIP_SIZE;

enum CellType { WALL, PATH, START, GOAL };
int Map[STAGE_H][STAGE_W];
int Dist[STAGE_H][STAGE_W]; // スタートからの距離（-1は未探索）

struct Pos { int x, y; };
std::queue<Pos> SearchQue; // ダイクストラ用キュー
bool GoalFound = false;

// 迷路生成（穴掘り法）
void CreateMaze(int x, int y) {
    int dx[] = { 0, 0, 1, -1 }, dy[] = { 1, -1, 0, 0 };
    int dir[] = { 0, 1, 2, 3 };
    for (int i = 0; i < 4; i++) std::swap(dir[i], dir[rand() % 4]);

    for (int i = 0; i < 4; i++) {
        int nx = x + dx[dir[i]] * 2, ny = y + dy[dir[i]] * 2;
        if (nx > 0 && nx < STAGE_W - 1 && ny > 0 && ny < STAGE_H - 1 && Map[ny][nx] == WALL) {
            Map[y + dy[dir[i]]][x + dx[dir[i]]] = PATH;
            Map[ny][nx] = PATH;
            CreateMaze(nx, ny);
        }
    }
}

void InitSimulation() {
    for (int y = 0; y < STAGE_H; y++) {
        for (int x = 0; x < STAGE_W; x++) {
            Map[y][x] = WALL;
            Dist[y][x] = -1;
        }
    }
    CreateMaze(1, 1);
    Map[1][1] = START;
    Map[STAGE_H - 2][STAGE_W - 2] = GOAL;

    while (!SearchQue.empty()) SearchQue.pop();
    SearchQue.push({ 1, 1 });
    Dist[1][1] = 0;
    GoalFound = false;
}

int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int) {
    ChangeWindowMode(TRUE);
    SetGraphMode(SCREEN_W, SCREEN_H, 32);
    if (DxLib_Init() == -1) return -1;
    srand((unsigned int)time(NULL));

    InitSimulation();

    while (ProcessMessage() == 0) {
        ClearDrawScreen();
        if (CheckHitKey(KEY_INPUT_ESCAPE)) break;
        if (CheckHitKey(KEY_INPUT_R)) InitSimulation();

        // --- ダイクストラ法 1ステップ更新 ---
        if (!SearchQue.empty() && !GoalFound) {
            // 1フレームに数マス進めると視覚的にちょうど良い（1にするとゆっくり）
            for (int step = 0; step < 1; step++) {
                if (SearchQue.empty()) break;
                Pos current = SearchQue.front();
                SearchQue.pop();

                if (Map[current.y][current.x] == GOAL) {
                    GoalFound = true;
                    break;
                }

                int dx[] = { 0, 0, 1, -1 }, dy[] = { 1, -1, 0, 0 };
                for (int i = 0; i < 4; i++) {
                    int nx = current.x + dx[i], ny = current.y + dy[i];
                    if (Map[ny][nx] != WALL && Dist[ny][nx] == -1) {
                        Dist[ny][nx] = Dist[current.y][current.x] + 1;
                        SearchQue.push({ nx, ny });
                    }
                }
            }
        }

        // --- 描画処理 ---
        for (int y = 0; y < STAGE_H; y++) {
            for (int x = 0; x < STAGE_W; x++) {
                unsigned int color;
                switch (Map[y][x]) {
                case WALL:  color = GetColor(139, 69, 19); break;
                case START: color = GetColor(50, 205, 50); break;
                case GOAL:  color = GetColor(255, 69, 0); break;
                default:    color = GetColor(220, 220, 220); break;
                }

                // 探索済みの道を薄い赤で塗る（スタートとゴール以外）
                if (Dist[y][x] != -1 && Map[y][x] == PATH) {
                    color = GetColor(255, 180, 180);
                }

                DrawBox(x * CHIP_SIZE, y * CHIP_SIZE, (x + 1) * CHIP_SIZE - 1, (y + 1) * CHIP_SIZE - 1, color, TRUE);
            }
        }

        if (GoalFound) {
            // 中央に大きくテキスト表示
            SetFontSize(80);
            DrawString(SCREEN_W / 2 - 100, SCREEN_H / 2 - 40, "GOAL!", GetColor(255, 255, 0));
            SetFontSize(16); // 元に戻す
            DrawString(10, 10, "Press 'R' to Restart", GetColor(0, 0, 0));
        }

        ScreenFlip();
    }
    DxLib_End();
    return 0;
}