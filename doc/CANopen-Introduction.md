# CANopen Introduction

# CANopen

- CANopen is a communication protocol originally based on the CAN physical communication standard.
- In the OSI model, CAN specifies the physical and data link layers, whereas CANopen specifies the network to application layers.
- CANopen defines how automation devices are configured and accessed, and how messages are exchanged between them.
- CANopen is **object-based**, meaning that each node in the network has an **Object Dictionary (OD).**
- These objects handle network management data:

Acyclic configuration data. Handled by **Service Data Objects (SDO)**.

- Start-up, software/firmware updates

Cyclic real-time data. Handled by **Process Data Objects (PDO).**

- real-time messages
- motor target velocities/positions
- sensor measurements
- status indicators

# CANopen over EtherCAT (CoE)

- CANopen was originally developed as the network to application layer for the CAN physical/data-link standard.

![image.png](images/network-stack.png)

- EtherCAT came along as a physical/data-link layer implementation, replacing Ethernet.
- EtherCAT phy/data-link layer was beneficial to due wide availability of ethernet technology, and ease of integration into pre-existing ethernet networks
- ETG developed CoE, so that EtherCAT could seamlessly replace CAN in the physical/data-link layer, while leaving the network → application layer as CANopen.

![image.png](images/coe-stack.png)

# CiA 402

CANopen defines several device profiles by establishing standard behavior and communication objects for similar devices. Why?

One such profile is CiA402 - “CANopen device profile for drives and motion control”. 

The CiA402 norm specifies specific objects in the OD in the range `0x6000` to `0x67FE`. A device that is compatible with the CiA402 profile, it guarantees typical process data values (e.g. position, velocity, torque, targets and actual values) will always be defined in the same objects with the same address regardless of who made the device.

See link below for the indexes of objects used to transmit and receive data in a CiA 402 device.

