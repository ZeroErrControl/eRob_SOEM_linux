#include "ipc.h"

#include <cerrno>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <poll.h>
#include <pthread.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <unistd.h>

#include "ethercat.pb.h"

#include "config.h"
#include "ecat_rt.h"
#include "utils.h"

namespace {

pthread_t ipc_thread;
int sock_fd = -1;
sockaddr_un status_addr = {};

sockaddr_un make_addr(const char *path) {
    sockaddr_un addr = {};
    addr.sun_family = AF_UNIX;
    strncpy(addr.sun_path, path, sizeof(addr.sun_path) - 1);
    return addr;
}


/*
 * Binds the socket the rover sends commands to
 */
bool bind_command_socket() {

    //make the dir and chmod it for use
    mkdir(config::SOCKET_DIR, 0777);
    chmod(config::SOCKET_DIR, 0777);

    //remove residual fds for the socket
    unlink(config::COMMAND_SOCKET_PATH);

    //bind to the socket
    sock_fd = socket(AF_UNIX, SOCK_DGRAM, 0);
    const sockaddr_un command_addr = make_addr(config::COMMAND_SOCKET_PATH);
    if (sock_fd < 0 || bind(sock_fd, (const sockaddr *)&command_addr, sizeof(command_addr)) != 0) {
        printf("ERROR: Could not bind %s: %s\n", config::COMMAND_SOCKET_PATH, strerror(errno));
        return false;
    }
    chmod(config::COMMAND_SOCKET_PATH, 0666);

    status_addr = make_addr(config::STATUS_SOCKET_PATH);
    printf("LOG: Listening for rover commands on %s\n", config::COMMAND_SOCKET_PATH);
    return true;
}


/*
 * Parse the targets in a MotorCommand to the RT thread
 */
void handle_command(const uint8_t *buf, ssize_t len) {
    //TODO: implement
}

/**
 * Sends the position and velocity of every motor to the rover
 */
void send_status() {
    //collect them then send them over the socket
}



/*
 * IPC thread
 */
void *ipc_loop(void *) {
    using clock = std::chrono::steady_clock;

    //period to send status messages
    const auto period = std::chrono::milliseconds(config::STATUS_PERIOD_MS);

    auto next_status = clock::now();
    uint8_t buf[2048];

    while (true) {
        const auto now = clock::now();
        if (now >= next_status) {
            send_status();
            next_status = now + period;
        }

        // wait for a command until the next status is due
        const auto remaining = std::chrono::ceil<std::chrono::milliseconds>(next_status - now);
        const int timeout_ms = (int)remaining.count();
        pollfd pfd = {sock_fd, POLLIN, 0};
        if (poll(&pfd, 1, timeout_ms) <= 0) {
            continue;
        }

        //handle every queued command
        ssize_t len;
        while ((len = recv(sock_fd, buf, sizeof(buf), MSG_DONTWAIT)) >= 0) {
            handle_command(buf, len);
        }
    }
    return nullptr;
}

}


bool ipc_start() {
    if (!bind_command_socket()) {
        return false;
    }

    //TODO: mayeb changes these params
    if (pthread_create(&ipc_thread, nullptr, ipc_loop, nullptr) != 0) {
        printf("Error: Could not create IPC thread\n");
        return false;
    }

    pthread_setname_np(ipc_thread, "ecat_ipc");
    printf("LOG: strated th thread\n");
    return true;
}
