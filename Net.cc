#ifndef NET
#define NET

#include <string.h>
#include <omnetpp.h>
#include <packet_m.h>

using namespace omnetpp;

class Net: public cSimpleModule {
private:
    cOutVector hopCountVector;
    cStdDev hopCountStats;

    int myIndex;
    int totalNodes;
    bool networkReady;
    cQueue pendingPackets;

public:
    Net();
    virtual ~Net();
protected:
    virtual void initialize();
    virtual void finish();
    virtual void handleMessage(cMessage *msg);
private:
    int getOutputPort(int destination);
    void forwardPacket(Packet *pkt);
};

Define_Module(Net);

#endif /* NET */

Net::Net() {}
Net::~Net() {}

void Net::initialize() {
    hopCountVector.setName("Hop Count");
    hopCountStats.setName("HopCount");

    myIndex      = this->getParentModule()->getIndex();
    totalNodes   = -1;
    networkReady = false;

    Packet *disc = new Packet("discovery", 1);
    disc->setSource(myIndex);
    disc->setDestination(myIndex);
    disc->setHopCount(1); 
    disc->setByteLength(20);
    send(disc, "toLnk$o", 0);
}

void Net::finish() {
    recordScalar("Average hop count", hopCountStats.getMean());
    recordScalar("Max hop count",     hopCountStats.getMax());
    recordScalar("Total nodes",       totalNodes);
}

int Net::getOutputPort(int destination) {
    int clockwise        = (destination - myIndex + totalNodes) % totalNodes;
    int counterclockwise = totalNodes - clockwise;
    return (clockwise <= counterclockwise) ? 1 : 0;
}

void Net::forwardPacket(Packet *pkt) {
    if (pkt->getDestination() == myIndex) {
        hopCountVector.record(pkt->getHopCount());
        hopCountStats.collect(pkt->getHopCount());
        send(pkt, "toApp$o");
    } else {
        int port = getOutputPort(pkt->getDestination());
        pkt->setHopCount(pkt->getHopCount() + 1);
        send(pkt, "toLnk$o", port);
    }
}

void Net::handleMessage(cMessage *msg) {
    Packet *pkt = (Packet *) msg;

    if (pkt->getKind() == 1) {
        if (pkt->getSource() == myIndex) {
            totalNodes   = pkt->getHopCount();
            networkReady = true;
            EV << "Node " << myIndex << " discovered N=" << totalNodes << "\n";
            delete pkt;
            while (!pendingPackets.isEmpty()) {
                forwardPacket((Packet *) pendingPackets.pop());
            }
        } else {
            pkt->setHopCount(pkt->getHopCount() + 1);
            send(pkt, "toLnk$o", 0);
        }
        return;
    }

    if (!networkReady) {
        pendingPackets.insert(pkt);
        return;
    }

    forwardPacket(pkt);
}