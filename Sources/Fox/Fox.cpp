#include "Fox.h"
#include <cstdlib>     // rand
#include "../World/World.h"
#include "../Rabbit/Rabbit.h"

Fox::Fox(int x, int y, int energy) : x(x), y(y), energy(energy), alive(true), age(0), thirst(0) { }

// 성체 : 나이가 FOX_ADULT_AGE 이상
bool Fox::isAdult() {
    return age >= FOX_ADULT_AGE;
}

void Fox::act(World& world) {
    age++;          // 매 턴 나이 1 증가
    energy--;       // 매 턴 에너지 1 감소
    thirst++;       // 매 턴 갈증 1 증가

    // 1) 사냥 : 상하좌우에 토끼가 있으면 잡아먹고 그 칸으로 이동 (한 턴에 한 마리만)
    bool ate = false;

    int dx[4] = {1, -1, 0, 0};
    int dy[4] = {0, 0, 1, -1};
    for (int i = 0; i < 4; i++) {
        int tx = x + dx[i];
        int ty = y + dy[i];
        if (world.inside(tx, ty) && world.cell[ty][tx] != nullptr) {
            // 토끼 굴 안의 토끼는 잡을 수 없다 (여우는 굴에 못 들어감)
            if (world.terrain[ty][tx] == BURROW) {
                continue;
            }
            // 나무 칸의 토끼는 숨기 쉬워서 TREE_CATCH 확률로만 잡힌다 -> 놓치면 다른 쪽 토끼를 본다.
            if (world.terrain[ty][tx] == TREE && rand() % 100 >= TREE_CATCH) {
                continue;       // 토끼를 못 잡음
            }
            world.killRabbit(world.cell[ty][tx]);   // 토끼 죽음 처리 (칸도 비워짐)
            
            world.moveFox(this, tx, ty);            // 빈 칸이 된 그 자리로 이동
            energy += FOX_EAT;
            ate = true;
            break;      // return 대신 break : 번식 · 죽음도 확인해야함
        }
    }

    // 2) 사냥하지 못했으면 이동 : 목마르면 물 쪽으로, 보이는 토끼가 있으면 그쪽으로, 아니면 빈 칸으로 무작위
    int nx, ny;
    if (!ate && thirst > THIRST_MAX / 2 && world.towardWater(x, y, nx, ny, true)) {
        world.moveFox(this, nx, ny);
    }
    else if (!ate && world.towardRabbit(x, y, nx, ny)) {
        world.moveFox(this, nx, ny);
    }
    else if (!ate && world.randomEmptyNeighbor(x, y, nx, ny, true)) {
        world.moveFox(this, nx, ny);
    }

    // 물 마시기 : 옆 칸이 물이면(가장 가까운 물까지 거리가 1) 갈증이 사라진다
    if (world.waterDistance(x, y) == 1) {
        thirst = 0;
    }

    // 3) 번식 : 에너지가 충분하고 옆에 빈 칸이 있으면 에너지를 반으로 나눠 새끼를 낳는다
    if (isAdult() && energy >= world.foxBirth && world.randomEmptyNeighbor(x, y, nx, ny, true)) {
        energy /= 2;
        world.addFoxAt(nx, ny, energy);
    }

    // 4) 죽음 : 에너지가 0 이하이거나, 너무 오래 물을 못 마셨거나, 최대 나이를 넘으면 죽는다 (delete는 턴이 끝난 뒤 World가 한꺼번에)
    if (energy <= 0 || thirst > THIRST_MAX || age > FOX_MAX_AGE) {
        world.killFox(this);
    }
}