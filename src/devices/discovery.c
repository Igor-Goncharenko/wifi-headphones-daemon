#include "devices/discovery.h"

#include "devices/device_protocol.h"
#include "logger.h"

#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <string.h>
#include <sys/socket.h>
#include <threads.h>
#include <unistd.h>

static DiscoveryServer server = {.initialized = false};
static discovery_request_t DISCOVERY_REQUEST = {0};

/* Sleep for `ms` milliseconds. Short enough to react to flag changes. */
static void sleep_ms(long ms) {
    struct timespec ts = {
        .tv_sec = ms / 1000,
        .tv_nsec = (ms % 1000) * 1000000L,
    };
    thrd_sleep(&ts, NULL);
}

static bool discovery_socket_init(void) {
    server.sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (server.sockfd < 0) {
        log_error("Failed to create discovery socket: errno=%d, strerror=\"%s\"", errno,
                  strerror(errno));
        return false;
    }

    int reuse = 1;
    if (setsockopt(server.sockfd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) < 0) {
        log_error("discovery server setsockopt SO_REUSEADDR failed: errno=%d, strerror=\"%s\"",
                  errno, strerror(errno));
        close(server.sockfd);
        return false;
    }

    memset(&server.addr, 0, sizeof(server.addr));
    server.addr.sin_family = AF_INET;
    server.addr.sin_addr.s_addr = htonl(INADDR_ANY);
    server.addr.sin_port = htons(DISCOVERY_PORT);

    if (bind(server.sockfd, (struct sockaddr *)&server.addr, sizeof(server.addr)) < 0) {
        log_error("Failed to bind discovery socket: errno=%d, strerror=\"%s\"", errno,
                  strerror(errno));
        close(server.sockfd);
        return false;
    }

    server.mreq.imr_multiaddr.s_addr = inet_addr(MULTICAST_GROUP);
    server.mreq.imr_interface.s_addr = htonl(INADDR_ANY);

    if (setsockopt(server.sockfd, IPPROTO_IP, IP_ADD_MEMBERSHIP, &server.mreq,
                   sizeof(server.mreq)) < 0) {
        log_error("Discovery server setsockopt IP_ADD_MEMBERSHIP failed: errno=%d, strerror=\"%s\"",
                  errno, strerror(errno));
        close(server.sockfd);
        return false;
    }

    struct timeval recv_timeout = {0, 200000}; /* 200 ms */
    if (setsockopt(server.sockfd, SOL_SOCKET, SO_RCVTIMEO, &recv_timeout, sizeof(recv_timeout)) <
        0) {
        log_error("Discovery server setsockopt SO_RCVTIMEO failed: errno=%d, strerror=\"%s\"",
                  errno, strerror(errno));
    }

    unsigned char loopback = 0;
    if (setsockopt(server.sockfd, IPPROTO_IP, IP_MULTICAST_LOOP, &loopback, sizeof(loopback)) < 0) {
        log_error("Discovery server setsockopt IP_MULTICAST_LOOP failed: errno=%d, strerror=\"%s\"",
                  errno, strerror(errno));
    }

    return true;
}

static void discovery_socket_destroy(void) {
    /* close multicast group */
    setsockopt(server.sockfd, IPPROTO_IP, IP_DROP_MEMBERSHIP, &server.mreq, sizeof(server.mreq));

    /* close socket */
    if (server.sockfd > 0) {
        close(server.sockfd);
        server.sockfd = -1;
    }
}

static int discovery_request_sender(void *arg) {
    (void)arg;

    struct sockaddr_in multicast_addr;
    memset(&multicast_addr, 0, sizeof(multicast_addr));
    multicast_addr.sin_family = AF_INET;
    multicast_addr.sin_addr.s_addr = inet_addr(MULTICAST_GROUP);
    multicast_addr.sin_port = htons(DISCOVERY_PORT);

    while (atomic_load_explicit(&server.discovery_running, memory_order_acquire)) {
        if (sendto(server.sockfd, &DISCOVERY_REQUEST, sizeof(DISCOVERY_REQUEST), 0,
                   (struct sockaddr *)&multicast_addr, sizeof(multicast_addr)) < 0) {
            log_error("Discovery server sendto failed: errno=%d, strerror=\"%s\"", errno,
                      strerror(errno));
        }

        /* send discovery request every 1000 ms */
        for (int i = 0;
             i < 10 && atomic_load_explicit(&server.discovery_running, memory_order_acquire); i++) {
            sleep_ms(100);
        }
    }

    return 0;
}

