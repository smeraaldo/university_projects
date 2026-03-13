#include <sys/types.h>
#include <sys/socket.h>
#include <errno.h>
#include <inttypes.h>
#include <limits.h>
#include <netdb.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <fcntl.h>
#include <stdbool.h>
#include <time.h>
#include <endian.h>

#include "err.h"
#include "debug.h"

#define MAX_PEERS 65535 // Limited by count.
#define MAX_UDP_PAYLOAD 65507 // 65535 − 20(IPv4) − 8(UDP), in bytes.
#define MESSAGE_LENGTH 1 // In bytes.
#define COUNT_LENGTH 2 // In bytes.
#define ADDRESS_LENGTH 4 // For IPv4, in bytes.
#define PORT_LENGTH 2 // In bytes.
#define PEER_INFO_LENGTH 7 // 1(peer_address_length) + 4(peer_address) + 2(peer_port), in bytes.
#define SYNCHRONIZED_LENGTH 1 // In bytes.
#define TIMESTAMP_LENGTH 8 // uint64_t, in bytes.

#define POLL_INTERVAL_US 10000 // 10 ms, how long we sleep between failed recvfrom() tries.
// How often we send SYNC_START (randomized between MIN and MAX).
#define SYNC_START_MIN_MS 5000 // 5 s.
#define SYNC_START_MAX_MS 7000 // 7 s.
// How long to wait for a DELAY_* reply.
#define DELAY_EXCHANGE_MIN_MS 5000 // 5 s.
#define DELAY_EXCHANGE_MAX_MS 7000 // 7 s.
// Keep-alive: how long before we consider parent dead.
#define KEEPALIVE_MIN_MS 20000 // 20 s.
#define KEEPALIVE_MAX_MS 27000 // 27 s.
// How long to wait for leader to start sending SYNC_START.
#define LEADER_DELAY_MS 2000 // 2 s.

struct sockaddr_in my_address;

// Peer list structure and sync states.
struct peer {
    struct sockaddr_in addr;
};
static struct peer peers[MAX_PEERS];
static uint16_t peer_count       = 0;

static uint8_t  my_sync_level    = 255;    // 0=leader, 1,2,…,254; 255=unsynced.
static int      sync_parent_idx  = -1;     // Index into peers[], or -1 if none.
static uint64_t sync_time_start  = 0;      // For "Keep-alive" timeout.
static bool     sync_active      = false;  // Are we mid‑exchange?
static uint64_t sync_T1 = 0, sync_T2 = 0, sync_T3 = 0, sync_T4 = 0;
static int64_t  clock_offset     = 0;      // Applied to natural clock.

static bool     leader_pending   = false;  // Waiting for 2 seconds timeout.
static uint64_t leader_start_ms  = 0;      // When LEADER=0 arrived (for timeout).

// Message types.
enum {
    MSG_HELLO          = 1,
    MSG_HELLO_REPLY    = 2,
    MSG_CONNECT        = 3,
    MSG_ACK_CONNECT    = 4,
    MSG_SYNC_START     = 11,
    MSG_DELAY_REQUEST  = 12,
    MSG_DELAY_RESPONSE = 13,
    MSG_LEADER         = 21,
    MSG_GET_TIME       = 31,
    MSG_TIME           = 32,
};

static uint16_t read_port(const char *string) {
    char *endptr;
    errno = 0;
    unsigned long v = strtoul(string, &endptr, 10);
    if (errno != 0 || *endptr != '\0' || v > UINT16_MAX) {
        fatal("%s is not a valid port number", string);
    }
    return (uint16_t)v;
}

static struct sockaddr_in get_address(char const *host, uint16_t port, bool num) {
    struct addrinfo hints;
    memset(&hints, 0, sizeof(struct addrinfo));

    if (num) hints.ai_flags = AI_NUMERICHOST; // Accept only numeric IP
    hints.ai_family = AF_INET; // IPv4
    hints.ai_socktype = SOCK_DGRAM;
    hints.ai_protocol = IPPROTO_UDP;

