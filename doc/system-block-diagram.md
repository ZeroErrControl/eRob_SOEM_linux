# URT EtherCAT Maindevice: System Block Diagram
High-level overview of system.

## Entry point, setup, initialise threads
![image.png](images/ethercat-maindevice-system.png)

## Real-time cycle thread: `ecatthread()` in ecat_rt.cpp
Runs at SCHED_FIFO priority 90 with a 128 KiB stack. It is the only thread that exchanges process data once the bus is up. The period is `config::CYCLE_TIME_US`.  

![image.png](images/ecat_rt_thread.png)

## EtherCAT Bus status check thread: `ecatcheck()`
Runs at SCHED_FIFO priority 20 every `config::CHECK_PERIOD_US` (10 ms).  

![image.png](images/ecat_check_thread.png)
