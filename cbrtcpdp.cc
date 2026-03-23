#include "ns3/applications-module.h"
#include "ns3/core-module.h"
#include "ns3/flow-monitor-module.h"
#include "ns3/internet-module.h"
#include "ns3/network-module.h"
#include "ns3/point-to-point-module.h"
#include "ns3/traffic-control-module.h"

using namespace ns3;

NS_LOG_COMPONENT_DEFINE("TrafficControlExample");

int
main(int argc, char* argv[])
{
    double simulationTime = 10; // seconds
    std::string transportProt = "Tcp";
    std::string socketType;

    CommandLine cmd(__FILE__);
    cmd.AddValue("transportProt", "Transport protocol to use: Tcp, Udp", transportProt);
    cmd.Parse(argc, argv);

    if (transportProt == "Tcp")
    {
        socketType = "ns3::TcpSocketFactory";
    }
    else
    {
        socketType = "ns3::UdpSocketFactory";
    }

    NodeContainer nodes;
    nodes.Create(7);

    PointToPointHelper pointToPoint;
    pointToPoint.SetDeviceAttribute("DataRate", StringValue("10Mbps"));
    pointToPoint.SetChannelAttribute("Delay", StringValue("2ms"));
    pointToPoint.SetQueue("ns3::DropTailQueue", "MaxSize", StringValue("1p"));

    NetDeviceContainer devices02, devices21, devices23, devices15, devices34, devices56, devices46;
    devices02 = pointToPoint.Install(nodes.Get(0),nodes.Get(2));
    devices21 = pointToPoint.Install(nodes.Get(2),nodes.Get(1));
    devices23 = pointToPoint.Install(nodes.Get(2),nodes.Get(3));
    devices15 = pointToPoint.Install(nodes.Get(1),nodes.Get(5));
    devices34 = pointToPoint.Install(nodes.Get(3),nodes.Get(4));
    devices56 = pointToPoint.Install(nodes.Get(5),nodes.Get(6));
    devices46 = pointToPoint.Install(nodes.Get(4),nodes.Get(6));

    InternetStackHelper stack;
    stack.Install(nodes);
    
    
    Ipv4AddressHelper address;
    address.SetBase("10.1.1.0", "255.255.255.0");
    Ipv4InterfaceContainer interfaces02 = address.Assign(devices02);
    
    address.SetBase("10.1.2.0", "255.255.255.0");
    Ipv4InterfaceContainer interfaces21 = address.Assign(devices21);
    
    address.SetBase("10.1.3.0", "255.255.255.0");
    Ipv4InterfaceContainer interfaces23 = address.Assign(devices23);
    
    address.SetBase("10.1.4.0", "255.255.255.0");
    Ipv4InterfaceContainer interfaces15 = address.Assign(devices15);
   
    address.SetBase("10.1.5.0", "255.255.255.0");
    Ipv4InterfaceContainer interfaces34 = address.Assign(devices34);
    
    address.SetBase("10.1.6.0", "255.255.255.0");
    Ipv4InterfaceContainer interfaces56 = address.Assign(devices56);
    
    address.SetBase("10.1.7.0", "255.255.255.0");
    Ipv4InterfaceContainer interfaces46 = address.Assign(devices46);
    
    Ipv4GlobalRoutingHelper::PopulateRoutingTables();

    
    

    // Flow
    uint16_t port = 7;
    Address localAddress(InetSocketAddress(Ipv4Address::GetAny(), port));
    PacketSinkHelper packetSinkHelper(socketType, localAddress);
    ApplicationContainer sinkApp = packetSinkHelper.Install(nodes.Get(6));

    sinkApp.Start(Seconds(0));
    sinkApp.Stop(Seconds(simulationTime + 0.1));
    

    uint32_t payloadSize = 1448;
    
    OnOffHelper onoff(socketType, Ipv4Address::GetAny());
    onoff.SetAttribute("OnTime", StringValue("ns3::ConstantRandomVariable[Constant=1]"));
    onoff.SetAttribute("OffTime", StringValue("ns3::ConstantRandomVariable[Constant=0]"));
    onoff.SetAttribute("PacketSize", UintegerValue(payloadSize));
    onoff.SetAttribute("DataRate", StringValue("50Mbps")); // bit/s
    ApplicationContainer apps;

    InetSocketAddress rmt(interfaces15.GetAddress(1), port);
    onoff.SetAttribute("Remote", AddressValue(rmt));
    onoff.SetAttribute("Tos", UintegerValue(0xb8));
    apps.Add(onoff.Install(nodes.Get(4)));
    apps.Start(Seconds(1));
    apps.Stop(Seconds(simulationTime + 0.1));
    
    // tcpFlow
    uint16_t porttcp = 9;
    Address localAddresstcp(InetSocketAddress(Ipv4Address::GetAny(), porttcp));
    PacketSinkHelper packetSinkHelpertcp(socketType, localAddresstcp);
    ApplicationContainer sinkApptcp = packetSinkHelpertcp.Install(nodes.Get(0));

    sinkApp.Start(Seconds(0));
    sinkApp.Stop(Seconds(simulationTime + 0.1));
  
    Config::SetDefault("ns3::TcpSocket::SegmentSize", UintegerValue(payloadSize));
    
    OnOffHelper onofftcp(socketType, Ipv4Address::GetAny());
    onofftcp.SetAttribute("OnTime", StringValue("ns3::ConstantRandomVariable[Constant=1]"));
    onofftcp.SetAttribute("OffTime", StringValue("ns3::ConstantRandomVariable[Constant=0]"));
    onofftcp.SetAttribute("PacketSize", UintegerValue(payloadSize));
    onofftcp.SetAttribute("DataRate", StringValue("50Mbps")); // bit/s
    ApplicationContainer appstcp;

    InetSocketAddress rmttcp(interfaces46.GetAddress(1), porttcp);
    onofftcp.SetAttribute("Remote", AddressValue(rmt));
    onofftcp.SetAttribute("Tos", UintegerValue(0xb8));
    appstcp.Add(onoff.Install(nodes.Get(4)));
    appstcp.Start(Seconds(1));
    appstcp.Stop(Seconds(simulationTime + 0.1));

    FlowMonitorHelper flowmon;
    
    Ptr<FlowMonitor> monitor = flowmon.InstallAll();

    Simulator::Stop(Seconds(simulationTime + 5));
    Simulator::Run();

    Ptr<Ipv4FlowClassifier> classifier = DynamicCast<Ipv4FlowClassifier>(flowmon.GetClassifier());
    std::map<FlowId, FlowMonitor::FlowStats> stats = monitor->GetFlowStats();
    std::cout << std::endl << "*** Flow monitor statistics ***" << std::endl;
    std::cout << "  Tx Packets/Bytes:   " << stats[1].txPackets << " / " << stats[1].txBytes
              << std::endl;
    std::cout << "  Offered Load: "
              << stats[1].txBytes * 8.0 /
                     (stats[1].timeLastTxPacket.GetSeconds() -
                      stats[1].timeFirstTxPacket.GetSeconds()) /
                     1000000
              << " Mbps" << std::endl;
    std::cout << "  Rx Packets/Bytes:   " << stats[1].rxPackets << " / " << stats[1].rxBytes
              << std::endl;
  
    std::cout << "  Throughput: "
              << stats[1].rxBytes * 8.0 /
                     (stats[1].timeLastRxPacket.GetSeconds() -
                      stats[1].timeFirstRxPacket.GetSeconds()) /
                     1000000
              << " Mbps" << std::endl;
    std::cout << "  Mean delay:   " << stats[1].delaySum.GetSeconds() / stats[1].rxPackets
              << std::endl;
    std::cout << "  Mean jitter:   " << stats[1].jitterSum.GetSeconds() / (stats[1].rxPackets - 1)
              << std::endl;
    
    Simulator::Destroy();

    return 0;
}
