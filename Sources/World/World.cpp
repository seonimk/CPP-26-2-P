#include <iostream>
#include <string>
#include <cstdlib>
#include <fstream>
#include "World.h"
#include "../Rabbit/Rabbit.h"
#include "../Fox/Fox.h"
using namespace std;

// 처음 풀 배치 : 칸마다 GRASS_START 확률로 풀이 있음
// 동물 칸은 비워 둠
World::World() {
    // 설정값은 Config.h의 기본값으로 시작한다
    grassRegrow = GRASS_REGROW;
    rabbitBirth = RABBIT_BIRTH;
    foxBirth = FOX_BIRTH;
    maxTurns = MAX_TURNS;
    immigrate = IMMIGRATE;
    dryLeft = 0;

    for (int y = 0; y < HEIGHT; y++) {
        for (int x = 0; x < WIDTH; x++) {
            grass[y][x] = (rand() % 100) < GRASS_START;
            cell[y][x] = nullptr;
            foxCell[y][x] = nullptr;
            terrain[y][x] = LAND;       // 맵을 불러오기 전에는 모두 땅
        }
    }
}

// 맵 파일 불러오기
// 파일의 한 줄 = 격자의 한 행. 글자 하나 = 칸 하나
// 줄이 짧거나 모르는 글자가 있으면 그 칸은 땅으로 둔다
bool World::loadMap(string filename) {
    ifstream file(filename);
    if (!file.is_open()) {
        return false;       // 파일을 열지 못하면 모두 땅인 채로 둔다.
    }

    string line;
    for (int y = 0; y < HEIGHT; y++) {
        if (!getline(file, line)) {
            break;          // 줄이 모자라면 나머지 행은 땅 그대로
        }
        for (int x = 0; x < WIDTH; x++) {
            char c = LAND;
            if (x < (int)line.size()) {
                c = line[x];
            }
            if ( c == WATER || c == TREE || c == BURROW) {
                terrain[y][x] = c;
            }
            else { terrain[y][x] = LAND; }   // '.', 줄 끝 문자, 모르는 글자는 모두 땅
            
            if (!canGrow(x, y)) {
                grass[y][x] = false;     // 물이나 토끼 굴에는 처음부터 풀이 없다
            }
        }
    }
    return true;
}

// new로 만든 토끼와 여우를 모두 delete
World::~World() {
    for (Rabbit* r : rabbits) {
        delete r;
    }
    
    for (Fox* f : foxes) {
        delete f;
    }
}

// 빈 칸을 무작위로 골라 토끼를 count 마리 배치
void World::addRabbits(int count) {
    int added = 0;
    while (added < count) {
        int x = rand() % WIDTH;
        int y = rand() % HEIGHT;
        if (cell[y][x] == nullptr && canWalk(x, y)) {       // 물 위에는 놓지 않는다
            Rabbit* r = new Rabbit(x, y, RABBIT_ENERGY);
            r -> age = RABBIT_ADULT_AGE + rand() % (RABBIT_MAX_AGE / 2);    // 처음 토끼는 성체이고 나이가 서로 다르다 (한꺼번에 늙어 죽지 않게)
            rabbits.push_back(r);           // 목록에도 넣고
            cell[y][x] = r;                 // 격자에도 넣는다.
            added++;
        }
    }
}

// (x, y)가 격자 안인지
bool World::inside(int x, int y) {
    return x >= 0 && x < WIDTH && y >= 0 && y < HEIGHT;
}

// 동물이 들어갈 수 있는 칸 : 격자 안이고 물이 아닌 칸 ( 범위 검사를 먼저 하기 )
bool World::canWalk(int x, int y) {
    return inside(x, y) && terrain[y][x] != WATER;
}

// 가장 가까운 물 칸까지의 거리 : 가로 차이 + 세로 차이 중 가장 작은 값 (물이 없으면 아주 큰 값)
int World::waterDistance(int x, int y) {
    int best = WIDTH + HEIGHT;
    for (int wy = 0; wy < HEIGHT; wy++) {
        for (int wx = 0; wx < WIDTH; wx++) {
            if (terrain[wy][wx] == WATER) {
                int d = abs(wx - x) + abs(wy - y);
                if (d < best) {
                    best = d;
                }
            }
        }
    }
    return best;
}

