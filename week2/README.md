# Week 2 – Connecting Docker Containers with NS-3

## What is this week about?

In Week 1, I worked with NS-3 simulations where the traffic was generated inside the simulator itself.

This week was about taking things a step further: connecting real applications running inside Docker containers to an NS-3 network.

The idea is to have two Docker containers communicate with each other, while their packets pass through an NS-3 simulated network. This allows us to experiment with network properties such as delay and bandwidth while using actual application traffic.

## 1. Understanding the SEI setup

The project uses Docker Compose to manage three main services:

- **Left:** First endpoint container.
- **Right:** Second endpoint container.
- **NS-3:** Runs the network simulation.

The endpoint containers use `ubuntu-net`, while the NS-3 container uses the custom `ns3-lena` image.

### Networking concepts I learned

- **TAP devices:** Virtual Ethernet interfaces that work at Layer 2.
- **veth pairs:** Virtual Ethernet cables connecting two network interfaces, even across different network namespaces.
- **Linux bridges:** Act like virtual switches and connect TAP interfaces with the host-side veth interfaces.
- **TapBridge:** Connects a Linux TAP device to an NS-3 network device.
- **Network namespaces:** Allow containers to have their own isolated network environments.

The overall packet path looks something like this:

`Left Container → veth → Linux Bridge → TAP → NS-3 → TAP → Linux Bridge → veth → Right Container`

## 2. Important repository files

### Scenarios

- `scenarios/hello-world-scenario.yaml` – Compose configuration for the basic NS-3 Hello World example.
- `scenarios/tap-csma-scenario.yaml` – Compose configuration for the two endpoint containers and the NS-3 container.

### C++ source files

- `scenarios/src/first.cc` – Basic NS-3 UDP Echo example with two simulated nodes.
- `scenarios/src/tap-csma-scenario.cc` – Creates two NS-3 nodes connected using a CSMA channel and attaches TAP devices through TapBridge.

### Docker images

- `scenarios/images/ns-3.Dockerfile` – Builds the NS-3 environment and CTTC-LENA module.
- `scenarios/images/ueDevice.Dockerfile` – Builds the Ubuntu endpoint image with networking utilities.
- `scenarios/images/server.Dockerfile` – Builds the Go server image.

### Scripts

- `scripts/setup.sh` – Creates Linux bridges and TAP devices, starts containers, creates veth pairs and configures endpoint IP addresses.
- `scripts/teardown.sh` – Stops and removes the Compose containers and removes the main networking interfaces.
- `scripts/mytap.sh` – Helper script for TAP-related networking operations.
- `scripts/cttc-3gpp-channel-tap_start.sh` and `scripts/cttc-3gpp-channel-tap_teardown.sh` – Scripts for the CTTC 3GPP TAP scenario.

## 3. Implementation

### Step 1 – Run the Hello World scenario

```bash
sudo docker compose -f scenarios/hello-world-scenario.yaml up
```

This helped me understand how the NS-3 Docker image is built and how a basic simulation is executed.

### Step 2 – Configure the endpoint network

From the repository root:

```bash
sudo bash scripts/setup.sh
```

This script:
- Creates `br-left` and `br-right`.
- Creates `tap-left` and `tap-right`.
- Starts the three Docker containers.
- Creates veth pairs.
- Moves the container-side interfaces into their respective network namespaces.
- Assigns IP addresses.

The endpoint IP addresses were:

| Container | IP address |
|---|---|
| Left | `10.0.0.1/16` |
| Right | `10.0.0.2/16` |

### Step 3 – Start the NS-3 simulation

Enter the NS-3 container:

```bash
sudo docker exec -it ns-3 bash
```

Then:

```bash
cd /usr/local/ns-allinone-3.37/ns-3.37
./ns3 run scratch/tap-csma-scenario.cc
```

The simulation uses the real-time simulator and connects the two TAP devices to the two NS-3 nodes using TapBridge.

### Step 4 – Test communication

**ICMP**

```bash
sudo docker exec left ping -c 4 10.0.0.2
sudo docker exec right ping -c 4 10.0.0.1
```

Both directions worked successfully with zero packet loss.

**TCP**

Start a listener inside the right container:

```bash
sudo docker exec -it right nc -l -p 5000
```

Send a message from the left container:

```bash
echo "Hello from Docker Left through NS-3!" | sudo docker exec -i left nc -v -w 3 10.0.0.2 5000
```

The message was successfully received.

**UDP**

Start a UDP listener:

```bash
sudo docker exec -it right nc -u -l -p 5001
```

Send a UDP message:

```bash
echo "Hello through UDP!" | sudo docker exec -i left nc -u -w 2 10.0.0.2 5001
```

The UDP message was successfully received too.

## 4. Experiment – Changing the network delay

I wanted to see whether changing a property inside NS-3 would actually affect traffic between the Docker containers.

Initially, the ping RTT was approximately:

`0.506 ms`

I modified `tap-csma-scenario.cc` and added this below `CsmaHelper csma;`:

```cpp
csma.SetChannelAttribute(
    "Delay",
    TimeValue(MilliSeconds(20))
);
```

After rebuilding and restarting the simulation, I ran ping again.

**New result:**

```text
rtt min/avg/max/mdev =
40.516/40.970/41.148/0.346 ms
```

The average RTT increased to approximately 41 ms.

This makes sense because the configured 20 ms delay applies in each direction. A ping measures the round trip, so the expected increase is approximately 40 ms.

This was the most important part of the experiment because it showed that NS-3 was actually influencing real application traffic.

## 5. Cleanup

After completing the experiments, I stopped the simulation and ran:

```bash
sudo bash scripts/teardown.sh
```

I checked the remaining interfaces:

```bash
ip -br link
```

I also checked the Docker containers:

```bash
sudo docker ps -a
```

The experiment containers and networking interfaces were removed.

The teardown script left two stale network namespace symlinks, which I manually removed after verifying that their corresponding processes no longer existed:

```bash
sudo rm /var/run/netns/68371 /var/run/netns/68422
```

## 6. What I learned this week

- How Docker containers can communicate through a custom Linux networking setup.
- How veth pairs, Linux bridges and TAP devices work together.
- How network namespaces isolate container networking.
- How TapBridge connects Linux networking with NS-3.
- How to send real ICMP, TCP and UDP traffic through an NS-3 simulation.
- How changing a simulated network property affects real application traffic.
- How to configure and clean up host-level virtual networking.

**My biggest takeaway:** NS-3 isn't limited to generating packets inside a simulation. It can also be connected to real applications, allowing us to experiment with network behaviour using actual traffic.