static int discovery_response_receiver(void *arg) {
    (void)arg;

    while (atomic_load_explicit(&server.discovery_running, memory_order_acquire)) {
        struct sockaddr_in sender_addr;
        socklen_t addr_len = sizeof(sender_addr);
        ssize_t recv_len;

        discovery_response_t resp;
        recv_len = recvfrom(server.sockfd, &resp, sizeof(discovery_response_t), 0,
                            (struct sockaddr *)&sender_addr, &addr_len);

        if (recv_len < 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR) {
                continue;
            }
            log_error("recvfrom failed: errno=%d, %s", errno, strerror(errno));
            continue;
        }
        if ((size_t)recv_len != sizeof(discovery_response_t)) {
            log_error("Short packet: %zd (exp=%zu)", recv_len, sizeof(discovery_response_t));
            continue;
        }

        discovery_response_t_unpack(&resp);

        if (resp.header.magic != PROTOCOL_MAGIC || resp.header.version != PROTOCOL_VERSION ||
            resp.header.length != sizeof(discovery_response_t)) {
            log_warn("Invalid discovery response: magic=0x%08X version=%u length=%u",
                     resp.header.magic, resp.header.version, resp.header.length);
            continue;
        }

        /* Add this device to device manager list */
        /* !!!IMPLEMENT THIS */
        log_info("Discovered new device: %d.%d.%d.%d", resp.ip[0], resp.ip[1], resp.ip[2],
                 resp.ip[3]);
    }

    return 0;
}

static int discovery_starter(void *arg) {
    (void)arg;

    atomic_store(&server.discovery_running, true);
    if (thrd_create(&server.receiver_thrd, discovery_response_receiver, NULL) != thrd_success) {
        log_error("discovery: thrd_create(discovery) failed");
        atomic_store(&server.discovery_running, false);
        atomic_store(&server.time_left, 0);
        atomic_store(&server.starter_running, false); /* unblock future start */
        return 1;
    }

    if (thrd_create(&server.sender_thrd, discovery_request_sender, NULL) != thrd_success) {
        log_error("discovery: thrd_create(discovery) failed");
        atomic_store(&server.discovery_running, false);
        atomic_store(&server.time_left, 0);
        atomic_store(&server.starter_running, false); /* unblock future start */

        if (thrd_join(server.receiver_thrd, NULL) != thrd_success) {
            log_error("thrd_join failed");
        }
        return 1;
    }

    while (atomic_load(&server.time_left) > 0) {
        sleep_ms(STARTER_POLL_MS);
        atomic_fetch_sub(&server.time_left, STARTER_POLL_MS);
    }

    atomic_store(&server.discovery_running, false);

    if (thrd_join(server.receiver_thrd, NULL) != thrd_success ||
        thrd_join(server.sender_thrd, NULL) != thrd_success) {
        log_error("thrd_join failed");
    }

    atomic_store(&server.starter_running, false); /* allow restart */
    return 0;
}

bool discovery_init(void) {
    if (server.initialized) {
        log_error("discovery server already initialized");
        return false;
    }
    if (mtx_init(&server.api_mtx, mtx_plain) != thrd_success) {
        log_error("discovery: mtx_init failed");
        return false;
    }

    if (!discovery_socket_init()) {
        mtx_destroy(&server.api_mtx);
        return false;
    }

    atomic_init(&server.discovery_running, false);
    atomic_init(&server.starter_running, false);
    atomic_init(&server.time_left, 0);
    server.starter_thrd_valid = false;

    DISCOVERY_REQUEST = (discovery_request_t){
        .header =
            {
                .magic = PROTOCOL_MAGIC,
                .version = PROTOCOL_VERSION,
                .length = sizeof(discovery_request_t),
            },
    };
    discovery_request_t_pack(&DISCOVERY_REQUEST);

    server.initialized = true;
    return true;
}

void discovery_destroy(void) {
    if (!server.initialized) {
        log_warn("discovery server not initialized");
        return;
    }
    (void)discovery_stop();
    mtx_destroy(&server.api_mtx);
    server.initialized = false;
    discovery_socket_destroy();
}

bool discovery_start(int duration) {
    if (duration <= 0) {
        return false;
    }

    mtx_lock(&server.api_mtx);

    /* Reap the previous starter if it finished on its own. */
    if (server.starter_thrd_valid) {
        if (thrd_join(server.starter_thrd, NULL) != thrd_success) {
            log_error("discovery: thrd_join(previous starter) failed");
        }
        server.starter_thrd_valid = false;
    }

    /* Atomically claim the starter slot; if already taken, we're running. */
    if (atomic_exchange(&server.starter_running, true)) {
        mtx_unlock(&server.api_mtx);
        return false;
    }

    atomic_store(&server.time_left, duration * 1000); /* to ms */

    if (thrd_create(&server.starter_thrd, discovery_starter, NULL) != thrd_success) {
        log_error("discovery: thrd_create(starter) failed");
        atomic_store(&server.starter_running, false);
        atomic_store(&server.time_left, 0);
        mtx_unlock(&server.api_mtx);
        return false;
    }
    server.starter_thrd_valid = true;

    mtx_unlock(&server.api_mtx);
    return true;
}

bool discovery_stop(void) {
    mtx_lock(&server.api_mtx);

    atomic_store(&server.time_left, 0); /* wake starter */

    if (server.starter_thrd_valid) {
        if (thrd_join(server.starter_thrd, NULL) != thrd_success) {
            log_error("discovery: thrd_join(starter) failed");
        }
        server.starter_thrd_valid = false;
    }

    mtx_unlock(&server.api_mtx);
    return true;
}

bool discovery_is_running(void) {
    return atomic_load(&server.starter_running);
}