[https://doc-legacy.synapticon.com/software/44/object_dict/profile_area/index.html#profile-area](https://doc-legacy.synapticon.com/software/44/object_dict/profile_area/index.html#profile-area) 

#### State machine

CiA402 also defines a **state machine** that corresponds to the drive’s operating state (e.g. disabled, fault, switch on, etc).

This state machine is controlled and monitored by two mandatory PDO objects.

- **Control word**: main device controls the sub device with this object (located at index `0x6040`)
- **Status word**: sub device reports its state to the main device with this object (located at index `0x6041`)

![image.png](images/cia402-state-machine.png)

| **State** | **Description** |
| --- | --- |
| `NOT_READY_TO_SWITCH_ON` | The drive is not ready to switch on. The drive is in boot phase. Drive motion functions are disabled. No communication established. |
| `SWITCH_ON_DISABLED` | The drive cannot be enabled via the EtherCAT interface. Drive motion functions are disabled. |
| `READY_TO_SWITCH_ON` | The drive can be enabled. Parameters can be transferred. Power may be applied. Drive motion functions are disabled. |
| `SWITCHED_ON` | The drive is enabled but idle. No fault detected. Power is enabled. Drive motion functions are disabled. Parameters can be transferred. No set-points are transferred from the EtherCAT interface. |
| `OPERATION_ENABLED` | Normal operation mode. No fault detected. Drive motion functions and power are enabled. Power enabled. Set-points are transferred from the EtherCAT interface. |
| `QUICK_STOP_ACTIVE` | The quick stop process is executed. Drive motion functions are disabled. Power is enabled. |
| `FAULT_REACTION_ACTIVE` | A fault has occurred, fault reaction processes are executed. |
| `FAULT`  | A fault is active, Drive is stopped and its functions are disabled. Power is disabled. |

#### Status word and control word

State transitions are either triggered internally (e.g. transition 1, 13) or triggered by the control word issued by the master (e.g. transition 2, 3, 4).

CANopen uses 16-bit control word’s to trigger these state transitions, and 16-bit status word’s to monitor the drive’s state.

The status word is only updated and written by the drive in `Safe-Op` and `Operational` EtherCAT states. The drive state can be decoded from the logical combination of bits in the status word.

| **Status word (binary and hexadecimal)** | **State** |
| --- | --- |
| `xxxx xxxx x0xx 0000` = `0x00` | Not ready to switch on |
| `xxxx xxxx x1xx 0000` = `0x40` | Switch on disabled |
| `xxxx xxxx x01x 0001` = `0x21` | Ready to switch on |
| `xxxx xxxx x01x 0011` = `0x23` | Switched on |
| `xxxx xxxx x01x 0111` = `0x27` | Operation enabled |
| `xxxx xxxx x00x 0111` = `0x07` | Quick stop active |
| `xxxx xxxx x0xx 1111` = `0x0F` | Fault reaction active |
| `xxxx xxxx x0xx 1000` = `0x08` | Fault |

The control word commands trigger state transitions in the drives state machine. Commands are built up from logical combinations of the bits in the control word.

| **Control word (binary and hexadecimal)** | **Command** | **State Transition** |
| --- | --- | --- |
| `xxxx 0xxx 0110` = `0x06` | Shutdown | 2, 6, 8 |
| `xxxx 0xxx 0111` = `0x07` | Switch on | 3 |
| `xxxx 0xxx 1111` = `0x0F` | Enable operation | 3 + 4 |
| `xxxx 0xxx xx0x` = `0x00` | Disable | 7, 9, 10, 12 |
| `xxxx 0xxx x01x` = `0x02` | Quick stop | 7, 10, 11 |
| `xxxx 0xxx 0111` = `0x07` | Disable operation | 5 |
| `xxxx 0xxx 1111` = `0x0F` | Enable operation | 4, 16 |
| `xxxx 1xxx xxxx` = `0x80` | Fault reset | 15 |

#### Modes of operation

The mode of operation of a drive is selected using the Object `0x6060` = Modes of operation, and is reflected by the drive by object `0x6061` = modes of operation display.

There are up to 9 modes of operation supported by a CiA 402 drive (some drives will not support all modes).  

The mode of operation object is a signed 8-bit integer. Below are the 9 modes of operation:

| **Value** | **Definition** |
| --- | --- |
| -2 | Commutation offset detection mode |
| -1 | Cogging compensation recording mode |
| +1 | Profile position mode |
| +3 | Profile velocity mode |
| +4 | Torque profile mode |
| +6 | Homing mode |
| +8 | Cyclic synchronous position mode |
| +9 | Cyclic synchronous velocity mode |
| +10 | Cyclic synchronous torque mode |

The ones that are usually of interest are mode 1, 3, 8, 9, or profile position/velocity, and cyclic sync position/velocity.

The difference between profile and cyclic sync is in who is responsible for the motion trajectory planning, and how frequently communication must occur on the network (how often PDO’s must be exchanged between master and slave/s).

#### Profile modes

In profile modes, the master sends a final target value (i.e. target velocity/position), and the drive internally calculates and executes the motion trajectory. The motion trajectory might be a trapezoidal profile or S-curve.

![image.png](images/pp-profile.png)

An example sequence of a master controlling a slave in profile position mode:

1. Master brings slaveto Op state
2. Master writes profile accel/decel/velocity values at the respective object indexes via Service Data Objects (SDO). The accel/decel objects configure the gradients, and velocity object configures the flat portion of the curve above. 
3. Master uses control word to bring the slave into operation enable state
4. Master writes target position
5. Slave calculates the motion profile using profile objects (configured in step 2) and begins executing movement
6. The slave reflects the current state of movement in the status word:
    1. Status word bit 10 = target reached. Slave has reached target position
    2. Status word bit 12 = target values acked. Slave has acknowledged target position

Since the slave plans and executes the movements internally once a new target has been received, this mode is typically used for point-to-point positioning operation. 

The slave also only requires a single new target command to begin its motion, requiring moderately low level of network traffic.

Profile modes are useful in point-to-point, asynchronous motion (i.e. when motors can simply move when they are told to), for example in pre-programmed motion.

#### Cyclic sync modes

In cyclic sync modes, the master has to calculate the motion trajectory. The master generates the trajectory frame by frame and sends the new updated setpoint (target position/velocity) to the drive at every cycle (typically every 1ms). The slave then tracks these setpoints using high-speed position/velocity control loops.

In CANopen over EtherCAT slaves, the synchronization is achieved through the distributed clocks feature of EtherCAT. Since all slaves on the fieldbus share the same global clock, all slaves execute their given movement at the same time with very low jitter (every 1 ms, with +/- 100ns of jitter).

Since cyclic sync modes require updated setpoints continuously and periodically, it requires much higher network traffic than the profile modes.

Cyclic sync modes are useful in applications that use multiple axes in synchronization (e.g. a 6-DOF robotic arm, where xyz coordinate system targets must be translated into angular targets at each joint), or where trajectory paths change dynamically (e.g. a controller input from a human operator)