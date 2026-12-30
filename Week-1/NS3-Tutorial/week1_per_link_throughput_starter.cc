/*
 * Week 1 starter:
 * n0 ---- link0 ---- n1 ---- link1 ---- n2
 *
 * Copy to ns-3/scratch/per_link_throughput.cc, then run:
 *   ./ns3 run "scratch/per_link_throughput --dataRate=4Mbps"
 */

#include "ns3/applications-module.h"
#include "ns3/core-module.h"
#include "ns3/internet-module.h"
#include "ns3/network-module.h"
#include "ns3/point-to-point-module.h"
#include "ns3/flow-monitor-module.h"

#include <algorithm>
#include <iostream>
#include <string>
#include <vector>

using namespace ns3;
using namespace std;

struct Link
{
    string name;
    double capacityMbps;
    uint64_t txBytes = 0;
    uint64_t droppedPackets=0;
};

vector<Link> links;
double measurementStart = 0.0;
double measurementEnd = 0.0;

Ptr<PacketSink> g_receiver;
uint64_t receiverBytesAtEnd = 0;

void
CaptureReceiverBytes()
{
    receiverBytesAtEnd = g_receiver->GetTotalRx();
}

void
CountTxBytes(uint32_t index, Ptr<const Packet> packet)
{
    double now = Simulator::Now().GetSeconds();
    if (now >= measurementStart && now < measurementEnd)
    {
        links[index].txBytes += packet->GetSize();
    }
}

void
CountQueueDrop(uint32_t index, Ptr<const Packet> packet)
{
    double now = Simulator::Now().GetSeconds();

    if (now >= measurementStart && now < measurementEnd)
    {
        links[index].droppedPackets++;
    }
}

