// 생태계 시뮬레이터 규칙 테스트
#include <iostream>
#include <string>
#include <cstdlib>
#include <fstream>     // 테스트용 맵 파일 만들기
#include <cstdio>      // remove (테스트용 파일 지우기)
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
    world.immigrate = 0;     // 외부 유입 끄기 (마리 수를 정확히 확인)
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
    world.immigrate = 0;     // 외부 유입 끄기 (마리 수를 정확히 확인)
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
    world.immigrate = 0;     // 외부 유입 끄기 (마리 수를 정확히 확인)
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
    world.immigrate = 0;     // 외부 유입 끄기 (마리 수를 정확히 확인)
    clearGrass(world);
    world.addFoxAt(5, 5, FOX_BIRTH + 1);
        world.foxes[0]->age = FOX_ADULT_AGE;          // 성체로 만들어 두기
    world.step();
    check(world.foxes.size() == 2, "여우 번식: 에너지가 충분하면 새끼를 낳는다");
}

void testFoxDeath() {
    World world;
    world.immigrate = 0;     // 외부 유입 끄기 (마리 수를 정확히 확인)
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
    world.immigrate = 0;     // 외부 유입 끄기 (마리 수를 정확히 확인)
    clearGrass(world);
    world.addRabbitAt(5, 5, RABBIT_BIRTH + 5);    // 에너지는 충분하지만 나이 0 (새끼)
    world.addFoxAt(10, 10, FOX_BIRTH + 5);
    world.step();
    check(world.rabbits.size() == 1 && world.foxes.size() == 1,
          "새끼 번식 금지: 에너지가 충분해도 성체가 아니면 새끼를 낳지 않는다");
}

void testBecomeAdult() {
    World world;
    world.immigrate = 0;     // 외부 유입 끄기 (마리 수를 정확히 확인)
    clearGrass(world);
    world.addRabbitAt(5, 5, RABBIT_BIRTH + 5);
    world.rabbits[0]->age = RABBIT_ADULT_AGE - 1;  // 한 턴 뒤면 성체
    world.step();
    check(world.rabbits.size() == 2, "성체 되기: 성체 나이가 되는 턴부터 번식할 수 있다");
}

// ---------- 기능 4 : 지형 (맵 파일) ----------
// 지형 기호 개수 세기
int countTerrain(World& world, char kind) {
    int count = 0;
    for (int y = 0; y < HEIGHT; y++)
        for (int x = 0; x < WIDTH; x++)
            if (world.terrain[y][x] == kind) count++;
    return count;
}

void testLoadMap() {
    ofstream out("test_map.txt");       // 테스트용 맵 파일 만들기
    out << "~~.." << endl;              // (0,0) (1,0) 물
    out << ".T.o" << endl;              // (1,1) 나무, (3,1) 토끼 굴
    out.close();

    World world;
    bool loaded = world.loadMap("test_map.txt");
    remove("test_map.txt");             // 테스트가 끝나면 파일 지우기
    check(loaded && world.terrain[0][0] == WATER && world.terrain[0][1] == WATER &&
          world.terrain[1][1] == TREE && world.terrain[1][3] == BURROW && world.terrain[0][2] == LAND,
          "맵 불러오기 : 파일의 글자대로 물 · 나무 · 토끼 굴이 놓인다");
}

void testLoadMapMissing() {
    World world;
    bool loaded = world.loadMap("없는_파일.txt");
    check(!loaded && countTerrain(world, LAND) == WIDTH * HEIGHT,
          "없는 맵 파일 : false 를 돌려주고 모든 칸이 땅으로 남는다");
}

void testLoadMapShortAndUnknown() {
    ofstream out("test_map.txt");
    out << "~x" << endl;                // 'x' 는 모르는 글자, 줄도 짧음
    out.close();

    World world;
    world.loadMap("test_map.txt");
    remove("test_map.txt");
    check(world.terrain[0][0] == WATER && world.terrain[0][1] == LAND &&
          world.terrain[0][WIDTH - 1] == LAND && world.terrain[HEIGHT - 1][0] == LAND,
          "맵 예외 처리 : 모르는 글자, 짧은 줄, 모자란 줄은 땅으로 채운다");
}

