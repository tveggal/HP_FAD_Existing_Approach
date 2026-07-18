#include "HPFADDetector.h"
#include "veins/modules/messages/DemoSafetyMessage_m.h"

Define_Module(HPFADDetector);

void HPFADDetector::initialize(int stage) {
    DemoBaseApplLayer::initialize(stage);

    if (stage == 0) {
        // open CSV dataset
        logFile.open("bsm_dataset.csv");
        logFile << "VehID,PosX,PosY,SpeedX,SpeedY,"
                  "DiffPosX,DiffPosY,DiffSpeedX,DiffSpeedY,"
                  "TrueLabel\n";
    }
}

void HPFADDetector::onBSM(DemoSafetyMessage* bsm) {

    int vehId = bsm->getSenderAddress(); 

    Coord pos = bsm->getSenderPos();  
    Coord speed = mobility->getSpeed(); // actual vehicle speed

    auto &state = vehicleStates[vehId];

    double diffPosX = 0, diffPosY = 0;
    double diffSpeedX = 0, diffSpeedY = 0;

    if (state.initialized) {
        diffPosX = fabs(pos.x - state.lastPosX);
        diffPosY = fabs(pos.y - state.lastPosY);
        diffSpeedX = fabs(speed.x - state.lastSpeedX);
        diffSpeedY = fabs(speed.y - state.lastSpeedY);
    }

    state.lastPosX = pos.x;
    state.lastPosY = pos.y;
    state.lastSpeedX = speed.x;
    state.lastSpeedY = speed.y;
    state.initialized = true;

    int trueLabel = bsm->par("trueLabel").intValue();

    logFile << vehId << ","
            << pos.x << "," << pos.y << ","
            << speed.x << "," << speed.y << ","
            << diffPosX << "," << diffPosY << ","
            << diffSpeedX << "," << diffSpeedY << ","
            << trueLabel << "\n";
}