    struct addrinfo *address_result;
    int errcode = getaddrinfo(host, NULL, &hints, &address_result);
    if (errcode != 0) {
        fatal("getaddrinfo: %s", gai_strerror(errcode));
    }

    struct sockaddr_in send_address;
    send_address.sin_family = AF_INET;   // IPv4
    send_address.sin_addr.s_addr =       // IP address
            ((struct sockaddr_in *) (address_result->ai_addr))->sin_addr.s_addr;
    send_address.sin_port = htons(port); // port from the command line

    freeaddrinfo(address_result);

    return send_address;
}

static void usage(const char *prog) {
    fatal(
        "Usage: %s [-b bind_address] [-p port] [-a peer_address -r peer_port]\n"
        "  -b bind_address  IP to bind to (default 0.0.0.0)\n"
        "  -p port          listening port 0-65535 (0 means any)\n"
        "  -a peer_address  address of another node (requires -r)\n"
        "  -r peer_port     port of another node 1-65535 (requires -a)",
        prog
    );
}

// Print ERROR_MSG (when we have ignored or incorrect message).
static void error_msg(const uint8_t *msg, size_t len) {
    size_t to_print = len < 10 ? len : 10;
    fprintf(stderr, "ERROR MSG ");
    for (size_t i = 0; i < to_print; ++i) {
        fprintf(stderr, "%02x", msg[i]);
    }
    fprintf(stderr, "\n");
}

// Add a peer if not already known.
static void add_peer(const struct sockaddr_in *peer) {
    // Check if the peer is myself.
    if (peer->sin_addr.s_addr == my_address.sin_addr.s_addr &&
        peer->sin_port == my_address.sin_port) {
        debug("Tried to add myself to peer list. \n");
        return;
    }

    // Check if peers[] already contains it.
    for (size_t i = 0; i < peer_count; ++i) {
        if (peers[i].addr.sin_addr.s_addr == peer->sin_addr.s_addr && 
            peers[i].addr.sin_port == peer->sin_port)
        return;
    }

    if (peer_count < MAX_PEERS) {
        peers[peer_count++].addr = *peer;
    }

    debug("Added %s:%" PRIu16 " to my peer list\n",
        inet_ntoa(peer->sin_addr),
        ntohs(peer->sin_port));
}

// For readability.
static void verified_sendto(int sockfd, const uint8_t *buf, ssize_t len, const struct sockaddr_in *dest) {
    ssize_t sent_length = sendto(sockfd, buf, len, 0,
                        (const struct sockaddr*)dest, sizeof(*dest));
    if (sent_length < 0) {
        syserr("sendto");
    }
    else if (sent_length != len) {
        fatal("incomplete sending");
    }
}

static void reset_parent(void) {
    my_sync_level = 255;
    sync_parent_idx = -1;
    clock_offset = 0;

    sync_active = false;
}

static int find_peer_id(const struct sockaddr_in *dest) {
    for (size_t i = 0; i < peer_count; ++i) {
        if (peers[i].addr.sin_addr.s_addr == dest->sin_addr.s_addr &&
            peers[i].addr.sin_port == dest->sin_port) {
            return (int)i;
        }
    }

    return -1;
}

// Our natural clock.
static uint64_t get_natural_clock(void) {
    static struct timespec t0 = {0,0}, now;
    if (!t0.tv_sec) clock_gettime(CLOCK_MONOTONIC, &t0);
    clock_gettime(CLOCK_MONOTONIC, &now);

    return (now.tv_sec - t0.tv_sec) * 1000 + (now.tv_nsec -  t0.tv_nsec) / 1000000;
}

static void send_hello(int sockfd, const struct sockaddr_in *dest) {
    uint8_t msg = MSG_HELLO;
    verified_sendto(sockfd, &msg, sizeof(msg), dest);

    debug("Sent HELLO to %s:%" PRIu16 "\n",
        inet_ntoa(dest->sin_addr),
        ntohs(dest->sin_port));
}

