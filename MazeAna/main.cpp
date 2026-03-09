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
int Dist[STAGE_H][STAGE_W];
struct Pos { int x, y; };
Pos Parent[STAGE_H][STAGE_W]; // 最短ルート特定用：どのマスから来たか
std::vector<Pos> Route;       // 最短ルートの座標リスト

std::queue<Pos> SearchQue;
bool GoalFound = false;
int PlayerRouteIdx = -1;      // 動くマスの現在のルート内インデックス
int MoveCounter = 0;          // 移動速度調整用のカウンタ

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
            Parent[y][x] = { -1, -1 };
        }
    }
    CreateMaze(1, 1);
    Map[1][1] = START;
    Map[STAGE_H - 2][STAGE_W - 2] = GOAL;

    while (!SearchQue.empty()) SearchQue.pop();
    SearchQue.push({ 1, 1 });
    Dist[1][1] = 0;
    GoalFound = false;
    Route.clear();
    PlayerRouteIdx = -1;
}

// ゴールからスタートへ遡ってルートを作成
void BuildRoute() {
    Pos curr = { STAGE_W - 2, STAGE_H - 2 }; // ゴール地点
    while (curr.x != -1) {
        Route.push_back(curr);
        curr = Parent[curr.y][curr.x];
    }
    std::reverse(Route.begin(), Route.end()); // スタート→ゴールの順にする
    PlayerRouteIdx = 0;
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

        // --- 探索フェーズ ---
        if (!SearchQue.empty() && !GoalFound) {
            for (int step = 0; step < 5; step++) {
                if (SearchQue.empty()) break;
                Pos current = SearchQue.front();
                SearchQue.pop();

                if (Map[current.y][current.x] == GOAL) {
                    GoalFound = true;
                    BuildRoute();
                    break;
                }

                int dx[] = { 0, 0, 1, -1 }, dy[] = { 1, -1, 0, 0 };
                for (int i = 0; i < 4; i++) {
                    int nx = current.x + dx[i], ny = current.y + dy[i];
                    if (Map[ny][nx] != WALL && Dist[ny][nx] == -1) {
                        Dist[ny][nx] = Dist[current.y][current.x] + 1;
                        Parent[ny][nx] = current; // 親を記録
                        SearchQue.push({ nx, ny });
                    }
                }
            }
        }

        // --- 移動アニメーションフェーズ ---
        if (GoalFound && PlayerRouteIdx != -1 && PlayerRouteIdx < Route.size()) {
            MoveCounter++;
            if (MoveCounter > 20) { // 2フレームごとに1マス移動
                PlayerRouteIdx++;
                MoveCounter = 0;
            }
        }

        // --- 描画 ---
        for (int y = 0; y < STAGE_H; y++) {
            for (int x = 0; x < STAGE_W; x++) {
                unsigned int color = GetColor(139, 69, 19); // 壁
                if (Map[y][x] != WALL) color = GetColor(220, 220, 220); // 通路

                // 探索中/探索済みの色
                if (Dist[y][x] != -1 && Map[y][x] == PATH) color = GetColor(255, 200, 200);

                // スタートとゴール
                if (Map[y][x] == START) color = GetColor(50, 205, 50);
                if (Map[y][x] == GOAL) color = GetColor(255, 69, 0);

                DrawBox(x * CHIP_SIZE, y * CHIP_SIZE, (x + 1) * CHIP_SIZE - 1, (y + 1) * CHIP_SIZE - 1, color, TRUE);
            }
        }

        // 最短ルートを細い線で描画
        for (size_t i = 0; i < Route.size(); i++) {
            DrawBox(Route[i].x * CHIP_SIZE + 4, Route[i].y * CHIP_SIZE + 4,
                (Route[i].x + 1) * CHIP_SIZE - 5, (Route[i].y + 1) * CHIP_SIZE - 5,
                GetColor(255, 255, 0), TRUE); // 黄色の細い道
        }

        // 動くマス（プレイヤー）
        if (PlayerRouteIdx != -1 && PlayerRouteIdx < Route.size()) {
            DrawBox(Route[PlayerRouteIdx].x * CHIP_SIZE, Route[PlayerRouteIdx].y * CHIP_SIZE,
                (Route[PlayerRouteIdx].x + 1) * CHIP_SIZE - 1, (Route[PlayerRouteIdx].y + 1) * CHIP_SIZE - 1,
                GetColor(0, 0, 0), TRUE); // 深い空色
        }

        if (GoalFound && PlayerRouteIdx >= Route.size() - 1) {
            SetFontSize(80);
            DrawString(SCREEN_W / 2 - 100, SCREEN_H / 2 - 40, "GOAL!", GetColor(255, 255, 255));
        }

        ScreenFlip();
    }
    DxLib_End();
    return 0;
}