void testProvidedMaps() {
    World meadow, river, forest;
    bool ok = meadow.loadMap("Sources/Maps/meadow.txt")
           && river.loadMap("Sources/Maps/river.txt")
           && forest.loadMap("Sources/Maps/forest.txt");
    bool riverSplits = true;            // 강 맵은 모든 행의 9, 10열이 물이어야 땅이 둘로 나뉜다
    for (int y = 0; y < HEIGHT; y++)
        if (river.terrain[y][9] != WATER || river.terrain[y][10] != WATER) riverSplits = false;
    check(ok && countTerrain(meadow, WATER) > 0 && riverSplits &&
          countTerrain(forest, TREE) > countTerrain(meadow, TREE) &&
          countTerrain(forest, BURROW) > countTerrain(meadow, BURROW),
          "기본 맵 3개 : 초원 · 강 · 숲 맵을 모두 불러오고 각 맵의 특징이 맞다");
}

// ---------- 기능 4 : 물 규칙 ----------
void testWaterBlocksMove() {
    World world;
    clearGrass(world);
    // 토끼 A : 오른쪽, 왼쪽, 위가 물 -> 갈 수 있는 곳은 아래뿐
    world.terrain[5][6] = WATER;
    world.terrain[5][4] = WATER;
    world.terrain[4][5] = WATER;
    world.addRabbitAt(5, 5, 10);
    // 토끼 B : 사방이 물 -> 움직일 수 없음
    world.terrain[10][11] = WATER;
    world.terrain[10][9] = WATER;
    world.terrain[9][10] = WATER;
    world.terrain[11][10] = WATER;
    world.addRabbitAt(10, 10, 10);

    Rabbit* a = world.rabbits[0];
    Rabbit* b = world.rabbits[1];
    a->act(world);
    b->act(world);
    check(a->x == 5 && a->y == 6 && b->x == 10 && b->y == 10,
          "물 막힘: 동물은 물 칸으로 이동하지 않는다");
}

void testNoGrassOnWater() {
    World world;
    world.loadMap("Sources/Maps/river.txt");
    bool ok = true;
    for (int t = 0; t < 50; t++) {
        world.regrowGrass();
    }
    for (int y = 0; y < HEIGHT; y++)
        for (int x = 0; x < WIDTH; x++)
            if (world.terrain[y][x] == WATER && world.grass[y][x]) ok = false;
    check(ok, "물과 풀: 물 칸에는 풀이 자라지 않는다");
}

void testPlaceAvoidsWater() {
    World world;
    world.loadMap("Sources/Maps/river.txt");
    world.addRabbits(RABBIT_COUNT);
    world.addFoxes(FOX_COUNT);
    bool ok = true;
    for (Rabbit* r : world.rabbits) if (world.terrain[r->y][r->x] == WATER) ok = false;
    for (Fox* f : world.foxes) if (world.terrain[f->y][f->x] == WATER) ok = false;
    check(ok, "처음 배치와 물: 토끼와 여우를 물 위에 놓지 않는다");
}

void testRiverLongRun() {
    World world;
    world.loadMap("Sources/Maps/river.txt");
    world.addRabbits(RABBIT_COUNT);
    world.addFoxes(FOX_COUNT);
    bool ok = true;
    for (int turn = 0; turn < 300 && ok; turn++) {
        world.step();
        for (Rabbit* r : world.rabbits) if (world.terrain[r->y][r->x] == WATER) ok = false;
        for (Fox* f : world.foxes) if (world.terrain[f->y][f->x] == WATER) ok = false;
    }
    check(ok, "강 맵 300턴: 어떤 동물도 물 위에 있지 않다");
}
// ---------- 기능 4 : 나무 ----------
void testTreeHalfCatch() {
    int caught = 0;
    for (int i = 0; i < 1000; i++) {      // 같은 상황을 1000번 반복해서 잡힌 횟수를 센다
        World world;
        clearGrass(world);
        world.terrain[5][6] = TREE;       // 토끼는 나무 칸에
        world.addRabbitAt(6, 5, 3);
        world.addFoxAt(5, 5, 10);
        world.foxes[0]->act(world);
        if (!world.rabbits[0]->alive) caught++;
        world.removeDead();
    }
    check(caught > 400 && caught < 600, "나무 숨기 : 나무 칸의 토끼는 약 절반만 잡힌다");
}