static void send_hello_reply(int sockfd, const struct sockaddr_in *dest) {
    static uint8_t buf[MAX_UDP_PAYLOAD];
    size_t pos = 0;

    // Field message.
    buf[pos++] = MSG_HELLO_REPLY;

    // Field count.
    uint16_t count = 0; // If there was duplicate, we will see.
    pos += COUNT_LENGTH;

    for (size_t i = 0; i < peer_count; ++i) {
        // Ignore the message if it doesn't fit. 
        if (pos + PEER_INFO_LENGTH > MAX_UDP_PAYLOAD) {
            error("Hello_Reply doesn't fit, ignoring message...");
            return;
        }

        // Do not include the sender or ourselves.
        if ((peers[i].addr.sin_addr.s_addr == dest->sin_addr.s_addr &&
            peers[i].addr.sin_port == dest->sin_port) || (
            peers[i].addr.sin_addr.s_addr == my_address.sin_addr.s_addr &&
            peers[i].addr.sin_port == my_address.sin_port))
            continue;

        struct sockaddr_in *p = &peers[i].addr;
        buf[pos++] = ADDRESS_LENGTH; // peer_address_length.

        memcpy(buf + pos, &p->sin_addr.s_addr, ADDRESS_LENGTH); // peer_address.
        pos += ADDRESS_LENGTH;
        
        memcpy(buf + pos, &p->sin_port, PORT_LENGTH); // peer_port.
        pos += PORT_LENGTH;

        ++count;
    }

    uint16_t count_net = htons(count);
    memcpy(buf + MESSAGE_LENGTH, &count_net, COUNT_LENGTH);

    verified_sendto(sockfd, buf, pos, dest);

    debug("Sent HELLO_REPLY to %s:%" PRIu16 "\n",
        inet_ntoa(dest->sin_addr),
        ntohs(dest->sin_port));
}

static void send_connect(int sockfd, const struct sockaddr_in *dest) {
    uint8_t msg = MSG_CONNECT;
    verified_sendto(sockfd, &msg, sizeof(msg), dest);

    debug("Sent CONNECT to %s:%" PRIu16 "\n",
        inet_ntoa(dest->sin_addr),
        ntohs(dest->sin_port));
}

static void send_ack_connect(int sockfd, const struct sockaddr_in *dest) {
    uint8_t msg = MSG_ACK_CONNECT;
    verified_sendto(sockfd, &msg, sizeof(msg), dest);

    debug("Sent ACK_CONNECT to %s:%" PRIu16 "\n",
        inet_ntoa(dest->sin_addr),
        ntohs(dest->sin_port));
}

static void send_sync_start(int sockfd) {
    if (my_sync_level >= 254) return;

    // Build message.
    uint8_t buf[MESSAGE_LENGTH + SYNCHRONIZED_LENGTH + TIMESTAMP_LENGTH];
    buf[0] = MSG_SYNC_START;
    buf[1] = my_sync_level;
    uint64_t T1 = get_natural_clock() - clock_offset;
    uint64_t netT1 = htobe64(T1);
    memcpy(buf + MESSAGE_LENGTH + SYNCHRONIZED_LENGTH, &netT1, TIMESTAMP_LENGTH);

    // Broadcast to all known peers.
    for (size_t i = 0; i < peer_count; ++i) {
        verified_sendto(sockfd, buf, sizeof(buf), &peers[i].addr);
    }

    debug("Sending SYNC_START messages... Time: %lu \n", get_natural_clock());
}

static void send_delay_request(int sockfd, const struct sockaddr_in *dest) {
    uint8_t msg = MSG_DELAY_REQUEST;
    verified_sendto(sockfd, &msg, sizeof(msg), dest);

    // Record T3.
    sync_T3 = get_natural_clock();
}

static void send_delay_response(int sockfd, const struct sockaddr_in *dest) {
    uint8_t buf[MESSAGE_LENGTH + SYNCHRONIZED_LENGTH + TIMESTAMP_LENGTH];
    buf[0] = MSG_DELAY_RESPONSE;
    buf[1] = my_sync_level;
    uint64_t T4 = get_natural_clock() - clock_offset;
    uint64_t netT4 = htobe64(T4);
    memcpy(buf + MESSAGE_LENGTH + SYNCHRONIZED_LENGTH, &netT4, TIMESTAMP_LENGTH);

    verified_sendto(sockfd, buf, sizeof(buf), dest);
}

