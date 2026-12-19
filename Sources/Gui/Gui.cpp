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

// 물 : 파란 칸 + 물결 두 줄
void drawWater(int px, int py) {
    DrawRectangle(px, py, CELL, CELL, {90, 160, 220, 255});
    Color wave = {190, 225, 250, 255};
    for (int i = 0; i < 2; i++) {
        float wy = py + 14 + i * 14;
        DrawLineEx({(float)px + 6, wy}, {(float)px + 18, wy - 4}, 2, wave);
        DrawLineEx({(float)px + 18, wy - 4}, {(float)px + 32, wy}, 2, wave);
    }
}

// 나무 : 갈색 줄기 + 짙은 초록 잎 (칸 위쪽에 그려서 동물과 겹쳐도 보이게)
void drawTree(int px, int py) {
    DrawRectangle(px + CELL / 2 - 3, py + 14, 6, 14, {110, 75, 40, 255});
    DrawCircle(px + CELL / 2, py + 12, 11, {40, 110, 50, 255});
    DrawCircle(px + CELL / 2 - 7, py + 16, 7, {50, 125, 55, 255});
    DrawCircle(px + CELL / 2 + 7, py + 16, 7, {50, 125, 55, 255});
}

// 토끼 굴 : 흙 둔덕 + 어두운 구멍
void drawBurrow(int px, int py) {
    DrawEllipse(px + CELL / 2, py + CELL - 12, 15, 9, {150, 110, 70, 255});
    DrawEllipse(px + CELL / 2, py + CELL - 11, 10, 6, {60, 40, 25, 255});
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
void drawWorld(World& world, int turn, bool paused, bool asking) {
    ClearBackground(SOIL);
    for (int y = 0; y < HEIGHT; y++) {
        for (int x = 0; x < WIDTH; x++) {
            int px = x * CELL;
            int py = y * CELL;

            // 바닥 (물 / 풀) -> 그 위에 나무·굴 -> 동물은 맨 마지막에 그린다
            if (world.terrain[y][x] == WATER) drawWater(px, py);
            else if (world.grass[y][x]) drawGrass(px, py);
            if (world.terrain[y][x] == TREE) drawTree(px, py);
            if (world.terrain[y][x] == BURROW) drawBurrow(px, py);
            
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
             (int)world.foxes.size(), youngFoxes, turn >= world.maxTurns ? "    [END]" : (paused ? "    [PAUSED]" : "")), 12, by + 12, 20, RAYWHITE);
    if (asking) {
        DrawText("DROUGHT?   Y: half of the water dries up   N: no", 12, by + 42, 16, YELLOW);
    }
    else if (world.dryLeft > 0) {
        DrawText(TextFormat("DRY SEASON : grass does not grow for %d more turns", world.dryLeft), 12, by + 42, 16, ORANGE);
    }
    else {
        DrawText("Small = young   |   SPACE: pause   UP/DOWN: speed   G: graph   ESC: quit", 12, by + 42, 16, LIGHTGRAY);
    }
}

// ---------- 기능5 : 개체 수 그래프와 통계 ----------
const int GX = 60;                      // 그래프 왼쪽
const int GY = 90;                      // 그래프 위쪽
const int GW = WIDTH * CELL - 100;      // 그래프 너비
const int GH = HEIGHT * CELL - 150;     // 그래프 높이

// 기록 하나를 꺾은선으로 그린다 (가로 = 턴, 세로 = 개체 수)
void drawLog(const vector<int>& log, int maxCount, int turns, Color c) {
    for (int i = 1; i < (int)log.size(); i++) {
        Vector2 a = {GX + (float)i * GW / turns, GY + GH - (float)log[i - 1] * GH / maxCount};
        Vector2 b = {GX + (float)(i + 1) * GW / turns, GY + GH - (float)log[i] * GH / maxCount};
        DrawLineEx(a, b, 2, c);
    }
}

// 최대, 평균, 0마리였던 턴 수를 계산해서 한 줄로 쓴다
void drawStats(const vector<int>& log, const char* name, int y, Color c) {
    int maxCount = 0, sum = 0, zeroTurns = 0;
    for (int i = 0; i < (int)log.size(); i++) {
        if (log[i] > maxCount) maxCount = log[i];
        sum += log[i];
        if (log[i] == 0) zeroTurns++;      // 0마리였던 턴 (외부 유입으로 다시 생길 수 있어서 턴 수를 센다)
    }
    float avg = log.empty() ? 0 : (float)sum / log.size();
    if (zeroTurns > 0) DrawText(TextFormat("%s   max %d   avg %.1f   none for %d turns", name, maxCount, avg, zeroTurns), 20, y, 20, c);
    else DrawText(TextFormat("%s   max %d   avg %.1f   always alive", name, maxCount, avg), 20, y, 20, c);
}

// 격자 자리에 흰 판을 깔고 그래프와 통계를 그린다
void drawGraph(World& world) {
    DrawRectangle(0, 0, WIDTH * CELL, HEIGHT * CELL, RAYWHITE);

    int maxCount = 1;       // 세로축 맨 위 값 (0으로 나누지 않게 1부터)
    for (int n : world.rabbitLog) if (n > maxCount) maxCount = n;
    for (int n : world.foxLog) if (n > maxCount) maxCount = n;

    DrawLine(GX, GY, GX, GY + GH, DARKGRAY);                    // 세로축
    DrawLine(GX, GY + GH, GX + GW, GY + GH, DARKGRAY);          // 가로축
    DrawText(TextFormat("%d", maxCount), 20, GY - 8, 16, DARKGRAY);
    DrawText("0", 40, GY + GH - 8, 16, DARKGRAY);
    DrawText(TextFormat("turn %d", world.maxTurns), GX + GW - 60, GY + GH + 8, 16, DARKGRAY);

    // 가뭄이 일어난 턴에 파란 세로선 (가뭄 뒤 개체 수가 어떻게 바뀌는지 보기 쉽게)
    Color droughtColor = {90, 160, 220, 255};
    for (int t : world.droughtTurns) {
        float x = GX + (float)t * GW / world.maxTurns;
        DrawLineEx({x, (float)GY}, {x, (float)(GY + GH)}, 2, droughtColor);
        DrawText("drought", x - 28, GY - 20, 16, droughtColor);
    }

    Color rabbitColor = {90, 90, 90, 255};
    Color foxColor = {232, 120, 40, 255};
    drawLog(world.rabbitLog, maxCount, world.maxTurns, rabbitColor);
    drawLog(world.foxLog, maxCount, world.maxTurns, foxColor);
    drawStats(world.rabbitLog, "Rabbits", 20, rabbitColor);
    drawStats(world.foxLog, "Foxes", 48, foxColor);
}

void runGui(World& world) {
    SetTraceLogLevel(LOG_WARNING);              // raylib 안내 메시지 줄이기
    SetConfigFlags(FLAG_WINDOW_HIGHDPI);        // 화면 배율(125%, 150% 등)에 맞추기
    InitWindow(WIDTH * CELL, HEIGHT * CELL + BAR, "Ecosystem Simulator");
    SetTargetFPS(60);                           // 1초에 60번 화면 갱신

    int turn = 0;
    float timer = 0;          // 지난 턴 이후 흐른 시간(초)
    float interval = 0.3f;    // 몇 초마다 한 턴 진행할지
    bool paused = false;
    bool asking = false;      // 가뭄을 일으킬지 묻는 중인지 (답할 때까지 턴이 멈춘다)
    bool showGraph = false;   // G 키로 그래프 보기 / 끄기

    while (!WindowShouldClose()) {              // ESC 나 X 버튼을 누를 때까지
        // 1) 키 입력
        if (IsKeyPressed(KEY_SPACE)) paused = !paused;
        if (IsKeyPressed(KEY_G)) showGraph = !showGraph;        
        if (IsKeyPressed(KEY_UP) && interval > 0.05f) interval /= 1.5f;    // 빠르게
        if (IsKeyPressed(KEY_DOWN) && interval < 2.0f) interval *= 1.5f;   // 느리게
          // 가뭄 일으키기
        if (asking && IsKeyPressed(KEY_Y)) {
            world.drought();
            asking = false;
        }
          // 가뭄 없이 계속
        if (asking && IsKeyPressed(KEY_N)) {
            asking = false;
        }

        // 2) 시간이 interval 만큼 지나면 한 턴 진행
        timer += GetFrameTime();
          // 턴 진행 조건
        if (!paused && !asking && turn < world.maxTurns && timer >= interval) {
            timer = 0;
            world.step();
            turn++;
            if (turn % DROUGHT_EVERY == 0 && turn < world.maxTurns) {
                // DROUGHT_EVERY 턴마다 멈추고 물어본다
                asking = true;
            }
        }

        // 3) 그리기
        BeginDrawing();
        drawWorld(world, turn, paused, asking);
        if (showGraph) drawGraph(world);        // 상태줄은 그대로 두고 격자 자리에 그래프        
        EndDrawing();
    }
    CloseWindow();
}