void testTreeFailMoves() {
    // 나무 칸 토끼를 놓쳐도 여우는 굶지 않고 다른 빈 칸으로 움직인다 (사냥 실패 = 이동)
    bool ok = true;
    for(int i = 0; i < 100; i++) {
        World world;
        clearGrass(world);
        world.terrain[5][6] = TREE;       // 토끼는 나무 칸에
        world.addRabbitAt(6, 5, 3);
        world.addFoxAt(5, 5, 10);
        Fox* f = world.foxes[0];
        f->act(world);
        // 놓쳤는데 제자리면 실패
        if (world.rabbits[0] -> alive && f -> x == 5 && f -> y == 5) ok = false;
        // 놓쳤으면 에너지를 얻지 않는다.
        if (world.rabbits[0] -> alive && f -> energy != 10 - 1) ok = false;
        world.removeDead();
    }
    check(ok, "나무 사냥 실패 : 놓치면 에너지를 얻지 못하고 다른 빈 칸으로 이동한다");
}
// ---------- 기능 4 : 토끼 굴 ----------
void testBurrowSafe() {
    World world;
    clearGrass(world);
    world.terrain[5][6] = BURROW;       // 토끼 굴 안에
    world.addRabbitAt(6, 5, 3);
    world.addFoxAt(5, 5, 10);
    world.foxes[0]->act(world);
    check(world.rabbits[0] -> alive && world.foxCell[5][6] == nullptr, "토끼 굴 : 굴 안의 토끼는 여우에게 잡히지 않는다");
}

void testBurrowRabbitOnly() {
    World world;
    clearGrass(world);
    world.terrain[5][6] = BURROW;       // 오른쪽만 굴, 나머지 세 방향은 물
    world.terrain[5][4] = WATER;
    world.terrain[4][5] = WATER;
    world.terrain[6][5] = WATER;
    world.addFoxAt(5, 5, 10);
    world.foxes[0]->act(world);
    bool foxStayed = (world.foxes[0]->x == 5);      // 갈 곳이 굴뿐이면 여우는 제자리
    
    world.addRabbitAt(5, 8, 3);         // 토끼는 굴로 들어갈 수 있다
    world.terrain[8][6] = BURROW;
    world.terrain[8][4] = WATER;
    world.terrain[7][5] = WATER;
    world.terrain[9][5] = WATER;
    world.rabbits[0]->act(world);
    check(foxStayed && world.rabbits[0]->x == 6, "토끼 굴 : 토끼만 들어갈 수 있고 여우는 들어가지 못한다");
}

void testForestNoFoxInBurrow() {
    World world;
    world.loadMap("Sources/Maps/forest.txt");
    world.addRabbits(RABBIT_COUNT);
    world.addFoxes(FOX_COUNT);
    bool ok = true;
    for (int turn = 0; turn < 300 && ok; turn++) {
        world.step();
        for (Fox* f : world.foxes) if (world.terrain[f->y][f->x] == BURROW) ok = false;
    }
    check(ok, "숲 맵 300턴: 어떤 여우도 토끼 굴에 있지 않다");
}

// ---------- 기능 4 : 물과 갈증 ----------
void testThirstDeath() {
    World world;
    world.immigrate = 0;     // 외부 유입 끄기 (마리 수를 정확히 확인)
    fillGrass(world);
    world.addRabbitAt(5, 5, 100);
    world.addFoxAt(15, 5, 100);
    // 한 턴만 더 못 마시면 죽음
    world.rabbits[0] -> thirst = THIRST_MAX;
    world.foxes[0] -> thirst = THIRST_MAX ;

    world.step();
    check(world.rabbits.empty() && world.foxes.empty(), "갈증 : 너무 오래 물을 못 마시면 토끼와 여우 모두 죽는다");
}