static void send_time(int sockfd, const struct sockaddr_in *dest) {
    uint64_t time = get_natural_clock() - clock_offset;
    uint8_t buf[MESSAGE_LENGTH + SYNCHRONIZED_LENGTH + TIMESTAMP_LENGTH];
    buf[0] = MSG_TIME;
    buf[1] = my_sync_level;
    uint64_t netTime = htobe64(time);
    memcpy(buf + MESSAGE_LENGTH + SYNCHRONIZED_LENGTH, &netTime, TIMESTAMP_LENGTH);

    verified_sendto(sockfd, buf, sizeof(buf), dest);
}

// Handle HELLO: if we can, we send HELLO_REPLY and add sender to our list.
static void handle_hello(int sockfd, const uint8_t *buf, ssize_t len,
                                            struct sockaddr_in *sender) {
    // Check if message has needed length.
    if (len != MESSAGE_LENGTH) {
        error_msg(buf, len);
    }

    // If there is a place for that peer.
    if (peer_count < MAX_PEERS) {
        send_hello_reply(sockfd, sender);
        add_peer(sender);
    } else {
        error_msg(buf, len);
    }
}

// Handle HELLO_REPLY: read the message and send CONNECT to every record.
static void handle_hello_reply(int sockfd, const uint8_t *buf, ssize_t len,
                        struct sockaddr_in *sender, struct sockaddr_in *receiver) {
    // Verify we have at least have type (1 byte) + count (2 bytes).
    if (len < MESSAGE_LENGTH + COUNT_LENGTH) {
        error_msg(buf, len);
        // error("HELLO_REPLY doesn't have count and is very small (<3 bytes). Ignoring...");
        return;
    }

    // Read the 2-byte count.
    uint16_t count;
    memcpy(&count, buf + MESSAGE_LENGTH, COUNT_LENGTH);
    count = ntohs(count);
    
    // Check the length of entire message.
    size_t expected = MESSAGE_LENGTH + COUNT_LENGTH + count * PEER_INFO_LENGTH;
    if ((size_t)len != expected) {
        error_msg(buf, len);
        return;
    }

    // Verify records.
    size_t pos = MESSAGE_LENGTH + COUNT_LENGTH;
    struct sockaddr_in peers[count];

    for (size_t i = 0; i < count; ++i) {
        // Read address length and check if it is equal to 4.
        uint8_t addr_len = buf[pos];
        if (addr_len != ADDRESS_LENGTH) {
            error_msg(buf, len);
            return;
        }
        
        // Create the peer and consume the length byte.
        struct sockaddr_in peer = { .sin_family = AF_INET };
        pos += 1;

        // Copy 4-byte IPv4 address.
        memcpy(&peer.sin_addr.s_addr, buf + pos, ADDRESS_LENGTH);
        pos += ADDRESS_LENGTH;

        // Copy 2-byte port.
        memcpy(&peer.sin_port, buf + pos, PORT_LENGTH);
        pos += PORT_LENGTH;
        
        // Verify port.
        if (peer.sin_port == 0) {
            error_msg(buf, len);
            return;
        }

        // Check if sender or receiver is in the list.
        if ((peer.sin_addr.s_addr == sender->sin_addr.s_addr &&
            peer.sin_port == sender->sin_port)
            || (peer.sin_addr.s_addr == receiver->sin_addr.s_addr &&
            peer.sin_port == receiver->sin_port)) {
            error_msg(buf, len);
            return;
        }

        peers[i] = peer;
    }

    // Everything is right, we can send CONNECT to everyone.
    for (size_t i = 0; i < count; ++i) {
        send_connect(sockfd, &peers[i]);
    }

    // And add sender to our list.
    add_peer(sender);
}

