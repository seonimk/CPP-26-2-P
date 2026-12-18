#include "Rabbit.h"
#include "../World/World.h"

Rabbit::Rabbit(int x, int y, int energy) : x(x), y(y), energy(energy), alive(true), age(0), thirst(0) { }

// 성체 : 나이가 RABBIT_ADULT_AGE 이상
bool Rabbit::isAdult() {
    return age >= RABBIT_ADULT_AGE;
}

void Rabbit::act(World& world) {
    age++;       // 매 턴 나이 1 증가
    energy--;    // 매 턴 에너지 1 감소
    thirst++;    // 매 턴 갈증 1 증가

    // 1) 이동
    // 목마르면(갈증이 한계의 절반을 넘으면) 물쪽으로, 아니면 비어있는 이웃 칸으로
    int nx, ny;
    if (thirst > THIRST_MAX / 2 && world.towardWater(x, y, nx, ny)) {
        world.moveRabbit(this, nx, ny);
    }
    else if (world.randomEmptyNeighbor(x, y, nx, ny)) {
        world.moveRabbit(this, nx, ny);
    }

    // 2) 풀 먹기 : 지금 칸에 풀이 있으면 먹는다
    if (world.grass[y][x]) {
        world.grass[y][x] = false;
        energy += RABBIT_EAT;
    }

    // 물 마시기 : 옆 칸이 물이면(가장 가까운 물까지 거리가 1) 갈증이 사라진다
    if (world.waterDistance(x, y) == 1) {
        thirst = 0;
    }

    // 3) 번식 : 에너지가 충분하고 옆에 빈 칸이 있으면 에너지를 반으로 나눠 새끼를 낳는다
    if (isAdult() && energy >= world.rabbitBirth && world.randomEmptyNeighbor(x, y, nx, ny)) {
        energy /= 2;
        world.addRabbitAt(nx, ny, energy);
    }

    // 4) 죽음 : 에너지가 0 이하이거나, 너무 오래 물을 못 마셨거나, 최대 나이를 넘으면 죽는다 (delete는 턴이 끝난 뒤 World가 한꺼번에)
    if (energy <= 0 || thirst > THIRST_MAX || age > RABBIT_MAX_AGE) {
        world.killRabbit(this);
    }
}