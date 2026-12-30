# Week 1 – NS-3 Implementation Notes

This is where I'm keeping track of what I learned and implemented while working through the Week 1 NS-3 tasks. Instead of just documenting the final output, I've included what the different files do, how the simulation works, and what I observed from the experiments.

## 1. Understanding the simulation

I started with a simple three-node topology:

```text
n0 -------- n1 -------- n2
       5 Mbps     10 Mbps
```

- `n0` acts as the UDP traffic source.
- `n1` acts as the router, forwarding packets.
- `n2` is the receiver.

The idea is to send traffic from `n0` to `n2` through `n1` and observe how the two links behave.

One important thing I understood here is that the throughput of the entire path is affected by its bottleneck link. Even if one link has a higher capacity, the lower-capacity link can restrict the traffic that reaches the receiver.

## 2. What each file does

| File | What I used it for |
|---|---|
| `week1_per_link_throughput_starter.cc` | Main NS-3 simulation code. It creates the topology, configures links, generates UDP traffic, and collects metrics. |
| `run_sweep.sh` | Runs the simulation repeatedly with different offered traffic rates. |
| `plot_sweep.py` | Reads the generated CSV and creates plots to help understand the results. |
| `sweep.csv` | Stores the results from the offered-load experiments. |
| `offered_load_vs_goodput.png` | Shows how much useful data reaches the receiver as offered load increases. |
| `offered_load_vs_throughput.png` | Compares throughput on the two links. |
| `offered_load_vs_loss.png` | Shows how packet loss changes with offered load. |
| `offered_load_vs_utilization.png` | Shows how much of each link's capacity is being used. |

## 3. Things I learned while implementing it

### Link throughput

I used the `PhyTxEnd` trace to count the bytes transmitted by each network device.

The basic calculation is:

```text
Throughput = (Bytes transmitted × 8) / Measurement time
```

I also learned that throughput and goodput are not the same thing:

- **Throughput** measures the data transmitted over a link.
- **Goodput** measures the useful data successfully received by the application.

### Link utilization

Utilization tells us how much of a link's available capacity is being used.

```text
Utilization = Throughput / Link Capacity
```

For example, if a 5 Mbps link carries approximately 5 Mbps, its utilization is close to 100%.

### Maximum Link Utilization (MLU)

MLU is the highest utilization among the links being monitored.

It helps identify which link is under the most pressure and is useful for spotting a bottleneck.

### FlowMonitor

I used NS-3's FlowMonitor to collect flow-level statistics such as:

- Packets transmitted
- Packets received
- Packets lost
- Packet loss percentage

One thing to keep in mind is that these are FlowMonitor statistics for the flow, not direct measurements of queue drops.

## 4. Experiments I tried

### Experiment 1 – Increasing offered load

I varied the offered UDP traffic rate from 1 Mbps to 15 Mbps while keeping the link capacities fixed at 5 Mbps and 10 Mbps.

What I observed:

- At lower offered loads, the throughput increases along with the traffic rate.
- As the offered load approaches the 5 Mbps bottleneck capacity, the link becomes heavily utilized.
- Beyond that point, throughput cannot keep increasing at the same rate.
- Packet loss starts increasing as the offered load exceeds what the path can handle.

This helped me understand why increasing the amount of traffic sent does not necessarily increase the amount of useful data received.

### Experiment 2 – Swapping link capacities

I tested two configurations at an offered load of 8 Mbps:

| Configuration | Link 0 | Link 1 |
|---|---:|---:|
| Baseline | 5 Mbps | 10 Mbps |
| Swapped | 10 Mbps | 5 Mbps |

The bottleneck moved when I swapped the capacities.

In the baseline configuration, Link 0 was close to full utilization. After swapping, Link 1 became the bottleneck.

This showed me that the location of the bottleneck depends on the capacity of the individual links, not just the total capacity available across the path.

### Experiment 3 – Changing queue size

I tested queue sizes of 5, 20, and 100 packets at an offered load of 8 Mbps.

| Queue size | Packet loss |
|---|---:|
| 5 packets | 30.44% |
| 20 packets | 30.24% |
| 100 packets | 29.16% |

The link throughput stayed almost the same because the bottleneck capacity did not change.

However, the packet loss decreased slightly as the queue size increased. This helped me understand how queue capacity can affect packet loss when traffic exceeds the available link capacity.

**Note:** I also added queue-drop counters using trace callbacks, but they remained at zero in my experiments. I haven't independently validated that tracing, so I am not treating those counters as confirmed queue-drop measurements.

## 5. A few implementation details

Some of the things I had to understand while working with NS-3:

- `PointToPointHelper` is used to configure point-to-point links.
- `InternetStackHelper` installs the Internet protocol stack on nodes.
- `Install()` creates and installs network devices on the nodes.
- `NetDevice` represents the network interface attached to a node.
- A channel connects network devices and provides the link between them.
- `Simulator::Schedule()` lets us schedule functions at specific simulation times.
- Trace sources such as `PhyTxEnd` help collect information while the simulation is running.

I also made the measurement interval configurable so that the metrics are collected over a defined interval rather than mixing the simulation setup and measurement periods.

## 6. Running it again

The simulation source is kept in this repository, while NS-3 runs the program from its `scratch` directory.

Copy the source into the NS-3 installation:

```bash
cp week1_per_link_throughput_starter.cc \
~/development/ns-3.49/scratch/per_link_throughput.cc
```

Run a single simulation:

```bash
cd ~/development/ns-3.49
./ns3 run scratch/per_link_throughput
```

Run the offered-load sweep from the project folder:

```bash
cd ~/Desktop/IEEE/IEEE_project/Week-1/NS3-Tutorial
./run_sweep.sh ~/development/ns-3.49 per_link_throughput
```

Generate the plots:

```bash
source .venv/bin/activate
python3 plot_sweep.py
```

## 7. What I took away from Week 1

The main thing I learned was how to go from a basic NS-3 topology to actually measuring what happens inside a network.

I got familiar with nodes, links, devices, traffic generation, tracing, FlowMonitor, throughput, goodput, utilization, and packet loss. The experiments also helped me understand bottlenecks and the effect of offered load and queue size.

There are still things I need to explore further, especially validating queue-drop tracing and understanding more of NS-3's tracing system. But this gave me a working starting point for the networking and simulation work ahead.