static void handle_connect(int sockfd, const uint8_t *buf, ssize_t len, struct sockaddr_in *sender) {
    // Check if message has needed length.
    if (len != MESSAGE_LENGTH) {
        error_msg(buf, len);
    }
    
    if (peer_count < MAX_PEERS) {
        send_ack_connect(sockfd, sender);
        add_peer(sender);
    } else {
        error_msg(buf, len);
    }
}

static void handle_ack_connect(const uint8_t *buf, ssize_t len, struct sockaddr_in *sender) {
    // Check if message has needed length.
    if (len != MESSAGE_LENGTH) {
        error_msg(buf, len);
    }
    
    if (peer_count < MAX_PEERS) {
        add_peer(sender);
    } else {
        error_msg(buf, len);
    }
}

static void handle_sync_start(int sockfd, const struct sockaddr_in *dest, 
                                        const uint8_t *buf, ssize_t len) {
    // We will handle it only if are not mid-exchange with other peer.
    if (sync_active) {
        error_msg(buf, len);
        return;
    }

    // Check the length.
    if (len != MESSAGE_LENGTH + SYNCHRONIZED_LENGTH + TIMESTAMP_LENGTH) {
        error_msg(buf, len);
        return;
    }

    // Process the message.
    uint8_t peer_lvl = buf[1];
    uint64_t netT1; 
    memcpy(&netT1, buf + MESSAGE_LENGTH + SYNCHRONIZED_LENGTH, TIMESTAMP_LENGTH);
    uint64_t T1 = be64toh(netT1);

    // Check if it is a known peer and find its id.
    int peer_id = find_peer_id(dest);
    if (peer_id < 0) {
        debug("SYNC_START: don't know sender. Ignoring... \n");
        error_msg(buf, len);
        return;
    }

    if (sync_parent_idx == peer_id) {
        // If it is my parent, reset timeout.
        sync_time_start = get_natural_clock();

        if (peer_lvl >= my_sync_level) {
            // My parent now has higher sync_level.
            reset_parent();
            
            debug("SYNC_START: sender is my parent and his lvl doesn't meet the requirements. I am not longer synchronized! \n");
            error_msg(buf, len);
            return;
        }
    } else {
        if ((uint16_t)(peer_lvl + 2) > my_sync_level) {
            debug("SYNC_START: sender is not my parent and his lvl doesn't meet the requirements. Ignoring... \n");
            error_msg(buf, len);
            return;
        }
    }

    // Accept and start exchange.
    sync_parent_idx = peer_id;
    sync_active = true;
    sync_T1 = T1;
    sync_T2 = get_natural_clock();

    // Send request delay. 
    send_delay_request(sockfd, dest);
}

static void handle_delay_request(int sockfd, const uint8_t *buf, ssize_t len,
                                        const struct sockaddr_in *dest) {
    // Check the length.
    if (len != MESSAGE_LENGTH) {
        error_msg(buf, len);
        return;
    }

    // Check if it is a known peer.
    if (find_peer_id(dest) < 0) {
        debug("HANDLE_DELAY_REQUEST: don't know sender. Ignoring... \n");
        error_msg(buf, len);
        return;
    }

    send_delay_response(sockfd, dest);
}

static void handle_delay_response(const uint8_t *buf, ssize_t len, const struct sockaddr_in *sender) {
    // Check the length.
    if (len != MESSAGE_LENGTH + SYNCHRONIZED_LENGTH + TIMESTAMP_LENGTH) {
        debug("DELAY_RESPONSE: the message is too short!");
        error_msg(buf, len);
        return;
    }

    // Check if it is a known peer.
    if (find_peer_id(sender) < 0) {
        debug("HANDLE_DELAY_REQUEST: don't know sender. Ignoring...");
        error_msg(buf, len);
        return;
    }
    
    // Check if we have active synchronization.
    if (!sync_active || sync_parent_idx < 0) {
        debug("I don't have active synchronization!");
        error_msg(buf, len);
        return;
    }

    // Ensure it's from the peer we sync-started with.
    struct sockaddr_in *p = &peers[sync_parent_idx].addr;
    if (p->sin_addr.s_addr != sender->sin_addr.s_addr ||
        p->sin_port != sender->sin_port) {
        debug("It is not the peer I started synchronization with!");
        error_msg(buf, len);
        return;
    }

    uint8_t lvl = buf[1];
    uint64_t netT4;
    memcpy(&netT4, buf + MESSAGE_LENGTH + SYNCHRONIZED_LENGTH, TIMESTAMP_LENGTH);
    uint64_t T4 = be64toh(netT4);
    sync_T4 = T4;

    // Compute offset = (T2 - T1 + T3 - T4) / 2
    clock_offset = ((int64_t)sync_T2 - (int64_t)sync_T1 
                            + (int64_t)sync_T3 - (int64_t)sync_T4) / 2;

    // Move up one level.
    my_sync_level = lvl + 1;

    // Handshake done.
    sync_active = false;

    debug("Synchronization process has ended! My level is %d, clock offset: %" PRId64 "\n", my_sync_level, clock_offset);
}

