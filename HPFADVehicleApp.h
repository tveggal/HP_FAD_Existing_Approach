#pragma once

#include "veins/modules/application/ieee80211p/DemoBaseApplLayer.h"
using namespace veins;

class HPFADVehicleApp : public DemoBaseApplLayer {
protected:
    virtual void initialize(int stage) override;
    virtual void onBSM(DemoSafetyMessage* bsm) override;

    bool isAttacker;
    int attackType;
    Coord fakeConstantPos;

    Coord generateRandomPosition();
};