// 물 쪽으로 한 칸 : 들어갈 수 있는 빈 이웃 칸 중 물까지 거리가 가장 많이 줄어드는 칸을 (nx, ny)에 담기
bool World::towardWater(int x, int y, int& nx, int& ny, bool fox) {
    int dx[4] = {1, -1, 0, 0};
    int dy[4] = {0, 0, 1, -1};
    int best = waterDistance(x, y);
    bool found = false;
    for (int i = 0; i < 4; i++) {
        int tx = x + dx[i];
        int ty = y + dy[i];
        if (!canWalk(tx, ty) || cell[ty][tx] != nullptr || foxCell[ty][tx] != nullptr) continue;
        if (fox && terrain[ty][tx] == BURROW) continue;
        int d = waterDistance(tx, ty);
        if (d < best) {
            best = d;
            nx = tx;
            ny = ty;
            found = true;
        }
    }
    return found;
}

// 토끼 쪽으로 한 칸 : 여우 시야(FOX_SIGHT) 안에서 가장 가까운 토끼를 찾고, 그 토끼에 더 가까워지는 빈 이웃 칸을 (nx, ny)에 담기
// 굴 안의 토끼는 보이지 않는다. 여우는 굴에 들어가지 못한다
bool World::towardRabbit(int x, int y, int& nx, int& ny) {
    int best = FOX_SIGHT + 1;
    int rx = -1, ry = -1;
    for (Rabbit* r : rabbits) {
        if (!r->alive || terrain[r->y][r->x] == BURROW) continue;
        int d = abs(r->x - x) + abs(r->y - y);
        if (d < best) {
            best = d;
            rx = r->x;
            ry = r->y;
        }
    }
    if (rx == -1) {
        return false;       // 보이는 토끼가 없다
    }

    int dx[4] = {1, -1, 0, 0};
    int dy[4] = {0, 0, 1, -1};
    bool found = false;
    for (int i = 0; i < 4; i++) {
        int tx = x + dx[i];
        int ty = y + dy[i];
        if (!canWalk(tx, ty) || cell[ty][tx] != nullptr || foxCell[ty][tx] != nullptr || terrain[ty][tx] == BURROW) continue;
        int d = abs(rx - tx) + abs(ry - ty);
        if (d < best) {
            best = d;
            nx = tx;
            ny = ty;
            found = true;
        }
    }
    return found;
}

// 풀이 자랄 수 있는 칸 : 땅과 숲 ( 물과 토끼 굴에는 자라지 않음 )
bool World::canGrow(int x, int y) {
    return terrain[y][x] == LAND || terrain[y][x] == TREE;
}

// 상하좌우 중 동물이 들어갈 수 있고(격자 안, 물 아님) 토끼도 여우도 없는 칸 하나를 무작위로 골라 (nx, ny)에 담기
bool World::randomEmptyNeighbor(int x, int y, int& nx, int& ny, bool fox) {
    int dx[4] = {1, -1, 0, 0};
    int dy[4] = {0, 0, 1, -1};
    vector<int> candidates;

    for (int i = 0; i < 4; i++) {
        int tx = x + dx[i];
        int ty = y + dy[i];
        // canWalk 가 범위 검사와 물 검사를 함께 한다
        if (canWalk(tx, ty) && cell[ty][tx] == nullptr && foxCell[ty][tx] == nullptr) {
            if (fox && terrain[ty][tx] == BURROW) {
                continue;   // 토끼 굴은 토끼만 들어갈 수 있다
            }
            candidates.push_back(i);
        }
    }
    if (candidates.empty()) {
        return false;
    }

    int pick = candidates[rand() % candidates.size()];
    nx = x + dx[pick];
    ny = y + dy[pick];
    return true;
}

