// 생태계 시뮬레이터 규칙 테스트
#include <iostream>
#include <string>
#include <cstdlib>
#include <windows.h>
#include "../World/World.h"
#include "../Rabbit/Rabbit.h"
#include "../Fox/Fox.h"
using namespace std;

int passed = 0;
int failed = 0;

// 조건이 참이면 PASS, 거짓이면 FAIL 을 출력하고 개수를 센다
void check(bool condition, string name) {
    if (condition) {
        cout << "[PASS] " << name << endl;
        passed++;
    }
    else {
        cout << "[FAIL] " << name << endl;
        failed++;
    }
}

// 격자의 풀을 모두 없앤다 (먹이 영향 없이 규칙만 시험하기 위해)
void clearGrass(World& world) {
    for (int y = 0; y < HEIGHT; y++)
        for (int x = 0; x < WIDTH; x++)
            world.grass[y][x] = false;
}

// 격자의 풀을 모두 채운다
void fillGrass(World& world) {
    for (int y = 0; y < HEIGHT; y++)
        for (int x = 0; x < WIDTH; x++)
            world.grass[y][x] = true;
}

// ---------- 기능 1 : 생태계 환경 ----------
void testGrassRegrow() {
    World world;
    clearGrass(world);
    for (int i = 0; i < 30; i++)
        world.regrowGrass();
    int count = 0;
    for (int y = 0; y < HEIGHT; y++)
        for (int x = 0; x < WIDTH; x++)
            if (world.grass[y][x]) count++;
    check(count > 0, "풀 재생: 풀이 없는 땅에 시간이 지나면 풀이 다시 자란다");
}

// ---------- 기능 2 : 토끼 ----------
void testAddRabbits() {
    World world;
    world.addRabbits(RABBIT_COUNT);
    bool ok = ((int)world.rabbits.size() == RABBIT_COUNT);
    for (Rabbit* r : world.rabbits)
        if (world.cell[r->y][r->x] != r) ok = false;    // 목록과 격자가 일치해야 함
    check(ok, "토끼 배치: 정한 마리 수만큼 배치되고 목록과 격자가 일치한다");
}

void testRabbitMove() {
    World world;
    clearGrass(world);
    world.addRabbitAt(5, 5, RABBIT_ENERGY);
    Rabbit* r = world.rabbits[0];
    r->act(world);
    int distance = abs(r->x - 5) + abs(r->y - 5);
    check(distance == 1 && world.cell[5][5] == nullptr && world.cell[r->y][r->x] == r,
          "토끼 이동: 상하좌우로 한 칸 움직이고, 옛 칸은 비워진다");
}

void testRabbitEat() {
    World world;
    fillGrass(world);
    world.addRabbitAt(5, 5, 3);
    Rabbit* r = world.rabbits[0];
    r->act(world);
    check(r->energy == 3 - 1 + RABBIT_EAT && !world.grass[r->y][r->x],
          "풀 먹기: 풀이 있는 칸에 가면 풀이 사라지고 에너지가 늘어난다");
}

void testRabbitBirth() {
    World world;
    clearGrass(world);
    world.addRabbitAt(5, 5, RABBIT_BIRTH + 1);
    world.rabbits[0]->age = RABBIT_ADULT_AGE;     // 성체로 만들어 두기
    world.step();
    bool ok = (world.rabbits.size() == 2);
    if (ok) ok = (world.rabbits[0]->energy == RABBIT_BIRTH / 2 && world.rabbits[1]->energy == RABBIT_BIRTH / 2);
    check(ok, "토끼 번식: 에너지가 충분하면 새끼를 낳고 에너지를 반씩 나눈다");
}

void testRabbitDeath() {
    World world;
    clearGrass(world);
    world.addRabbitAt(5, 5, 1);
    world.step();
    bool empty = true;
    for (int y = 0; y < HEIGHT; y++)
        for (int x = 0; x < WIDTH; x++)
            if (world.cell[y][x] != nullptr) empty = false;
    check(world.rabbits.empty() && empty, "토끼 죽음: 에너지가 0이 되면 목록과 격자에서 사라진다");
}

void testNewbornWaits() {
    World world;
    clearGrass(world);
    world.addRabbitAt(5, 5, 20);
        world.rabbits[0]->age = RABBIT_ADULT_AGE;     // 성체로 만들어 두기
    world.step();
    // 부모: 20 - 1 = 19 -> 반으로 나눠 9. 새끼가 이번 턴에 행동했다면 9 - 1 = 8 이 됨
    check(world.rabbits.size() == 2 && world.rabbits[1]->energy == 19 / 2,
          "새끼: 태어난 턴에는 행동하지 않는다");
}

// ---------- 기능 3 : 여우 ----------
void testFoxHunt() {
    World world;
    clearGrass(world);
    world.addRabbitAt(6, 5, 3);
    world.addFoxAt(5, 5, 10);
    Fox* f = world.foxes[0];
    f->act(world);
    world.removeDead();
    check(world.rabbits.empty() && f->x == 6 && f->y == 5 && f->energy == 10 - 1 + FOX_EAT,
          "여우 사냥: 옆 칸의 토끼를 잡아먹고 그 칸으로 이동하며 에너지를 얻는다");
}

