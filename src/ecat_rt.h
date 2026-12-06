/**
 * EtherCAT real-time cycle thread and slave state check thread
 */

#ifndef URT_ECAT_RT_H
#define URT_ECAT_RT_H

#include <cstdint>

//starts the RT process data thread and the slave check thread
bool ecat_rt_start(int cycle_time_us);


//sets the goal positions of a motor
void ecat_rt_set_goal(int slave, int32_t goal);

//reads the latest position and velcooty of a mottor
void ecat_rt_motor_state(int slave, int32_t *position, int32_t *velocity);

#endif
