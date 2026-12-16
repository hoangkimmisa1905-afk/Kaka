#include "../src/CubeController.hpp"
#include <cassert>
#include <iostream>
using namespace Zono;

int main() {
    CubeObservation o;
    o.onGround = true;
    o.horizontalSpeed = 9.f;
    o.nearestFloorHazardDistance = -1.f;
    assert(decideCube(o).action == CubeAction::NoHazard);

    o.nearestFloorHazardDistance = 150.f;
    assert(decideCube(o).action == CubeAction::Wait);

    o.nearestFloorHazardDistance = 70.f;
    assert(decideCube(o).action == CubeAction::Jump);

    o.ceilingBlocksJump = true;
    assert(decideCube(o).action == CubeAction::CeilingBlocked);

    o.ceilingBlocksJump = false;
    o.onGround = false;
    assert(decideCube(o).action == CubeAction::Airborne);

    std::cout << "Zono Cube controller tests passed\n";
}
