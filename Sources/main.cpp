#include <iostream>
#include <string>
#include <cstdlib>
#include <ctime>
#include <stdexcept>  // invalid_argument, out_of_range
#include <windows.h>    // SetConsoleOutputCP, Sleep
#include "World/World.h"
#include "Gui/Gui.h"
using namespace std;

// 콘솔 모드 : 예전처럼 이모지로 설정한 턴 수만큼 출력 (그래픽 창이 안 열릴 때 예비용)
void runConsole(World& world) {
    for (int turn = 1; turn <= world.maxTurns; turn++) {
        world.step();
        system("cls");  // 화면 지우기
        world.Print(turn);
        Sleep(300);  // 0.3초 대기
    }
}

// 숫자 하나를 입력받는다. 숫자가 아니거나 범위를 벗어나면 다시 묻는다 (기능6 설정 메뉴)
int askNumber(string question, int value, int low, int high) {
    while (true) {
        cout << question << " [" << low << "~" << high << ", 기본 " << value << "] : ";
        string input;
        if (!(cin >> input)) {
            return value;       // 더 읽을 입력이 없으면 기본값
        }
        try {
            // 숫자가 아닌 글자가 하나라도 있으면 숫자가 아니다 (stoi는 3abc를 3, 1.5를 1로 읽어 버림)
            for (char c : input) {
                if (c < '0' || c > '9') {
                    throw invalid_argument("숫자가 아님");
                }
            }
            int n = stoi(input);    // 숫자가 아니면 invalid_argument 발생
            if (n < low || n > high) {
                throw out_of_range("범위를 벗어남");
            }
            return n;
        }
        catch (const invalid_argument& e) {
            cout << "  숫자를 입력하세요." << endl;
        }
        catch (const out_of_range& e) {
            cout << "  " << low << "~" << high << " 사이로 입력하세요." << endl;
        }
    }
}

int main(int argc, char* argv[]) {
    SetConsoleOutputCP(CP_UTF8);  // 콘솔 출력 UTF-8로 설정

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
    
    // ---------- 기능6 : 설정 메뉴 ----------
    int seed = time(0) % 999999 + 1;    // 설정을 바꾸지 않으면 매번 다른 시드 (설정 메뉴로 다시 넣을 수 있게 1~999999)
    int rabbitCount = RABBIT_COUNT;
    int foxCount = FOX_COUNT;

    cout << "설정을 바꾸겠습니까? (y/n) : ";
    string answer;
    cin >> answer;
    bool custom = (answer == "y" || answer == "Y");

    if (custom) {
        string maps[3] = {"meadow", "river", "forest"};
        mapName = maps[askNumber("맵 (1 초원, 2 강, 3 숲)", 1, 1, 3) - 1];
        rabbitCount = askNumber("처음 토끼 수", RABBIT_COUNT, 1, 100);
        foxCount = askNumber("처음 여우 수", FOX_COUNT, 0, 30);
        seed = askNumber("난수 시드", 1, 1, 999999);
    }
    srand(seed);    // World를 만들기 전에 시드를 정한다 (생성자가 rand로 풀을 깐다)
    cout << "시드 : " << seed << " (같은 시드와 설정이면 같은 실험이 다시 나온다)" << endl;

    World world;
    if (custom) {
        world.grassRegrow = askNumber("풀 재생 확률(%)", GRASS_REGROW, 0, 100);
        world.rabbitBirth = askNumber("토끼 번식 기준 에너지", RABBIT_BIRTH, 2, 100);
        world.foxBirth = askNumber("여우 번식 기준 에너지", FOX_BIRTH, 2, 200);
        world.maxTurns = askNumber("진행할 턴 수", MAX_TURNS, 1, 1000);
    }

    string mapFile = folder + "Maps/" + mapName + ".txt";
    if (world.loadMap(mapFile)) {
        cout << "맵을 불러왔습니다 : " << mapFile << endl;
    }
    else {
        // 물이 없는 맵으로 시작하면 갈증 규칙이 맞지 않으므로 끝낸다
        cout << "맵 파일을 찾지 못했습니다 : " << mapFile << endl;
        cout << "맵 이름은 meadow, river, forest 중 하나로 입력하세요." << endl;
        return 1;
    }
    world.addRabbits(rabbitCount);  // 토끼 배치
    world.addFoxes(foxCount);       // 여우 배치
    if (foxCount == 0) {
        world.immigrate = 0;        // 여우 없는 실험이면 밖에서도 들어오지 않게 한다
    }

    // 실행할 때 "console" 을 붙이면 콘솔 모드, 아니면 그래픽 창
    if (console) {
        runConsole(world);
    }
    else {
        runGui(world);
    }

    // ---------- 기능6 : 결과 CSV 저장 (맵 이름과 시드를 파일 이름에 넣어 조건별로 비교) ----------
    // 결과 파일은 실행 파일 옆 results 폴더에 모은다 (폴더가 없으면 만든다)
    CreateDirectoryA((folder + "results").c_str(), NULL);
    string csvFile = folder + "results/result_" + mapName + "_" + to_string(seed) + ".csv";
    if (world.saveCsv(csvFile)) {
        cout << "결과를 저장했습니다 : " << csvFile << endl;
    }
    else {
        cout << "결과를 저장하지 못했습니다 : " << csvFile << endl;
    }
    return 0;
}