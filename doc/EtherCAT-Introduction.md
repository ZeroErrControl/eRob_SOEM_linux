# EtherCAT Introduction

# What is EtherCAT?

<aside>
💡

Ethernet for Control Automation Technology (CAT).

</aside>

EtherCAT is an Ethernet-based fieldbus system.

- Fieldbus system
    - Industrial network system for real-time distributed control
    - A fieldbus works on a network structure which typically allows daisy-chain, star, ring, branch, and tree network topologies

EtherCAT involves:

- master and slave/s setup
- slave nodes are physically connected daisy-chain style
- slave nodes logically operate on a loop

EtherCAT specializes in precise, low jitter synchronization across slave nodes (≤ 1 us).

- Jitter
    
    Variation in time delay between when a signal is transmitted and when it’s received in a network.
    

Each slave processes message data “on the fly” as the frame passes from one node to the next.

Uses IEEE 802.3 Ethernet physical layer and standard Ethernet frames.

## EtherCAT Physical Network Structure

![image.png](images/ethercat-physical-network.png)

- Physically: Slave nodes can have multiple configurations (line, tree, star, or a combination of these, etc)
- Logically: Slave nodes are connected as a daisy-chain and operate on a loop
    - Duplex communication: CAT5/6 cable has two differential pairs, outgoing pair and return pair.
    - Only 1 Ethernet port is needed at the master to connect to the network for EtherCAT to run.

## EtherCAT Frame Structure

![image.png](images/ethercat-frame-structure.png)

- 1 or more datagrams per frame.
- Datagrams consist of a Header, Data, and Working Counter.
- Header contains:
    - Command, address, length, and various check bits.
- The Working Counter (WKC) is the number of interactions contained in a given datagram.
    - WKC is incremented appropriately by each slave.
    - If the WKC in the frame returned to the master isn’t what’s expected, then there is a problem somewhere in the network.

## EtherCAT Communication “On the fly”

![image.png](images/on-the-fly.png)

- EtherCAT Process data is extracted and inserted into the frame while the frame passes through the node at full speed.
- EtherCAT slave does not require software interaction for data transmission or reception, it is done by EtherCAT hardware.
- Each slave’s datagram size is almost unlimited.
    - from 1 bit to 60KB (if needed, using multiple frames)
- The structure of process data can change each cycle.
    - Short datagram intervals for axis control updates.
    - Longer datagram intervals for I/O update
    - Asynchronous, event-triggered communication also possible

## EtherCAT Memory Mapping

![image.png](images/mem_mapping.png)

- Typically a single frame contains data for multiple slaves (if not the entire network)
- Each slave has an FMMU (Fieldbus Memory Management Unit) to extract data from the pack and map the logical addresses to the physical addresses in the ESC.

> Logical address: virtual memory location assigned by application software.
> 

> Physical address: physical hardware location, such as a register address.
> 

A memory management unit (MMU) maps logical addresses to physical addresses and vice versa.

## EtherCAT Slave Node Addressing

![image.png](images/slave-node-addressing.png)

### AutoIncrement (position addressing)

- Used typically only during start-up to scan the network.
- Position address of the4 addressed slave is stored as negative value.
- Each slave increments the address. The slave that reads this address as zero is addressed.

### Fixed physical (node addressing)

- Typically used for register access to individual slaves that have already been identified.
- The configured slave address is assigned by the master at start up and cannot be changed by the EtherCAT slave.

### Broadcast (all slave addressing)

- Used for initializing all slave devices.
- Addresses all slaves in the network.

### Logical addressing

- Used to reduce unnecessary content in process data communication.
- All slaves read from and write to the same logical address range of the EtherCAT datagram.
- Each slave uses the FMMU to map data from the logical address to the local physical memory address.

# EtherCAT Feature: Distributed Clocks

<aside>
💡

Distributed Clocks (DC) enables all EtherCAT devices (maser and slaves) on the network to share the same EtherCAT system time (ns resolution).

</aside>

EtherCAT master maintains the reference clock which is typically the first ESC in the network with DC capability.

The master queries the slaves to determine the drift of the local clock for each ESC with regards to the reference clock and programs the adjustment in each respective ESC. 

## Sync and Latch events

### `SYNC` Events

Generated to a synchronized EtherCAT system time. Used to:

- Trigger interrupts
- Update PWM outputs
- Sync control loops.

> Multiple slaves should perform this task at the same global time on EtherCAT clock.
> 

### Latch Events

Generated to capture time stamps for external signals. Used for:

- Measuring when signals occured
- Capturing fault timing
- Synchronizing sensors

> Record when a certain event occurred according to the EtherCAT clock.
> 

## Slave Synchronization

![image.png](images/slave-sync.png)

- With DC enabled, all the DC-enabled slaves on the network synchronize to the `SYNC` event.

# EtherCAT Slave Overview

![image.png](images/slave-internal.png)

<aside>
💡

Internal view of how the data frame flows through a single slave node.

</aside>

- For each slave node, data always comes in from the master (Port 0)
- The EtherCAT Processing Unit (EPU) is the logical core of an EtherCAT slave controller. It contains registers, memories, and data processing elements. A frame always comes from port A before passing through the EtherCAT Processing Unit. It receives, analyzes and presses the EterhCAT data stream.
- Ports 1, 2, 3 are connected to downstream nodes.
- When there is no connection, the ports internal switch closes.