static void handle_leader(const uint8_t *buf, ssize_t len) {
    // Check the length.
    if (len != MESSAGE_LENGTH + SYNCHRONIZED_LENGTH) {
        error_msg(buf, len);
        return;
    }

    uint8_t lvl = buf[SYNCHRONIZED_LENGTH];

    // Become leader.
    if (lvl == 0) {
        my_sync_level = 0;
        leader_pending = true;
        leader_start_ms = get_natural_clock();
        sync_active = false;
        sync_parent_idx = -1;
        clock_offset = 0;

        debug("Became leader, will start SYNC_START in %u ms. \n", LEADER_DELAY_MS);
    // Stepping down from leader.
    } else if (lvl == 255 && my_sync_level == 0) {
        my_sync_level = 255;
        leader_pending = false;

        debug("Stepped down from leader. \n");
    // Message is incorrect.
    } else {
        error_msg(buf, len);
    }
}

static void handle_get_time(int sockfd, const uint8_t *buf, ssize_t len, const struct sockaddr_in *dest) {
    // Check the length.
    if (len != MESSAGE_LENGTH) {
        error_msg(buf, len);
        return;
    }

    send_time(sockfd, dest);
}

// "Peers must send SYNC_START messages every 5-10 seconds..."
void timeout_send_sync_start(int sockfd) {
    if (my_sync_level >= 254) return;

    static uint64_t last_sync_ms = 0;
    static uint64_t sync_interval = 0;
    uint64_t now = get_natural_clock();
    int range = SYNC_START_MAX_MS - SYNC_START_MIN_MS + 1;

    // Handle leader.
    if (my_sync_level == 0 && leader_pending) {
        // It's not yet time.
        if (now - leader_start_ms < LEADER_DELAY_MS) {
            return;
        }
        
        // It's time to send SYNC_START!
        leader_pending = false;
        last_sync_ms = now;

        debug("Leader delay elapsed, sending first SYNC_START\n");
        send_sync_start(sockfd);
        sync_interval = SYNC_START_MIN_MS + (rand() % range);
        return;
    }

    // Initialize sync_interval on first call.
    if (sync_interval == 0) {
        sync_interval = SYNC_START_MIN_MS + (rand() % range);
    }

    if (now - last_sync_ms >= sync_interval && !sync_active) {
        send_sync_start(sockfd);
        last_sync_ms = now;

        // New sync_interval.
        sync_interval = SYNC_START_MIN_MS + (rand() % range);
    }
}

// Timeout for DELAY_* exchange after 5–10 seconds.
static void timeout_delay_exchange(void) {
    static bool armed = false;
    static uint64_t start_ms = 0;
    static uint64_t to_ms = 0;

    int range = DELAY_EXCHANGE_MAX_MS - DELAY_EXCHANGE_MIN_MS + 1;

    // First time after sending DELAY_REQUEST (sync_active=true).
    if (sync_active && !armed) {
        armed = true;
        start_ms = get_natural_clock();
        to_ms = DELAY_EXCHANGE_MIN_MS + (rand() % range);
    }

    // Finished or aborted.
    if (!sync_active && armed) {        
        armed = false;
        return;
    }

    // Main check.
    if (armed) {
        uint64_t now = get_natural_clock();

        if (now - start_ms >= to_ms) {
            debug("DELAY exchange timed out after %.1f s! Aborting... \n",
                    (now - start_ms) / 1000.0);

            // Abort.
            reset_parent();

            armed = false;
        }
    }
}

