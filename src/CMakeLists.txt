# URT EtherCAT main-device
add_executable(main
    main.cpp
    ecat_master.cpp
    ecat_rt.cpp
    pdo.cpp
    sdo.cpp
    rt_utils.cpp
    utils.cpp
    trajectory.cpp
    ipc.cpp
)
target_link_libraries(main PRIVATE cia402 soem urt_proto Threads::Threads)
target_compile_options(main PRIVATE -Wall -Wextra)
install(TARGETS main DESTINATION bin)
