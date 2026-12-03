#pragma once

class World;    // 전방 선언 (헤더끼리 서로 include 하지 않기 위해)

class Rabbit {
public:
    int x, y;       // 위치
    int energy;     // 에너지
    bool alive;     // 살아 있는지 (죽으면 false)
    int age;        // 나이 (태어난 뒤 지난 턴 수)
    int thirst;     // 갈증 (물을 마신 뒤 지난 턴 수)

    Rabbit(int x, int y, int energy);
    void act(World& world);     // 한 턴 행동
    bool isAdult();             // 성체인지 (번식 가능한 나이인지)
};