int
main(int argc, char* argv[])
{
    // TODO 1: Make start and duration configurable.
    double start = 1.0;
    double duration = 9.0;
    string link0Rate = "5Mbps";
    string link1Rate = "10Mbps";
    string link0Delay = "2ms";
    string link1Delay="2ms";
    string offeredRate = "4Mbps";
    uint32_t packetSize = 1024;
    bool csv = false;
    string queueSize = "100p";

    uint32_t seed = 1;
    uint64_t run = 1;

    CommandLine command(__FILE__);
    command.AddValue("start","Traffic start time in seconds ",start);
    command.AddValue("duration", "Traffic duration in seconds", duration);


    command.AddValue("link0Delay", "Delay on link n0-n1", link0Delay);
    command.AddValue("link1Delay", "Delay on link n1-n2", link1Delay);
    command.AddValue("link0Rate", "Capacity of link n0-n1", link0Rate);
    command.AddValue("link1Rate", "Capacity of link n1-n2", link1Rate);
   
    command.AddValue("dataRate", "Offered UDP rate", offeredRate);
    command.AddValue("packetSize", "UDP payload size", packetSize);
    command.AddValue("csv", "Print CSV row only", csv);
    command.AddValue("queueSize", "Maximum queue size", queueSize);
    command.AddValue("seed", "Random number generator seed", seed);
    command.AddValue("run", "Random number generator run number", run);
    command.Parse(argc, argv);
    RngSeedManager::SetSeed(seed);
    RngSeedManager::SetRun(run);

    measurementStart = start;
    measurementEnd = start + duration;

    // TODO 2: Add a queue-size option and configure both point-to-point queues.
    // TODO 3: Add a seed option and set it with RngSeedManager.
    NodeContainer nodes;
    nodes.Create(3);

    PointToPointHelper link0;
    link0.SetDeviceAttribute("DataRate", StringValue(link0Rate));
    link0.SetChannelAttribute("Delay", StringValue(link0Delay));
    link0.SetQueue("ns3::DropTailQueue<Packet>",
               "MaxSize",
               QueueSizeValue(QueueSize(queueSize)));


    // TODO 4: Allow link0Delay and link1Delay to be configured independently.
    PointToPointHelper link1;
    link1.SetDeviceAttribute("DataRate", StringValue(link1Rate));
    link1.SetChannelAttribute("Delay", StringValue(link1Delay));
    link1.SetQueue("ns3::DropTailQueue<Packet>",
               "MaxSize",
               QueueSizeValue(QueueSize(queueSize)));


    NetDeviceContainer devices0 = link0.Install(nodes.Get(0), nodes.Get(1));
    NetDeviceContainer devices1 = link1.Install(nodes.Get(1), nodes.Get(2));

    InternetStackHelper stack;
    stack.Install(nodes);

    Ipv4AddressHelper address;
    address.SetBase("10.1.1.0", "255.255.255.0");
    address.Assign(devices0);

    address.SetBase("10.1.2.0", "255.255.255.0");
    Ipv4InterfaceContainer addresses1 = address.Assign(devices1);

    Ipv4GlobalRoutingHelper::PopulateRoutingTables();

    // TODO 5: Add sequence numbers or a packet counter to measure packet loss.
   uint32_t packetsSent = 0;
uint32_t packetsReceived = 0;
uint32_t packetsLost = 0;
double lossRatio = 0.0;

    FlowMonitorHelper flowHelper;
    Ptr<FlowMonitor> monitor = flowHelper.InstallAll();
    uint16_t port = 9;
    PacketSinkHelper sink("ns3::UdpSocketFactory",
                          InetSocketAddress(Ipv4Address::GetAny(), port));
    ApplicationContainer sinkApp = sink.Install(nodes.Get(2));
    sinkApp.Start(Seconds(0));
    sinkApp.Stop(Seconds(start + duration + 1.0));

    Ptr<PacketSink> receiver = sinkApp.Get(0)->GetObject<PacketSink>();
    g_receiver = receiver;

    OnOffHelper udp("ns3::UdpSocketFactory",
                    InetSocketAddress(addresses1.GetAddress(1), port));
    udp.SetConstantRate(DataRate(offeredRate), packetSize);

    ApplicationContainer sourceApp = udp.Install(nodes.Get(0));
    sourceApp.Start(Seconds(start));
    sourceApp.Stop(Seconds(start + duration));

    double link0Capacity =
        DataRate(link0Rate).GetBitRate() / 1000000.0;
    double link1Capacity =
        DataRate(link1Rate).GetBitRate() / 1000000.0;

   links = {
    {"n0->n1", link0Capacity, 0, 0},
    {"n1->n0", link0Capacity, 0, 0},
    {"n1->n2", link1Capacity, 0, 0},
    {"n2->n1", link1Capacity, 0, 0}
};

    // TODO 6: Register both directions of both links and count queue drops.
 devices0.Get(0)->TraceConnectWithoutContext(
    "PhyTxEnd", MakeBoundCallback(&CountTxBytes, 0));

devices0.Get(1)->TraceConnectWithoutContext(
    "PhyTxEnd", MakeBoundCallback(&CountTxBytes, 1));

devices1.Get(0)->TraceConnectWithoutContext(
    "PhyTxEnd", MakeBoundCallback(&CountTxBytes, 2));

devices1.Get(1)->TraceConnectWithoutContext(
    "PhyTxEnd", MakeBoundCallback(&CountTxBytes, 3));



    devices0.Get(0)->GetObject<PointToPointNetDevice>()
    ->GetQueue()->TraceConnectWithoutContext(
        "Drop", MakeBoundCallback(&CountQueueDrop, 0));

devices0.Get(1)->GetObject<PointToPointNetDevice>()
    ->GetQueue()->TraceConnectWithoutContext(
        "Drop", MakeBoundCallback(&CountQueueDrop, 1));

devices1.Get(0)->GetObject<PointToPointNetDevice>()
    ->GetQueue()->TraceConnectWithoutContext(
        "Drop", MakeBoundCallback(&CountQueueDrop, 2));

devices1.Get(1)->GetObject<PointToPointNetDevice>()
    ->GetQueue()->TraceConnectWithoutContext(
        "Drop", MakeBoundCallback(&CountQueueDrop, 3));



    Simulator::Schedule(Seconds(measurementEnd), &CaptureReceiverBytes);
    Simulator::Stop(Seconds(start + duration + 2));
    Simulator::Run();


 


    monitor->CheckForLostPackets();

Ptr<Ipv4FlowClassifier> classifier =
    DynamicCast<Ipv4FlowClassifier>(flowHelper.GetClassifier());

auto stats = monitor->GetFlowStats();

for (auto i = stats.begin(); i != stats.end(); ++i)
{
    Ipv4FlowClassifier::FiveTuple t =
        classifier->FindFlow(i->first);

    if (t.protocol == 17 && t.destinationPort == port)
    {
          packetsSent = i->second.txPackets;
packetsReceived = i->second.rxPackets;
packetsLost = i->second.lostPackets;

lossRatio = packetsSent > 0
                ? static_cast<double>(packetsLost) / packetsSent
                : 0.0;
        std::cout << "Packets sent: " << packetsSent << "\n";
        std::cout << "Packets received: " << packetsReceived << "\n";
        std::cout << "Packets lost: " << packetsLost << "\n";
        std::cout << "Packet loss: " << lossRatio * 100.0 << "%\n";
        
    }
}

    double link0Mbps =
        links[0].txBytes * 8.0 / (duration * 1000000.0);
    double link1Mbps =
        links[2].txBytes * 8.0 / (duration * 1000000.0);


        double reverse0Mbps =
    links[1].txBytes * 8.0 / (duration * 1000000.0);

double reverse1Mbps =
    links[3].txBytes * 8.0 / (duration * 1000000.0);

double reverse0Util = reverse0Mbps / link0Capacity;
double reverse1Util = reverse1Mbps / link1Capacity;
    double goodputMbps =
    receiverBytesAtEnd * 8.0 / (duration * 1000000.0);
    double link0Util = link0Mbps / link0Capacity;
    double link1Util = link1Mbps / link1Capacity;
    double mlu = max(link0Util, link1Util);

    if (csv)
    {
        // TODO 7: Extend this row with loss, utilization, MLU, and drop counts.
        cout << DataRate(offeredRate).GetBitRate() / 1000000.0 << ","
         << link0Mbps << ","
         << link1Mbps << ","
         << reverse0Mbps << ","
         << reverse1Mbps << ","
         << goodputMbps << ","
         << lossRatio * 100.0 << ","
         << link0Util << ","
         << link1Util << ","
         << mlu << ","
         << links[0].droppedPackets << ","
         << links[1].droppedPackets << ","
         << links[2].droppedPackets << ","
         << links[3].droppedPackets << "\n";
}
    
    else
    {
        cout << "Link\tCapacity\tThroughput\tUtilization\n";
        cout << "n0->n1\t" << link0Capacity << " Mbps\t"
             << link0Mbps << " Mbps\t" << link0Util << "\n";
        cout << "n1->n2\t" << link1Capacity << " Mbps\t"
             << link1Mbps << " Mbps\t" << link1Util << "\n";
        cout << "MLU=" << mlu << "  Goodput=" << goodputMbps << " Mbps\n";
        cout<<"Reverse0util=  "<<reverse0Util<<"  Reverse1util=   "<<reverse1Util;
    }

    Simulator::Destroy();
    return 0;
}
