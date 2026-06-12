#ifndef LNK
#define LNK

#include <string.h>
#include <omnetpp.h>
#include <packet_m.h>

using namespace omnetpp;

class Lnk: public cSimpleModule {
private:
    cQueue buffer;
    cMessage *endServiceEvent;
    simtime_t serviceTime;
    cOutVector bufferSizeVector; 
    long totalBitsSent;          

public:
    Lnk();
    virtual ~Lnk();
protected:
    virtual void initialize();
    virtual void finish();
    virtual void handleMessage(cMessage *msg);
};

Define_Module(Lnk);

#endif /* LNK */

Lnk::Lnk() {
    endServiceEvent = NULL;
}

Lnk::~Lnk() {
    cancelAndDelete(endServiceEvent);
}

void Lnk::initialize() {
    endServiceEvent = new cMessage("endService");
    bufferSizeVector.setName("Buffer Size");
    totalBitsSent = 0;
}

void Lnk::finish() {

    double datarate = gate("toOut$o")->getTransmissionChannel()->getNominalDatarate();

    double utilization = totalBitsSent / (datarate * simTime().dbl());

    recordScalar("Link utilization", utilization);  
    recordScalar("Total bits sent", totalBitsSent);
    recordScalar("Max buffer size", buffer.getLength()); 
}

void Lnk::handleMessage(cMessage *msg) {
    if (msg == endServiceEvent) {
        if (!buffer.isEmpty()) {
            Packet* pkt = (Packet*) buffer.pop();
            bufferSizeVector.record(buffer.getLength());

            totalBitsSent += pkt->getBitLength();

            send(pkt, "toOut$o");
            serviceTime = pkt->getDuration();
            scheduleAt(simTime() + serviceTime, endServiceEvent);
        }
    } else {
        if (msg->arrivedOn("toNet$i")) {
            buffer.insert(msg);
            bufferSizeVector.record(buffer.getLength());
            if (!endServiceEvent->isScheduled()) {
                scheduleAt(simTime() + 0, endServiceEvent);
            }
        } else {
            send(msg, "toNet$o");
        }
    }
}