#pragma once

#include <map>
#include <fstream>
#include "veins/modules/application/ieee80211p/DemoBaseApplLayer.h"

using namespace veins;

struct VehicleState {
    double lastPosX = 0;
    double lastPosY = 0;
    double lastSpeedX = 0;
    double lastSpeedY = 0;
    bool initialized = false;
};

class HPFADDetector : public DemoBaseApplLayer {
protected:
    std::map<int, VehicleState> vehicleStates;
    std::ofstream logFile;

    virtual void initialize(int stage) override;
    virtual void onBSM(DemoSafetyMessage* bsm) override;
};