void testDrinkWater() {
    World world;
    world.immigrate = 0;     // 외부 유입 끄기 (마리 수를 정확히 확인)
    clearGrass(world);
    world.terrain[5][6] = WATER;      // 사방이 물이라 움직이지 못하고 제자리에서 마신다.
    world.terrain[5][4] = WATER;
    world.terrain[4][5] = WATER;
    world.terrain[6][5] = WATER;

    world.addRabbitAt(5, 5, 10);
    // 한 턴만 더 못 마시면 죽음
    world.rabbits[0] -> thirst = THIRST_MAX;

    world.step();
    check(world.rabbits.size() == 1 && world.rabbits[0]->thirst == 0,
          "물 마시기 : 옆에 물이 있으면 갈증이 0이 된다.");
}

void testThirstyGoesToWater() {
    World world;
    clearGrass(world);
    world.terrain[5][15] = WATER;       // 물은 오른쪽 멀리
    world.addRabbitAt(5, 5, 10);
    Rabbit* r = world.rabbits[0];
    r->thirst = THIRST_MAX / 2 + 1;     // 목마른 상태
    r->act(world);
    check(r->x == 6 && r->y == 5, "목마르면 : 가장 가까운 물 쪽으로 한 칸 움직인다");
}

// ---------- 기능 4 : 가뭄 ----------
void testDrought() {
    World world;
    world.loadMap("Sources/Maps/meadow.txt");
    int before = countTerrain(world, WATER);
    world.drought();
    check(countTerrain(world, WATER) == before - before / 2 , "가뭄 : 물 칸 절반이 말라 땅이 된다");
}

void testDroughtGrass() {
    World world;
    world.loadMap("Sources/Maps/meadow.txt");
    fillGrass(world);
    int before = 0, after = 0;
    for (int y = 0; y < HEIGHT; y++)
        for (int x = 0; x < WIDTH; x++)
            if (world.grass[y][x]) before++;
    world.drought();
    for (int y = 0; y < HEIGHT; y++)
        for (int x = 0; x < WIDTH; x++)
            if (world.grass[y][x]) after++;
    // 칸마다 확률로 마르므로 정확히 절반은 아니다 -> 30% ~ 70%가 남으면 통과
    check(after > before * 3 / 10 && after < before * 7 / 10, "가뭄 : 풀도 약 절반이 마른다");
}

void testDroughtDry() {
    World world;
    world.immigrate = 0;
    world.grassRegrow = 100;            // 보통 때라면 한 턴 만에 모든 칸에 풀이 난다
    clearGrass(world);
    world.drought();
    for (int turn = 0; turn < DROUGHT_DRY; turn++) world.step();
    int during = 0;
    for (int y = 0; y < HEIGHT; y++)
        for (int x = 0; x < WIDTH; x++)
            if (world.grass[y][x]) during++;
    world.step();                       // 가뭄 기간이 끝난 다음 턴
    check(during == 0 && world.grass[0][0] && world.dryLeft == 0,
          "가뭄 기간 : 가뭄 뒤 DROUGHT_DRY 턴 동안은 풀이 자라지 않고, 그다음 턴부터 다시 자란다");
}

void testDroughtLog() {
    World world;
    world.loadMap("Sources/Maps/meadow.txt");
    for (int turn = 0; turn < 3; turn++) {
        world.step();
    }
    world.drought();        // 3턴이 끝난 뒤 가뭄
    check(world.droughtTurns.size() == 1 && world.droughtTurns[0] == 3, "가뭄 기록 : 가뭄이 일어난 턴을 기록한다");
}

// ---------- 최대 나이 (수명) ----------
void testOldAge() {
    World world;
    world.immigrate = 0;     // 외부 유입 끄기 (마리 수를 정확히 확인)
    clearGrass(world);                          // 풀을 먹어 번식하지 않게
    world.addRabbitAt(5, 5, 5);                 // 번식할 만큼 에너지가 많지 않게
    world.addFoxAt(15, 5, FOX_ENERGY);
    world.rabbits[0]->age = RABBIT_MAX_AGE;     // 이번 턴에 최대 나이를 넘는다
    world.foxes[0]->age = FOX_MAX_AGE;

    world.step();
    check(world.rabbits.empty() && world.foxes.empty(), "수명 : 최대 나이를 넘긴 토끼와 여우는 늙어 죽는다");
}

