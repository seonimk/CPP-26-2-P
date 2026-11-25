// 그래픽 창(raylib)으로 생태계를 그리는 코드
// 시뮬레이션 규칙(World, Rabbit, Fox)은 건드리지 않고 "보여주는 일"만 한다
#include "raylib.h"
#include "Gui.h"
#include "../World/World.h"
#include "../Rabbit/Rabbit.h"
#include "../Fox/Fox.h"

const int CELL = 40;    // 한 칸 크기(픽셀)
const int BAR = 72;     // 아래 상태 표시줄 높이

const Color SOIL = {196, 168, 120, 255};       // 흙
const Color GRASS_BG = {170, 206, 120, 255};   // 풀이 있는 칸 바탕
const Color LEAF = {70, 140, 60, 255};         // 풀잎
const Color GRID = {150, 130, 95, 255};        // 격자 선

// 풀 : 연두색 바탕 + 풀잎 3개
void drawGrass(int px, int py) {
    DrawRectangle(px, py, CELL, CELL, GRASS_BG);
    for (int i = 0; i < 3; i++) {
        float bx = px + 10 + i * 10;
        float by = py + CELL - 8;
        DrawTriangle({bx - 4, by}, {bx + 4, by}, {bx + (i - 1) * 3.0f, by - 16}, LEAF);
    }
}

// 토끼 : 흰 얼굴 + 긴 귀. size 는 크기 비율 (1.0 = 보통)
void drawRabbit(int px, int py, float size) {
    float cx = px + CELL / 2.0f;
    float cy = py + CELL / 2.0f + 4 * size;
    float r = CELL * 0.30f * size;
    Color fur = {248, 248, 248, 255};
    Color pink = {240, 170, 185, 255};
    DrawEllipse(cx - r * 0.45f, cy - r * 1.35f, r * 0.28f, r * 0.75f, fur);     // 왼쪽 귀
    DrawEllipse(cx + r * 0.45f, cy - r * 1.35f, r * 0.28f, r * 0.75f, fur);     // 오른쪽 귀
    DrawEllipse(cx - r * 0.45f, cy - r * 1.35f, r * 0.13f, r * 0.55f, pink);
    DrawEllipse(cx + r * 0.45f, cy - r * 1.35f, r * 0.13f, r * 0.55f, pink);
    DrawCircleV({cx, cy}, r, fur);                                              // 얼굴
    DrawCircleLines(cx, cy, r, {120, 120, 120, 255});
    DrawCircleV({cx - r * 0.35f, cy - r * 0.15f}, r * 0.12f, BLACK);            // 눈
    DrawCircleV({cx + r * 0.35f, cy - r * 0.15f}, r * 0.12f, BLACK);
    DrawCircleV({cx, cy + r * 0.2f}, r * 0.1f, pink);                           // 코
}

// 여우 : 주황 얼굴 + 뾰족한 귀 + 흰 주둥이
void drawFox(int px, int py, float size) {
    float cx = px + CELL / 2.0f;
    float cy = py + CELL / 2.0f + 3 * size;
    float r = CELL * 0.34f * size;
    Color orange = {232, 120, 40, 255};
    Color dark = {120, 60, 20, 255};
    DrawTriangle({cx - r, cy - r * 0.3f}, {cx - r * 0.2f, cy - r * 0.6f}, {cx - r * 0.8f, cy - r * 1.4f}, orange);
    DrawTriangle({cx + r * 0.2f, cy - r * 0.6f}, {cx + r, cy - r * 0.3f}, {cx + r * 0.8f, cy - r * 1.4f}, orange);
    DrawCircleV({cx, cy}, r, orange);
    DrawEllipse(cx, cy + r * 0.45f, r * 0.55f, r * 0.4f, RAYWHITE);            // 주둥이
    DrawCircleV({cx - r * 0.38f, cy - r * 0.15f}, r * 0.12f, BLACK);
    DrawCircleV({cx + r * 0.38f, cy - r * 0.15f}, r * 0.12f, BLACK);
    DrawCircleV({cx, cy + r * 0.3f}, r * 0.12f, dark);                          // 코
}

// 격자, 동물, 상태 표시줄을 한 화면 그린다
void drawWorld(World& world, int turn, bool paused) {
    ClearBackground(SOIL);
    for (int y = 0; y < HEIGHT; y++) {
        for (int x = 0; x < WIDTH; x++) {
            int px = x * CELL;
            int py = y * CELL;
            if (world.grass[y][x]) drawGrass(px, py);
            DrawRectangleLines(px, py, CELL, CELL, GRID);
        }
    }
    // 새끼는 0.6배 크기로 작게 그린다
    int youngRabbits = 0, youngFoxes = 0;

    for (Rabbit* r : world.rabbits) {
        drawRabbit(r->x * CELL, r->y * CELL, r->isAdult() ? 1.0f : 0.6f);
        if (!r -> isAdult()) youngRabbits++;
    }

    for (Fox* f : world.foxes) {
        drawFox(f->x * CELL, f->y * CELL, f->isAdult() ? 1.0f : 0.6f);
        if (!f -> isAdult()) youngFoxes++;
    }

    int by = HEIGHT * CELL;
    DrawRectangle(0, by, WIDTH * CELL, BAR, {40, 40, 40, 255});
    DrawText(TextFormat("Turn %d    Rabbits %d (young %d)    Foxes %d (young %d)%s", turn, (int)world.rabbits.size(), youngRabbits,
             (int)world.foxes.size(), youngFoxes, turn >= MAX_TURNS ? "    [END]" : (paused ? "    [PAUSED]" : "")), 12, by + 12, 20, RAYWHITE);
    DrawText("Small = young   |   SPACE: pause   UP/DOWN: speed   ESC: quit", 12, by + 42, 16, LIGHTGRAY);
}

void runGui(World& world) {
    SetTraceLogLevel(LOG_WARNING);              // raylib 안내 메시지 줄이기
    SetConfigFlags(FLAG_WINDOW_HIGHDPI);        // 화면 배율(125%, 150% 등)에 맞추기
    InitWindow(WIDTH * CELL, HEIGHT * CELL + BAR, "Ecosystem Simulator");
    SetTargetFPS(60);                           // 1초에 60번 화면 갱신

    int turn = 0;
    float timer = 0;        // 지난 턴 이후 흐른 시간(초)
    float interval = 0.3f;  // 몇 초마다 한 턴 진행할지
    bool paused = false;

    while (!WindowShouldClose()) {              // ESC 나 X 버튼을 누를 때까지
        // 1) 키 입력
        if (IsKeyPressed(KEY_SPACE)) paused = !paused;
        if (IsKeyPressed(KEY_UP) && interval > 0.05f) interval /= 1.5f;    // 빠르게
        if (IsKeyPressed(KEY_DOWN) && interval < 2.0f) interval *= 1.5f;   // 느리게

        // 2) 시간이 interval 만큼 지나면 한 턴 진행
        timer += GetFrameTime();
        if (!paused && turn < MAX_TURNS && timer >= interval) {
            timer = 0;
            world.step();
            turn++;
        }

        // 3) 그리기
        BeginDrawing();
        drawWorld(world, turn, paused);
        EndDrawing();
    }
    CloseWindow();
}