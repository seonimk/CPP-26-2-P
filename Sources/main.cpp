#include <iostream>
#include <string>
#include <cstdlib>
#include <ctime>
#include <windows.h>    // SetConsoleOutputCP, Sleep
#include "World/World.h"
#include "Gui/Gui.h"
using namespace std;

// 콘솔 모드 : 예전처럼 이모지로 200턴 출력 (그래픽 창이 안 열릴 때 예비용)
void runConsole(World& world) {
    for (int turn = 1; turn <= 200; turn++) {
        world.step();
        system("cls");  // 화면 지우기
        world.Print(turn);
        Sleep(300);  // 0.3초 대기
    }
}

int main(int argc, char* argv[]) {
    SetConsoleOutputCP(CP_UTF8);  // 콘솔 출력 UTF-8로 설정
    srand(time(0));  // 난수 시드 초기화

    // 맵 파일 위치 : 실행 파일(eco.exe)이 있는 폴더의 Maps 폴더
    // 예) .\Sources\eco.exe 로 실행하면 .\Sources\Maps\meadow.txt
    string exePath = argv[0];
    string folder = exePath.substr(0, exePath.find_last_of("\\/") + 1);     // 마지막 \ 또는 / 까지

    // 실행할 때 붙이는 말 : 맵 이름(meadow, river, forest)과 console
    // 예) eco.exe river            -> 강 맵, 그래픽 창
    //     eco.exe forest console   -> 숲 맵, 콘솔 모드
    string mapName = "meadow";      // 아무것도 안 붙이면 초원 맵
    bool console = false;

    for (int i = 1; i < argc; i++) {
        string arg = argv[i];
        // "console" 이면 콘솔 모드, 그 밖의 말은 맵 이름
        if (arg == "console") { console = true; }
        else { mapName = arg; }
    }
    
    string mapFile = folder + "Maps/" + mapName + ".txt";

    World world;
    if (world.loadMap(mapFile)) {
        cout << "맵을 불러왔습니다 : " << mapFile << endl;
    }
    else {
        // 물이 없는 맵으로 시작하면 갈증 규칙이 맞지 않으므로 끝낸다
        cout << "맵 파일을 찾지 못했습니다 : " << mapFile << endl;
        cout << "맵 이름은 meadow, river, forest 중 하나로 입력하세요." << endl;
        return 1;
    }
    world.addRabbits(RABBIT_COUNT);  // 토끼 배치
    world.addFoxes(FOX_COUNT);       // 여우 배치

    // 실행할 때 "console" 을 붙이면 콘솔 모드, 아니면 그래픽 창
    if (console) {
        runConsole(world);
    }
    else {
        runGui(world);
    }
    
    return 0;
}