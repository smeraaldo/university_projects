# Network Clock Synchronization

Implement a program to synchronize clocks in a **peer-to-peer model**. The clock synchronization network consists of **peer nodes**. Each node communicates with other nodes to synchronize its clock, taking into account **packet travel time** in the network.  

The operation of the clock synchronization network includes the following steps:

1. **Joining a node** to the network by contacting another node.
2. **Selecting a leader**, to which nodes synchronize their clocks.
3. **Synchronizing clocks**, accounting for network packet transmission delays.  

Each node maintains its **natural clock**, which is the number of **milliseconds since its startup**.  

The **synchronization level** of a node is defined as follows:

- **255** – the node is not synchronized with any other node.  
- **0** – the node is a **synchronization source** for other nodes (it is the leader).  
- **1** – the node is synchronized with the leader.  
- **2** – the node is synchronized with a node that is synchronized with the leader, and so on, up to a maximum of 254.  

Each node stores its synchronization level. The **initial synchronization level** of a node is 255. A node also keeps track of **which node it is synchronized with**.  

Nodes communicate using **UDP** and **IPv4 addressing**.