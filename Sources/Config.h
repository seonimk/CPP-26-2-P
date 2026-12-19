#pragma once

// 격자 크기, 풀 재생 확률
const int WIDTH = 20;           // 격자 가로 칸 수
const int HEIGHT = 16;          // 격자 세로 칸 수
const int GRASS_START = 50;     // 처음에 풀이 있을 확률(%)
const int GRASS_REGROW = 4;     // 풀이 없는 칸에 매 턴 풀이 다시 날 확률(%)

// 토끼 관련 상수
const int RABBIT_COUNT = 15;    // 처음 토끼 수
const int RABBIT_ENERGY = 6;    // 토끼 시작 에너지
const int RABBIT_EAT = 4;       // 풀을 먹으면 얻는 에너지
const int RABBIT_BIRTH = 10;    // 이 에너지 이상이면 새끼를 낳음

// 여우 관련 상수
const int FOX_COUNT = 3;        // 처음 여우 수
const int FOX_ENERGY = 20;      // 여우 시작 에너지
const int FOX_EAT = 8;          // 토끼를 잡아먹으면 얻는 에너지
const int FOX_BIRTH = 60;       // 이 에너지 이상이면 새끼를 낳음
const int FOX_SIGHT = 3;        // 여우가 토끼를 볼 수 있는 거리 (상하좌우 칸 수). 이 안의 토끼를 쫓아간다

// 실행 턴 수
const int MAX_TURNS = 200;       // 이 턴까지만 진행

// 성체 나이 (이 나이부터 번식 가능)
const int RABBIT_ADULT_AGE = 5;     // 토끼는 5턴
const int FOX_ADULT_AGE = 12;       // 여우는 12턴 (토끼보다 약 2.5배 늦게 자람)

// 지형 기호 (맵 파일에서 쓰는 글자)
const char LAND = '.';      // 땅
const char WATER = '~';     // 물
const char TREE = 'T';      // 나무 (숲)
const char BURROW = 'o';    // 토끼 굴

// 지형 규칙
const int TREE_CATCH = 50;  // 나무 칸에 숨은 토끼를 잡을 확률(%)
const int THIRST_MAX = 30;  // 이 턴 수보다 오래 물을 못 마시면 목말라 죽는다.

const int DROUGHT_EVERY = 50; // 이 턴마다 멈추고 가뭄을 일으킬지 묻는다.
const int DROUGHT_GRASS = 50; // 가뭄이 오면 풀이 있는 칸마다 이 확률(%)로 풀이 마른다.
const int DROUGHT_DRY = 6;    // 가뭄 뒤 이 턴 수 동안 풀이 다시 자라지 않는다 (토끼가 0마리인 기간 5% 이하를 지키면서 감소 효과가 가장 큰 값)

// 최대 나이 (나이 = 살아온 턴 수. 이 턴 수를 넘으면 늙어 죽는다)
const int RABBIT_MAX_AGE = 60;      // 토끼는 60턴 (성체가 되는 5턴의 12배)
const int FOX_MAX_AGE = 150;        // 여우는 150턴 (성체가 되는 12턴의 약 12배)

// 외부 유입 : 토끼나 여우가 0마리가 되면 매 턴 이 확률(%)로 주변 지역에서 한 마리가 들어온다 (평균 약 20턴 뒤)
const int IMMIGRATE = 5;