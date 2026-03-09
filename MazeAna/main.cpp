#include "DxLib.h"
#include <vector>
#include <ctime>
#include <algorithm>

// === 定数定義 ===
// 迷路のサイズ（必ず「奇数」にすること）
const int STAGE_W = 51;
const int STAGE_H = 39;
// 1ブロックの描画サイズ（ピクセル）
const int CHIP_SIZE = 16;

// 画面解像度の計算
const int SCREEN_W = STAGE_W * CHIP_SIZE;
const int SCREEN_H = STAGE_H * CHIP_SIZE;

// セルの状態
enum CellType {
    WALL,       // 壁
    PATH,       // 通路
    START,      // スタート地点
    GOAL        // ゴール地点
};

// 迷路データを保持する二次元配列
int Map[STAGE_H][STAGE_W];

// === 迷路生成関数（穴掘り法） ===
void CreateMaze(int x, int y) {
    // 掘り進める4方向（上下左右）の相対座標
    int dx[] = { 0, 0, 1, -1 };
    int dy[] = { 1, -1, 0, 0 };

    // 方向をシャッフルするための配列
    int dir[] = { 0, 1, 2, 3 };
    for (int i = 0; i < 4; i++) {
        int r = rand() % 4;
        std::swap(dir[i], dir[r]);
    }

    // シャッフルされた順に4方向を試す
    for (int i = 0; i < 4; i++) {
        // 2マス先（nx, ny）が掘れるか確認
        int nx = x + dx[dir[i]] * 2;
        int ny = y + dy[dir[i]] * 2;

        // マップの範囲内かチェック
        if (nx > 0 && nx < STAGE_W - 1 && ny > 0 && ny < STAGE_H - 1) {
            // 2マス先がまだ「壁」なら、道にする
            if (Map[ny][nx] == WALL) {
                // 1マス先（間）を道にする
                Map[y + dy[dir[i]]][x + dx[dir[i]]] = PATH;
                // 2マス先を道にする
                Map[ny][nx] = PATH;
                // 新しい地点から再帰的に掘る
                CreateMaze(nx, ny);
            }
        }
    }
}

// === メイン関数 ===
int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int) {
    // ウインドウモードで起動
    ChangeWindowMode(TRUE);
    // 画面解像度を設定
    SetGraphMode(SCREEN_W, SCREEN_H, 32);
    // ウインドウタイトル
    SetWindowText("Random Maze Generator (VisualStudio + DxLib)");

    // DxLibの初期化
    if (DxLib_Init() == -1) return -1;

    // 乱数のシードを現在時刻で初期化
    srand((unsigned int)time(NULL));

    // --- 迷路生成処理 ---
restart:
    // 1. すべて「壁」で初期化
    for (int y = 0; y < STAGE_H; y++) {
        for (int x = 0; x < STAGE_W; x++) {
            Map[y][x] = WALL;
        }
    }

    // 2. 穴掘り開始 (1, 1) から
    // 左上を最初の道にする
    Map[1][1] = PATH;
    CreateMaze(1, 1);

    // 3. スタートとゴールを設定
    // 左上 (1, 1) がスタート
    Map[1][1] = START;
    // 右下 (W-2, H-2) がゴール（必ず奇数の場所になる）
    Map[STAGE_H - 2][STAGE_W - 2] = GOAL;


    // --- メインループ ---
    while (ProcessMessage() == 0) {
        // 画面をクリア
        ClearDrawScreen();

        // ESCキーで終了
        if (CheckHitKey(KEY_INPUT_ESCAPE) == 1) break;
        // Rキーで迷路を再生成
        if (CheckHitKey(KEY_INPUT_R) == 1) goto restart;

        // --- 描画処理 ---
        for (int y = 0; y < STAGE_H; y++) {
            for (int x = 0; x < STAGE_W; x++) {
                unsigned int color;

                // セルのタイプに合わせて色を選択
                switch (Map[y][x]) {
                case WALL:
                    color = GetColor(139, 69, 19); // 壁：茶色 (SaddleBrown)
                    break;
                case PATH:
                    color = GetColor(220, 220, 220); // 通路：薄グレー (Gainsboro)
                    break;
                case START:
                    color = GetColor(50, 205, 50); // スタート：緑 (LimeGreen)
                    break;
                case GOAL:
                    color = GetColor(255, 69, 0); // ゴール：赤 (OrangeRed)
                    break;
                default:
                    color = GetColor(0, 0, 0); // その他（通常はない）
                    break;
                }

                // ブロック（四角形）を描画
                // 少しだけ隙間（-1）を開けるとブロック感が出る
                DrawBox(x * CHIP_SIZE, y * CHIP_SIZE,
                    (x + 1) * CHIP_SIZE - 1, (y + 1) * CHIP_SIZE - 1,
                    color, TRUE);
            }
        }

        // 画面の更新
        ScreenFlip();
    }

    // DxLibの終了処理
    DxLib_End();
    return 0;
}