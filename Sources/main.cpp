#include <iostream>
#include <cstdlib>
#include <ctime>
#include <windows.h>    // SetConsoleOutputCP, Sleep
#include "World/World.h"
#include "Gui/Gui.h"
using namespace std;

// 콘솔 모드 : 예전처럼 이모지로 200턴 출력 (그래픽 창이 안 열릴 때 예비용)
void runConsole(World& world) {
    SetConsoleOutputCP(CP_UTF8);  // 콘솔 출력 UTF-8로 설정
    for (int turn = 1; turn <= 200; turn++) {
        world.step();
        system("cls");  // 화면 지우기
        world.Print(turn);
        Sleep(300);  // 0.3초 대기
    }
}

int main(int argc, char* argv[]) {
    srand(time(0));  // 난수 시드 초기화

    World world;
    world.addRabbits(RABBIT_COUNT);  // 토끼 배치
    world.addFoxes(FOX_COUNT);       // 여우 배치

    // 실행할 때 "console" 을 붙이면 콘솔 모드, 아니면 그래픽 창
    if (argc > 1 && string(argv[1]) == "console") {
        runConsole(world);
    }
    else {
        runGui(world);
    }
    
    return 0;
}