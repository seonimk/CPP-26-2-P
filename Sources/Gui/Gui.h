#pragma once

class World;    // 전방 선언

// 그래픽 창을 열고 설정한 턴 수(world.maxTurns)까지 시뮬레이션을 진행하며 그린다 (창은 닫을 때까지 열려 있음)
void runGui(World& world);