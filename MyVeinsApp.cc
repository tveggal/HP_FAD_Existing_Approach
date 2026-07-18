//
// Copyright (C) 2016 David Eckhoff <david.eckhoff@fau.de>
//
// Documentation for these modules is at http://veins.car2x.org/

// SPDX-License-Identifier: GPL-2.0-or-later
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation; either version 2 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program; if not, write to the Free Software
// Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
//

#include "veins/modules/application/traci/MyVeinsApp.h"

using namespace veins;

Define_Module(veins::MyVeinsApp);

std::ofstream veins::MyVeinsApp::logFile;
bool veins::MyVeinsApp::isWritten = false;

void MyVeinsApp::initialize(int stage)
{
    DemoBaseApplLayer::initialize(stage);
    if (stage == 0)
    {
        EV << "Initializing " << par("appName").stringValue() << std::endl;

        if (auto* recvMob = veins::TraCIMobilityAccess().get(getParentModule())) {
            receiverSId = recvMob->getExternalId();
            receiverVId = extractNumericIdFromSId(receiverSId);
        }
        else {
            receiverSId = "";
            receiverVId = -1;
        }
        // 10% malicious
        isAttacker = uniform(0, 1) < 0.25;
        attackType = intuniform(1,3);
        mobility = TraCIMobilityAccess().get(getParentModule());

        if (!logFile.is_open()) {
            logFile.open("bsm_dataset_25_percent.csv", std::ios::app);
        }

        if (!isWritten) {
            logFile << "VehID,PosX,PosY,"
                    << "DiffPosX,DiffPosY,DiffSpeedX,DiffSpeedY,"
                    << "RuleLabel,AttackType\n";
            isWritten = true;
        }
    }
    else if (stage == 1) {
        // Initializing members that require initialized other modules goes here
    }
}

void MyVeinsApp::finish()
{
    DemoBaseApplLayer::finish();
}


void MyVeinsApp::populateWSM(BaseFrame1609_4* wsm, LAddress::L2Type rcvId, int serial)
{
    DemoBaseApplLayer::populateWSM(wsm, rcvId, serial);

    auto* bsm = dynamic_cast<DemoSafetyMessage*>(wsm);
    if (!bsm) return;

    if (auto* mob = veins::TraCIMobilityAccess().get(getParentModule())) {
        bsm->setSenderId(mob->getExternalId().c_str());
    }
    else {
        bsm->setSenderId("");
    }

    if (isAttacker) {
        if (attackType == 2) {      // Offset
            Coord realPos = mobility->getPositionAt(simTime());
            realPos += Coord(uniform(400, 500), uniform(400, 500), 0);
            double realSpeed = mobility->getSpeed();
            realSpeed *= uniform(2.3, 2.7);

            bsm->setSenderPos(realPos);
            bsm->setSenderSpeed(Coord(realSpeed, realSpeed, realSpeed));
            bsm->setTrueLabel(1);
        }
    }
    else {
        bsm->setTrueLabel(0);
    }
}

int MyVeinsApp::extractNumericIdFromSId(const std::string& sid)
{
    size_t pos = sid.find_last_of('.');
    if (pos == std::string::npos || pos + 1 >= sid.size())
        return -1;

    try {
        return std::stoi(sid.substr(pos + 1));
    }
    catch (...) {
        return -1;
    }
}

void MyVeinsApp::onBSM(DemoSafetyMessage* bsm)
{
    const std::string senderSId = bsm->getSenderId();
    const int senderVId = extractNumericIdFromSId(senderSId);
    if (senderVId < 0) return;

    double posX = bsm->getSenderPos().x;
    double posY = bsm->getSenderPos().y;
    auto &state = vehicleStates[senderVId];

    double diffPosX = 0;
    double diffPosY = 0;
    double diffSpeedX = 0;
    double diffSpeedY = 0;
    double velX, velY, deltaT;
    int ruleLabel = 0;   // 0 = normal, 1 = malicious
    simtime_t currentTime = simTime();

    if (state.initialized) {
        deltaT = (currentTime - state.lastTime).dbl();
        velX = 0;
        velY = 0;
        if (deltaT > 0) {
            velX = (posX - state.lastPosX)/ deltaT;
            velY = (posY - state.lastPosY)/ deltaT;
        }
        diffPosX = fabs(posX - state.lastPosX);
        diffPosY = fabs(posY - state.lastPosY);
        diffSpeedX = fabs(velX - state.lastVelX);
        diffSpeedY = fabs(velY - state.lastVelY);

        bool zeroPositionChange = (diffPosX < 0.001 && diffPosY < 0.001);
        bool nonZeroSpeedChange = (diffSpeedX > 0.01 || diffSpeedY > 0.01);

        if (zeroPositionChange && nonZeroSpeedChange) {
            ruleLabel = 1;
        }
    }

    state.lastPosX = posX;
    state.lastPosY = posY;
    state.lastVelX = velX;
    state.lastVelY = velY;
    state.lastTime = currentTime;
    state.initialized = true;

    logFile << senderVId << ","
            << posX << "," << posY << ","
            << diffPosX << "," << diffPosY << ","
            << diffSpeedX << "," << diffSpeedY << ","
            << ruleLabel << ","
            << bsm->getTrueLabel() << "\n";
}

void MyVeinsApp::onWSM(BaseFrame1609_4* wsm)
{
    // Your application has received a data message from another car or RSU
    // code for handling the message goes here, see TraciDemo11p.cc for examples
}

void MyVeinsApp::onWSA(DemoServiceAdvertisment* wsa)
{
    // Your application has received a service advertisement from another car or RSU
    // code for handling the message goes here, see TraciDemo11p.cc for examples
}

void MyVeinsApp::handleSelfMsg(cMessage* msg)
{
    DemoBaseApplLayer::handleSelfMsg(msg);
    // this method is for self messages (mostly timers)
    // it is important to call the DemoBaseApplLayer function for BSM and WSM transmission
}

void MyVeinsApp::handlePositionUpdate(cObject* obj)
{
    DemoBaseApplLayer::handlePositionUpdate(obj);
    // the vehicle has moved. Code that reacts to new positions goes here.
    // member variables such as currentPosition and currentSpeed are updated in the parent class
}