void testNotYetOld() {
    World world;
    world.immigrate = 0;     // 외부 유입 끄기 (마리 수를 정확히 확인)
    clearGrass(world);
    world.addRabbitAt(5, 5, 5);
    world.addFoxAt(15, 5, FOX_ENERGY);
    world.rabbits[0]->age = RABBIT_MAX_AGE - 1;     // 이번 턴에 딱 최대 나이가 된다
    world.foxes[0]->age = FOX_MAX_AGE - 1;

    world.step();
    check(world.rabbits.size() == 1 && world.foxes.size() == 1, "수명 : 최대 나이까지는 살아 있다");
}
// ---------- 개체 수 기록 (기능5) -----------
void testPopulationLog() {
    World world;
    world.loadMap("Sources/Maps/meadow.txt");
    world.addRabbits(RABBIT_COUNT);
    world.addFoxes(FOX_COUNT);
    for (int turn = 0; turn < 3; turn++) {
        world.step();
    }
    check(world.rabbitLog.size() == 3 && world.foxLog.size() == 3
          && world.rabbitLog[2] == (int)world.rabbits.size() && world.foxLog[2] == (int)world.foxes.size(),
          "개체 수 기록 : 턴마다 한 번씩, 그 턴이 끝난 뒤의 마리 수를 기록한다");
}

// ---------- 설정값 (기능6) -----------
void testSettings() {
    World world;
    world.immigrate = 0;     // 외부 유입 끄기 (마리 수를 정확히 확인)
    clearGrass(world);
    world.addRabbitAt(5, 5, RABBIT_BIRTH + 5);    // 기본값이면 번식할 에너지
    world.rabbits[0]->age = RABBIT_ADULT_AGE;
    world.rabbitBirth = 100;                      // 번식 기준을 높이면
    world.grassRegrow = 100;                      // 풀 재생 확률을 100%로 하면
    world.step();
    int grassCount = 0;
    for (int y = 0; y < HEIGHT; y++)
        for (int x = 0; x < WIDTH; x++)
            if (world.grass[y][x]) grassCount++;
    check(world.rabbits.size() == 1 && grassCount == WIDTH * HEIGHT,     // 맵이 없으면 모두 땅이라 모든 칸에 풀
          "설정값 : 번식 기준과 풀 재생 확률을 바꾸면 그 값대로 동작한다");
}

void testSaveCsv() {
    World world;
    world.rabbitLog.push_back(15);      // 1턴 : 토끼 15, 여우 3
    world.foxLog.push_back(3);
    world.rabbitLog.push_back(17);      // 2턴 : 토끼 17, 여우 2
    world.foxLog.push_back(2);
    world.droughtTurns.push_back(2);    // 2턴에 가뭄
    bool saved = world.saveCsv("test_result.csv");

    ifstream file("test_result.csv");
    string header, line1, line2;
    getline(file, header);
    getline(file, line1);
    getline(file, line2);
    file.close();
    remove("test_result.csv");          // 테스트용 파일 지우기
    check(saved && header == "turn,rabbits,foxes,drought" && line1 == "1,15,3,0" && line2 == "2,17,2,1",
          "CSV 저장 : 첫 줄은 제목, 그다음부터 턴마다 한 줄씩 토끼·여우 수와 가뭄 여부를 저장한다");
}

// ---------- 검토 반영 : 여우 추적, 시작 나이 -----------
void testFoxChase() {
    World world;
    clearGrass(world);
    world.addFoxAt(5, 5, FOX_ENERGY);
    world.addRabbitAt(8, 5, 5);             // 시야(3칸) 안의 토끼
    world.foxes[0]->act(world);             // 토끼가 움직이지 않게 여우만 행동
    check(world.foxes[0]->x == 6 && world.foxes[0]->y == 5, "여우 추적 : 시야 안의 토끼 쪽으로 한 칸 다가간다");
}