void testFoxBirth() {
    World world;
    clearGrass(world);
    world.addFoxAt(5, 5, FOX_BIRTH + 1);
        world.foxes[0]->age = FOX_ADULT_AGE;          // 성체로 만들어 두기
    world.step();
    check(world.foxes.size() == 2, "여우 번식: 에너지가 충분하면 새끼를 낳는다");
}

void testFoxDeath() {
    World world;
    clearGrass(world);
    world.addFoxAt(5, 5, 1);
    world.step();
    check(world.foxes.empty() && world.foxCell[5][5] == nullptr, "여우 죽음: 에너지가 0이 되면 사라진다");
}

void testRabbitBlockedByFoxes() {
    World world;
    clearGrass(world);
    world.addRabbitAt(5, 5, 5);
    world.addFoxAt(6, 5, 10);
    world.addFoxAt(4, 5, 10);
    world.addFoxAt(5, 6, 10);
    world.addFoxAt(5, 4, 10);
    Rabbit* r = world.rabbits[0];
    r->act(world);
    check(r->x == 5 && r->y == 5, "겹침 방지: 사방이 여우로 막힌 토끼는 움직이지 못한다");
}

// ---------- 나이와 성체 ----------
void testStartAsAdults() {
    World world;
    world.addRabbits(RABBIT_COUNT);
    world.addFoxes(FOX_COUNT);
    bool ok = true;
    for (Rabbit* r : world.rabbits) if (!r->isAdult()) ok = false;
    for (Fox* f : world.foxes) if (!f->isAdult()) ok = false;
    check(ok, "처음 배치: 처음 놓인 토끼와 여우는 성체로 시작한다");
}

void testAgeGrows() {
    World world;
    clearGrass(world);
    world.addRabbitAt(5, 5, 10);
    Rabbit* r = world.rabbits[0];
    r->act(world);
    r->act(world);
    check(r->age == 2, "나이: 한 턴 행동할 때마다 나이가 1씩 늘어난다");
}

void testYoungCannotBreed() {
    World world;
    clearGrass(world);
    world.addRabbitAt(5, 5, RABBIT_BIRTH + 5);    // 에너지는 충분하지만 나이 0 (새끼)
    world.addFoxAt(10, 10, FOX_BIRTH + 5);
    world.step();
    check(world.rabbits.size() == 1 && world.foxes.size() == 1,
          "새끼 번식 금지: 에너지가 충분해도 성체가 아니면 새끼를 낳지 않는다");
}

void testBecomeAdult() {
    World world;
    clearGrass(world);
    world.addRabbitAt(5, 5, RABBIT_BIRTH + 5);
    world.rabbits[0]->age = RABBIT_ADULT_AGE - 1;  // 한 턴 뒤면 성체
    world.step();
    check(world.rabbits.size() == 2, "성체 되기: 성체 나이가 되는 턴부터 번식할 수 있다");
}

// ---------- 전체 시뮬레이션 ----------
void testLongRun() {
    World world;
    world.addRabbits(RABBIT_COUNT);
    world.addFoxes(FOX_COUNT);
    bool ok = true;
    for (int turn = 0; turn < 300 && ok; turn++) {
        world.step();
        int rabbitCells = 0, foxCells = 0;
        for (int y = 0; y < HEIGHT; y++)
            for (int x = 0; x < WIDTH; x++) {
                if (world.cell[y][x] != nullptr) rabbitCells++;
                if (world.foxCell[y][x] != nullptr) foxCells++;
                if (world.cell[y][x] != nullptr && world.foxCell[y][x] != nullptr) ok = false;
            }
        if (rabbitCells != (int)world.rabbits.size() || foxCells != (int)world.foxes.size()) ok = false;
    }
    check(ok, "300턴 실행: 토끼와 여우가 한 칸에 겹치지 않고, 격자와 목록이 항상 일치한다");
}

int main() {
    SetConsoleOutputCP(CP_UTF8);
    srand(1);   // 테스트는 매번 같은 결과가 나오도록 시드 고정

    cout << "===== 생태계 시뮬레이터 테스트 =====" << endl;
    testGrassRegrow();

    testAddRabbits();
    testRabbitMove();
    testRabbitEat();
    testRabbitBirth();
    testRabbitDeath();
    
    testNewbornWaits();

    testFoxHunt();
    testFoxBirth();
    testFoxDeath();

    testRabbitBlockedByFoxes();

    testStartAsAdults();
    testAgeGrows();
    testYoungCannotBreed();
    testBecomeAdult();

    testLongRun();
    cout << "====================================" << endl;
    cout << "통과 " << passed << "개 / 실패 " << failed << "개" << endl;
    return failed == 0 ? 0 : 1;
}