// Keep‑alive: if no SYNC_START from our parent 
// in 20–30 seconds -> reset to 255.
static void timeout_sync_keepalive(void) {
    static bool armed = false;
    static uint64_t to_ms = 0;

    int range = KEEPALIVE_MAX_MS - KEEPALIVE_MIN_MS + 1;
    // Arm if we have parent and not yet armed.
    if (sync_parent_idx >= 0 && !armed) {
        armed = true;
        sync_time_start = get_natural_clock();
        to_ms = KEEPALIVE_MIN_MS + (rand() % range);
    }

    // Disarm if we lost parent.
    if (sync_parent_idx < 0 && armed) {
        armed = false;
        return;
    }

    // Main timeout check.
    if (armed) {
        uint64_t now = get_natural_clock();

        if (now - sync_time_start >= to_ms) {
            debug("No SYNC_START in %.1f s (threshold %.1f s) from parent! \
                I don't have parent anymore. \n",
                (now - sync_time_start) / 1000.0,
                to_ms / 1000.0);

            // Reset.
            reset_parent();

            armed = false;
        }
    }
}

int main(int argc, char *argv[]) {
    srand(time(NULL)); // Initialize for timeouts.

    /* --- Parse command‑line options --- */
    const char *bind_address = "0.0.0.0";
    uint16_t port = 0;
    const char *peer_address = NULL;
    uint16_t peer_port = 0;
    int opt;

    // Check for duplicates. 
    bool seen[4] = {false, false, false, false};

    while ((opt = getopt(argc, argv, "b:p:a:r:")) != -1) {
        switch (opt) {
            case 'b':
                if (seen[0]) usage(argv[0]);

                bind_address = optarg;
                seen[0] = true;
                break;
            case 'p':
                if (seen[1]) usage(argv[0]);

                port = read_port(optarg);
                seen[1] = true;
                break;
            case 'a':
                if (seen[2]) usage(argv[0]);

                peer_address = optarg;
                seen[2] = true;
                break;
            case 'r':
                if (seen[3]) usage(argv[0]);

                peer_port = read_port(optarg);
                if (peer_port == 0) usage(argv[0]);

                seen[3] = true;
                break;
            default:
                usage(argv[0]);
        }
    }

    // Ensure -a and -r come together or not at all
    if ((peer_address && peer_port == 0) || (!peer_address && peer_port != 0))
        fatal("Options -a and -r must be provided together!");

    // Debug.
    debug("Bind: %s:%" PRIu16 "\n", bind_address, port);
    if (peer_address) {
        debug("Initial peer: %s:%" PRIu16 "\n", peer_address, peer_port);
    } else {
        debug("No initial peer\n");
    }

    /* --- UDP socket setup --- */

    // Create socket.
    int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0)
        syserr("socket");

    // Configure address. IP must be numeric. 
    struct sockaddr_in my_address = get_address(bind_address, port, true);

    // Bind to the address/port.
    if (bind(sockfd, (struct sockaddr *)&my_address, sizeof(my_address)) < 0)
        syserr("bind");

    // If port was 0, retrieve the automatically assigned port.
    if (port == 0) {
        struct sockaddr_in sin;
        socklen_t len = sizeof(sin);
        if (getsockname(sockfd, (struct sockaddr *)&sin, &len) < 0)
            syserr("getsockname");
        port = ntohs(sin.sin_port);
        my_address.sin_port = sin.sin_port;
    }

    // Set non‑blocking mode.
    int flags = fcntl(sockfd, F_GETFL, 0);
    if (flags < 0) syserr("fcntl F_GETFL");
    if (fcntl(sockfd, F_SETFL, flags | O_NONBLOCK) < 0)
        syserr("fcntl F_SETFL O_NONBLOCK");

    debug("Listening on %s:%" PRIu16 " (non-blocking UDP)\n", bind_address, port);

    /* --- Main Loop: Handling messages and doing timeouts --- */ 

    // If we were started with -a and -r, send HELLO to this peer.
    if (peer_address) {
        // Configure peer address. IP can be numeric or hostname. 
        struct sockaddr_in peer = get_address(peer_address, peer_port, false);
        send_hello(sockfd, &peer);
    }

    for(;;) {
        uint8_t buf[MAX_UDP_PAYLOAD];
        memset(buf, 0, sizeof(buf)); // Clean the buffer.

        int flags = 0;
        struct sockaddr_in sender_address;
        socklen_t address_length = sizeof(sender_address);

        // Attempt to receive one datagram.
        ssize_t len = recvfrom(sockfd, buf, sizeof(buf), flags,
                        (struct sockaddr*)&sender_address, &address_length);
        if (len < 0) {
            // No data available right now — sleep and retry.
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                usleep(POLL_INTERVAL_US);
            } else {
                syserr("recvfrom");
            }
        } else if (len == 0) { // Empty packet? Ignore.
            error("Empty packet received. Ignoring...");
        } else { // Handle packet.
            // The first byte must always be the message type.
            uint8_t msg = buf[0]; 

            switch (msg) {
            case MSG_HELLO:
                debug("Got HELLO from %s:%" PRIu16 "\n",
                    inet_ntoa(sender_address.sin_addr),
                    ntohs(sender_address.sin_port));
                
                handle_hello(sockfd, buf, len, &sender_address);
                break;

            case MSG_HELLO_REPLY:
                debug("Got HELLO_REPLY from %s:%" PRIu16 "\n",
                    inet_ntoa(sender_address.sin_addr),
                    ntohs(sender_address.sin_port));
                
                handle_hello_reply(sockfd, buf, len, &sender_address, &my_address);
                break;

            case MSG_CONNECT:
                debug("Got CONNECT from %s:%" PRIu16 "\n",
                    inet_ntoa(sender_address.sin_addr),
                    ntohs(sender_address.sin_port));

                handle_connect(sockfd, buf, len, &sender_address);
                break;

            case MSG_ACK_CONNECT:
                debug("Got ACK_CONNECT from %s:%" PRIu16 "\n",
                    inet_ntoa(sender_address.sin_addr),
                    ntohs(sender_address.sin_port));

                // Now both sides have each other in their peer lists.
                handle_ack_connect(buf, len, &sender_address);
                break;

            case MSG_SYNC_START:
                debug("Got SYNC_START from %s:%" PRIu16 "\n",
                    inet_ntoa(sender_address.sin_addr),
                    ntohs(sender_address.sin_port));

                handle_sync_start(sockfd, &sender_address, buf, len);
                break;
        
            case MSG_DELAY_REQUEST:
                debug("Got DELAY_REQUEST from %s:%" PRIu16 "\n",
                    inet_ntoa(sender_address.sin_addr),
                    ntohs(sender_address.sin_port));

                handle_delay_request(sockfd, buf, len, &sender_address);
                break;
        
            case MSG_DELAY_RESPONSE:
                debug("Got DELAY_RESPONSE from %s:%" PRIu16 "\n",
                    inet_ntoa(sender_address.sin_addr),
                    ntohs(sender_address.sin_port));

                handle_delay_response(buf, len, &sender_address);
                break;
            
            case MSG_LEADER:
                debug("Got LEADER (synchronized=%u)\n", buf[1]);
                handle_leader(buf, len);
                break;
            
            case MSG_GET_TIME:
                debug("Got GET_TIME. Sending a reply.");
                handle_get_time(sockfd, buf, len, &sender_address);
                break;

            default:
                // Unknown message type – ignore.
                debug("Received unknown message type. Ignoring...");
                error_msg(buf, len);
                break;
            }
        }

        // TIMEOUTs:
        timeout_send_sync_start(sockfd);
        timeout_delay_exchange();
        timeout_sync_keepalive();
    }

    close(sockfd);
    return 0;
}