// 토끼 이동 : 옛 칸 비우기 -> 좌표 바꾸기 -> 새 칸 채우기 (순서대로 셋 다)
void World::moveRabbit(Rabbit* r, int nx, int ny) {
    cell[r->y][r->x] = nullptr;
    r->x = nx;
    r->y = ny;
    cell[ny][nx] = r;
}

// (x, y)에 토끼 한 마리 추가 (번식할 때 사용)
void World::addRabbitAt(int x, int y, int energy) {
    Rabbit* r = new Rabbit(x, y, energy);
    rabbits.push_back(r);
    cell[y][x] = r;
}

// 토끼 죽음 : 죽었다고 표시하고 격자에서만 비운다 (아직 delete 하지 않음)
void World::killRabbit(Rabbit* r) {
    r -> alive = false;
    cell[r->y][r->x] = nullptr;
}

// delete 하고 목록에서 뺀다
void World::removeDead() {
    // 토끼
    vector<Rabbit*> survivors;
    for (Rabbit* r : rabbits) {
        if (r -> alive) {
            survivors.push_back(r);
        }
        else {
            delete r;
        }
    }
    rabbits = survivors;

    // 여우
    vector<Fox*> foxSurvivors;
    for (Fox* f : foxes) {
        if (f->alive) {
            foxSurvivors.push_back(f);
        }
        else {
            delete f;
        }
    }
    foxes = foxSurvivors;
}

// 토끼도 여우도 없는 칸을 무작위로 골라 여우를 count 마리 배치
void World::addFoxes(int count) {
    int added = 0;
    while (added < count) {
        int x = rand() % WIDTH;
        int y = rand() % HEIGHT;
        if (cell[y][x] == nullptr && foxCell[y][x] == nullptr && canWalk(x, y) && terrain[y][x] != BURROW) { 
            Fox* f = new Fox(x, y, FOX_ENERGY);
            f -> age = FOX_ADULT_AGE + rand() % (FOX_MAX_AGE / 2);  // 처음 여우는 성체이고 나이가 서로 다르다 (한꺼번에 늙어 죽지 않게)
            foxes.push_back(f);
            foxCell[y][x] = f;
            added++;
        }
    }
}

// 여우 이동 : 토끼 이동과 같은 순서 (옛 칸 비우기 -> 좌표 -> 새 칸)
void World::moveFox(Fox* f, int nx, int ny) {
    foxCell[f->y][f->x] = nullptr;
    f->x = nx;
    f->y = ny;
    foxCell[ny][nx] = f;
}

// (x, y)에 여우 한 마리 추가 (번식할 때 사용)
void World::addFoxAt(int x, int y, int energy) {
    Fox* f = new Fox(x, y, energy);
    foxes.push_back(f);
    foxCell[y][x] = f;
}

// 여우 죽음 : 죽었다고 표시하고 격자에서만 비운다 (아직 delete 하지 않음!)
void World::killFox(Fox* f) {
    f->alive = false;
    foxCell[f->y][f->x] = nullptr;
}

// 풀이 없는 칸 중 풀이 자랄 수 있는 칸(땅, 숲)에 매 턴 grassRegrow % 확률로 풀이 다시 난다
void World::regrowGrass() {
    // 가뭄 기간에는 풀이 다시 자라지 않는다 (남은 기간을 한 턴 줄이고 끝)
    if (dryLeft > 0) {
        dryLeft--;
        return;
    }
    for (int y = 0; y < HEIGHT; y++) {
        for (int x = 0; x < WIDTH; x++) {
            if (!grass[y][x] && canGrow(x, y) && (rand() % 100) < grassRegrow) {
                grass[y][x] = true;
            }
        }
    }
}