## EtherCAT Processing Unit (EPU) Overview

![image.png](images/epu-overview.png)

- DPRAM: Each slave contains a Dual-port RAM that’s accessible by the master and slave.
    - Master access always available, Slave access depends on state machine state.
- FMMU: Fieldbus Memory Management Unit handles the mapping of logical address used by EtherCAT to the physical address used by ESC (bitwise).
- SyncManager: Manages consisten exchange of data via mailboxes between master and slaves.
- Process Data Interface (PDI): Interface to the device running the protocl stack. Example, via SPI (such as LAN9252 ESC), on-chip bus such as XMC4300 microcontroller), EMIF (external memory interface), etc.
- Distributed Clock: Syncs local clock to master reference. Provides Sync/Latch features.

**EEPROM: Electrically Erasable Programmable Read-Only Memory**

Interface to standard I2C memories. Loaded automatically after ESC reset.

- Loaded automatically after ESC reset.
- Contains config information including:
    - Slave Node Vendor, Product, Revision, Serial #
    - Communication defaults
    - FMMU & SyncManager data
- Minimum EEPROM size is 2kbit, 32kb or large is supported for complex devices.

## Fieldbus Memory Management Unit (FMMU)

![image.png](images/fmmu.png)

FMMU 0 is configured in the write direction. FMMU 1 is configured in the read direction.

For the ESC read operation:

- The master writes 4 bytes to logical address `0x10000007`
- FMMU 0 maps those bytes into ESC memory starting at physical address `0x1100`

For the ESC write operation:

- Reading from logical address `0x10000000`
- Causes the ESC to supply data from internal memory at `0x1400`

**Logical address**
Refers to an address within the EtherCAT process image carried in the EtherCAT frame.
This is the global address space seen by the EtherCAT master.

**Physical address**
Refers to the internal memory/register location inside the EtherCAT Slave Controller (ESC).

## SyncManager

<aside>
💡

SyncManagers protect the Process Data RAM interval from simultaneous access to maintain data consistency.
Prevents one side from reading data while the other side is in the middle of modifying it.

</aside>

> SyncManager essentially manages ownership of a RAM region.
> 

![image.png](images/syncmanager.png)

SyncManager offers two types of configuration:

Mailbox (1-buffer) Type: Used for non-process data communication.

- Writing side must write before reading side can read
- Reading side must read before writing side can write again
- Asynchronous, message-oriented. Data correctness is more important then speed.

Mailbox Types are used for configuration, SDO (service data object) communication.

Buffered (3-buffer) Type: Used for process data communication.

- 3 buffers guarantee consistent data delivery and access to the newest data any time

Buffered Types are used for cyclic process data, process data object (PDO), real-time control.
3 buffers allow one being written, one being read, one latest completed buffer.

SyncManager swaps buffer ownership automatically.

The standard channel assignments are:

- **SM0:** Mailbox output (master → slave, e.g. CoE SDO requests)
- **SM1:** Mailbox input (slave → master, e.g. CoE SDO responses)
- **SM2:** Process data output / RxPDO (master → slave, cyclic data)
- **SM3:** Process data input / TxPDO (slave → master, cyclic data)

**Data flow:**

```
EtherCAT Frame
    ↓
FMMU (logical ↔ physical mapping)
    ↓
SyncManager (safe buffer handling)
    ↓
ESC RAM
    ↓
Local MCU / application
```

## Slave Stack Structure

![image.png](images/slave-stack.png)

With EtherCAT, only the physical and data link layer is defined in the hardware.

### Physical Layer

- Standard Ethernet PHY (IEEE 802.3)
- 100BASE-TX: The most common Ethernet physical standard.
- Two twisted pairs, TX + RX
- RJ45 connectors

### Data link layer

In normal Ethernet, CPU handles frames, with node-to-node delivery of data. However in EtherCAT, a dedicated hardware chip is used, the ESC.

- Frame processing: ESC does not store and forward like a switch, instead processes on the fly.
- FMMU
- SyncManager
- Distributed Clocks
- Frame routing: decides which part of a frame are for this slave, for others downstream. Updates WKC.

### Application Layer (Software stack)

Runs on the microcontroller or CPU inside the slave device. Responsible for:

1. **Process data handling**
- R/W process data from ESC RAM.
- Use SyncManager to safely access data.

1. **EtherCAT Protocol Stack**
- CANopen over EtherCAT (CoE)
- File over EtherCAT (FoE)
- Ethernet over EtherCAT (EoE)

1. **Device control logic**
- State machines (INIT, PRE-OP, SAFE-OP, OP)
- Safety, I/O handling, motor control loop

1. **Interface to ESC**
- SPI (LAN9252)

## Communication Profile Details

![image.png](images/communication-profile.png)

## State Machine

![image.png](images/ecat-state-machine.png)

### Init

No communication on the application layer is available. The master has access only to the DL-information registers.

### Pre-Op

Pre-operational state. Mailbox communication on the application layer is available, but no process data communication available.

### Safe-Op

Safe-operational state. Mailbox communication on the application layer, process (input) data communication available. In Safe-Op only inputs are evaluated; outputs are kept in ‘safe’ state.

### Operational

Process data inputs and outputs are valid.

<aside>
💡

Note that master requests each transition, but slave must confirm it.

</aside>