void testThirstyFoxDrinksFirst() {
    World world;
    clearGrass(world);
    world.terrain[5][2] = WATER;                    // 왼쪽에 물
    world.addFoxAt(5, 5, FOX_ENERGY);
    world.foxes[0]->thirst = THIRST_MAX / 2;        // 이번 턴에 목마름 기준을 넘는다
    world.addRabbitAt(8, 5, 5);                     // 오른쪽 시야 안에 토끼
    world.foxes[0]->act(world);
    check(world.foxes[0]->x == 4 && world.foxes[0]->y == 5, "여우 추적 : 목마른 여우는 토끼보다 물을 먼저 찾아간다");
}

void testFoxSightLimit() {
    World world;
    world.addRabbitAt(5 + FOX_SIGHT + 1, 5, 5);     // 시야보다 한 칸 먼 토끼
    world.addRabbitAt(5, 7, 5);                     // 시야 안이지만 굴 안의 토끼
    world.terrain[7][5] = BURROW;
    int nx, ny;
    check(!world.towardRabbit(5, 5, nx, ny), "여우 추적 : 시야 밖의 토끼와 굴 안의 토끼는 쫓지 않는다");
}

void testStartAgesVary() {
    World world;
    world.addRabbits(RABBIT_COUNT);
    world.addFoxes(FOX_COUNT);
    bool inRange = true, differ = false;
    for (Rabbit* r : world.rabbits) {
        if (r->age < RABBIT_ADULT_AGE || r->age >= RABBIT_MAX_AGE) inRange = false;
        if (r->age != world.rabbits[0]->age) differ = true;
    }
    for (Fox* f : world.foxes) {
        if (f->age < FOX_ADULT_AGE || f->age >= FOX_MAX_AGE) inRange = false;
    }
    check(inRange && differ, "시작 나이 : 처음 동물은 성체이고 나이가 서로 달라 한꺼번에 늙어 죽지 않는다");
}

void testImmigration() {
    World world;
    world.loadMap("Sources/Maps/meadow.txt");
    world.immigrate = 100;          // 확률 100%면
    world.step();                   // 둘 다 0마리인 채로 한 턴이 끝나면
    bool came = world.rabbits.size() == 1 && world.foxes.size() == 1;
    World closed;
    closed.immigrate = 0;           // 확률 0%면 아무도 오지 않는다
    for (int turn = 0; turn < 100; turn++) closed.step();
    check(came && closed.rabbits.empty() && closed.foxes.empty(),
          "외부 유입 : 한 종이 0마리가 되면 정한 확률로 밖에서 한 마리가 들어온다");
}

// ---------- 전체 시뮬레이션 -----------
void testLongRun() {
    World world;
    world.loadMap("Sources/Maps/meadow.txt");   // 물이 없으면 모두 목말라 죽으므로 연못이 있는 맵에서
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
    check(ok, "300턴 실행 : 토끼와 여우가 한 칸에 겹치지 않고, 격자와 목록이 항상 일치한다");
}

int main() {
    SetConsoleOutputCP(CP_UTF8);
    srand(1);   // 테스트는 매번 같은 결과가 나오도록 시드 고정

    cout << "====== 생태계 시뮬레이터 테스트 ======" << endl;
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

    testLoadMap();
    testLoadMapMissing();
    testLoadMapShortAndUnknown();
    testProvidedMaps();

    testWaterBlocksMove();
    testNoGrassOnWater();
    testPlaceAvoidsWater();
    testRiverLongRun();

    testTreeHalfCatch();
    testTreeFailMoves();

    testBurrowSafe();
    testBurrowRabbitOnly();
    testForestNoFoxInBurrow();

    testThirstDeath();
    testDrinkWater();
    testThirstyGoesToWater();

    // 가뭄 규칙
    testDrought();
    testDroughtGrass();
    testDroughtLog();
    testDroughtDry();

    // 최대 나이 (수명)
    testOldAge();
    testNotYetOld();
    
    // 개체 수 기록
    testPopulationLog();

    // 설정값
    testSettings();
    testSaveCsv();

    // 여우 추적, 시작 나이
    testFoxChase();
    testThirstyFoxDrinksFirst();
    testFoxSightLimit();
    testStartAgesVary();
    testImmigration();

    // 전체 시뮬레이션
    testLongRun();
    
    cout << "====================================" << endl;
    cout << "통과 " << passed << "개 / 실패 " << failed << "개" << endl;
    return failed == 0 ? 0 : 1;
}