// 가뭄 : 물 칸 중 절반을 무작위로 골라 땅으로 바꾸고, 풀도 일부 마른다
void World::drought() {
    droughtTurns.push_back(rabbitLog.size());   // 지금까지 진행한 턴 수 = 가뭄이 일어난 턴
    dryLeft = DROUGHT_DRY;                      // 이제부터 DROUGHT_DRY 턴 동안 풀이 자라지 않는다

    int water = 0;
    for (int y = 0; y < HEIGHT; y++) {
        for (int x = 0; x < WIDTH;x++) {
            if (terrain[y][x] == WATER) {
                water++;
            }
        }
    }

    int dried = 0;
    // 처음 배치처럼 무작위 칸을 골라 물이면 말린다.
    while (dried < water / 2) {
        int x = rand() % WIDTH;
        int y = rand() % HEIGHT;
        if (terrain[y][x] == WATER) {
            terrain[y][x] = LAND;
            dried++;
        }
    }

    // 풀이 있는 칸마다 DROUGHT_GRASS % 확률로 풀이 마른다 (가뭄은 먹이도 줄인다)
    for (int y = 0; y < HEIGHT; y++) {
        for (int x = 0; x < WIDTH; x++) {
            if (grass[y][x] && (rand() % 100) < DROUGHT_GRASS) {
                grass[y][x] = false;
            }
        }
    }
}

// 한 턴 진행
// 토끼 -> 여우 순서로 행동한 뒤, 죽은 토끼·여우를 치우고 풀이 자란다
void World::step() {
    // 이번 턴 시작할 때의 토끼만 행동 (새끼는 다음 턴부터)
    vector<Rabbit*> current = rabbits;
    for (Rabbit* r : current) {
        if (r->alive) {
            r->act(*this);
        }
    }
    // 여우도 같은 방식으로
    vector<Fox*> currentFoxes = foxes;
    for (Fox* f : currentFoxes) {
        if (f->alive) {
            f->act(*this);
        }
    }

    removeDead();

    // 외부 유입 : 한 종이 모두 사라지면 immigrate % 확률로 주변 지역에서 한 마리가 들어온다 (실제 생태계는 닫혀 있지 않다)
    if (rabbits.empty() && (rand() % 100) < immigrate) {
        addRabbits(1);
    }
    if (foxes.empty() && (rand() % 100) < immigrate) {
        addFoxes(1);
    }

    regrowGrass();

    // 이번 턴이 끝난 뒤의 개체 수를 기록 (기능5 그래프·통계에 사용)
    rabbitLog.push_back(rabbits.size());
    foxLog.push_back(foxes.size());
}

// 화면 전체를 문자열 하나에 모았다가 한 번에 출력
void World::Print(int turn) {
    string screen;
    for (int y = 0; y < HEIGHT; y++) {
        for (int x = 0; x < WIDTH; x++) {
            if (foxCell[y][x] != nullptr)
                screen += "🦊";     // 여우를 가장 먼저 확인
            else if (cell[y][x] != nullptr)
                screen += "🐰";     // 그다음 토끼
            else if (terrain[y][x] == WATER)
                screen += "🌊";     // 물
            else if (terrain[y][x] == TREE)
                screen += "🌳";     // 나무
            else if (grass[y][x])
                screen += "🌱";
            else
                screen += "  ";     // 이모지가 2칸이라 빈 칸도 2개
        }
        screen += "\n";
    }
    screen += "Turn: " + to_string(turn) + "   🐰 " + to_string(rabbits.size()) + "   🦊 " + to_string(foxes.size()) + "\n";
    cout << screen;
}

// 턴별 개체 수를 CSV 파일로 저장 (엑셀에서 열어 맵·조건별로 비교할 수 있다)
bool World::saveCsv(string filename) {
    ofstream file(filename);
    if (!file.is_open()) {
        return false;
    }
    file << "turn,rabbits,foxes,drought" << endl;
    for (int i = 0; i < (int)rabbitLog.size(); i++) {
        int dry = 0;        // 이 턴에 가뭄이 일어났으면 1 (같은 시드라도 가뭄 선택에 따라 결과가 달라지므로 기록)
        for (int t : droughtTurns) {
            if (t == i + 1) dry = 1;
        }
        file << i + 1 << "," << rabbitLog[i] << "," << foxLog[i] << "," << dry << endl;
    }
    file.close();
    return true;
}
