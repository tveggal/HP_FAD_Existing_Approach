#include "HPFADVehicleApp.h"
#include "veins/modules/messages/DemoSafetyMessage_m.h"

Define_Module(HPFADVehicleApp);

void HPFADVehicleApp::initialize(int stage) {
    DemoBaseApplLayer::initialize(stage);

    if (stage == 0) {
        // 30% of vehicles are attackers
        isAttacker = uniform(0, 1) < 0.3;
        // Choose attack type (1,2,3)
        attackType = intuniform(1, 3);
        fakeConstantPos = Coord(100, 100, 0);
    }
}

Coord HPFADVehicleApp::generateRandomPosition() {
    return Coord(uniform(0, 1000), uniform(0, 1000), 0);
}

void HPFADVehicleApp::onBSM(DemoSafetyMessage* bsm) {

    Coord realPos = mobility->getCurrentPosition();

    // If attacker, alter pos
    if (isAttacker) {
        if (attackType == 1) {
            // constant bogus
            bsm->setSenderPos(fakeConstantPos);
        }
        else if (attackType == 2) {
            // offset from real
            bsm->setSenderPos(
                Coord(realPos.x + 50, realPos.y + 50, 0));
        }
        else if (attackType == 3) {
            // random position each time
            bsm->setSenderPos(generateRandomPosition());
        }
        // mark BSM as malicious
        bsm->addPar("trueLabel") = 1;
    }
    else {
        // legitimate
        bsm->addPar("trueLabel") = 0;
    }

    // forward to lower layers
    DemoBaseApplLayer::onBSM(bsm);
}
