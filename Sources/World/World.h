#pragma once
#include "../Config.h"
#include <vector>
#include <string>
using namespace std;

class Rabbit;   // 전방 선언
class Fox;      // 전방 선언 

class World {
public:
    bool grass[HEIGHT][WIDTH];      // 칸마다 풀이 있는지 ([y][x] 순서!)
    char terrain[HEIGHT][WIDTH];    // 칸마다 지형 (LAND, WATER, TREE, BURROW)
    
    Rabbit* cell[HEIGHT][WIDTH];    // 칸마다 있는 토끼 (없으면 nullptr)
    vector<Rabbit*> rabbits;        // 살아 있는 토끼 목록

    Fox* foxCell[HEIGHT][WIDTH];    // 칸마다 있는 여우 (없으면 nullptr)
    vector<Fox*> foxes;             // 여우 목록

    vector<int> rabbitLog;          // 턴마다 토끼 수 기록 (기능5)
    vector<int> foxLog;             // 턴마다 여우 수 기록
    vector<int> droughtTurns;       // 가뭄이 일어난 턴 (그래프 세로선, CSV 기록)

    // 설정값 (기능6 설정 메뉴에서 바꿀 수 있다. 처음에는 Config.h의 기본값)
    int grassRegrow;                // 풀 재생 확률(%)
    int rabbitBirth;                // 토끼 번식 기준 에너지
    int foxBirth;                   // 여우 번식 기준 에너지
    int maxTurns;                   // 진행할 턴 수
    int dryLeft;                    // 남은 가뭄 기간(턴). 0보다 크면 풀이 다시 자라지 않는다
    int immigrate;                // 외부 유입 확률(%) (테스트에서 0으로 끄고 규칙 하나만 확인할 수 있게)

    World();
    ~World();

    bool loadMap(string filename);      // 맵 파일을 읽어 지형을 만든다. (성공하면 true)
    
    void addRabbits(int count);         // 토끼를 count마리 추가
    bool inside(int x, int y);
    bool canWalk(int x, int y);         // 동물이 들어갈 수 있는 칸인지 (격자 안 + 물이 아님)
    
    int waterDistance(int x, int y);    // 가장 가까운 물 칸까지 거리 (상하좌우 칸 수)
    bool towardWater(int x, int y, int& nx, int& ny, bool fox = false);  // 물에 더 가까워지는 빈 칸 하나 (없으면 false)

    bool towardRabbit(int x, int y, int& nx, int& ny);  // 여우 시야 안의 가장 가까운 토끼에 더 가까워지는 빈 칸 하나 (없으면 false)

    bool canGrow(int x, int y);        // 풀이 자랄 수 있는 칸인지 (땅, 숲)

    bool randomEmptyNeighbor(int x, int y, int& nx, int& ny, bool fox = false);   // fox 면 토끼 굴 칸은 뺀다
    void moveRabbit(Rabbit* r, int nx, int ny);

    void addRabbitAt(int x, int y, int energy);  // (x, y)에 토끼 한 마리 추가
    void killRabbit(Rabbit* r);                  // 죽음 표시 + 격자에서 비우기
    void removeDead();                           // 죽은 토끼 · 여우 delete
    
    void addFoxes(int count);                    // 여우를 count마리 추가
    void moveFox(Fox* f, int nx, int ny);
    void addFoxAt(int x, int y, int energy);     // (x, y)에 여우 한마리 추가
    void killFox(Fox* f);                        // 여우 죽음 표시 + 격자에서 비우기 

    void regrowGrass();     // 풀이 없는 칸(땅, 숲)에 grassRegrow % 확률로 풀이 다시 난다
    void drought();        // 가뭄 : 물 칸 절반이 말라 땅이 된다.
    void step();
    void Print(int turn);
    bool saveCsv(string filename);  // 턴별 개체 수를 CSV 파일로 저장 (성공하면 true)
};