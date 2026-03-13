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
#include <poll.h>
#include <math.h>

#include "err.h"
#include "common.h"

// Strategy types.
#define STRATEGY_OWN  0
#define STRATEGY_AUTO 1

#define ID_MAX       128    // Maximum length of player_id.
#define BUFFER_SIZE  4096

#define TIMEOUT_MSEC 10     // poll() timeout (in milliseconds).

// Globals for parameters.
static const char *player_id = NULL;
static const char *server_address = NULL;
static uint16_t server_port = 0;
static bool com_ipv4 = false;
static bool com_ipv6 = false;
static int strategy_type = STRATEGY_OWN;

static bool received_coeff = false;
static double *coeffs = NULL;       // Will hold a_0…a_N after COEFF.
static int degree = -1;             // N.
static int K_global = -1;           // K.
static int next_point = 0;
static bool pending_put = false;    // True if we have sent a PUT and await STATE.
static double *sent_vals = NULL;

// Process a single server‐side message (rawline without CRLF).
static void process_server_line(char *rawline, int sockfd) {
    // Tokenize the message.
    char *argv[BUFFER_SIZE / 2];
    int argc = 0;
    tokenize_line(rawline, argv, &argc);
    if (argc == 0) return;

    if (strcmp(argv[0], "COEFF") == 0) {
        // Already seen COEFF.
        if (received_coeff) {
            error("bad message from server: %s\n", rawline);
            return;
        }
        
        // Store coefficients.
        degree = argc - 2;

        coeffs = malloc(sizeof(double) * (degree + 1));
        if (!coeffs) fatal("malloc");
        sent_vals = malloc(sizeof(double) * (degree + 1));
        if (!sent_vals) fatal("malloc");

        for (int i = 0; i <= degree; i++) {
            coeffs[i] = strtod(argv[i + 1], NULL);
            sent_vals[i] = 0.0;
        }

        next_point = 0;
        pending_put = false;
        received_coeff = true;

        // Received coefficients: print them.
        printf("Received coefficients");
        for (int i = 1; i < argc; i++) {
            printf(" %s", argv[i]);
        }
        printf("\n");
    }
    else if (strcmp(argv[0], "STATE") == 0) {
        pending_put = false;

        if (K_global < 0) {
            K_global = argc - 1;  

            // If K>N, we need bigger array.
            if (K_global > degree) {
                double *new_sent = malloc(sizeof(double) * (K_global + 1));
                if (!new_sent) fatal("malloc");
                // Copy old 0..degree entries.
                for (int i = 0; i <= degree; i++) {
                    new_sent[i] = sent_vals[i];
                }
                // Zero out everything from degree+1..K_global.
                for (int i = degree + 1; i <= K_global; i++) {
                    new_sent[i] = 0.0;
                }
                // Free old array and reassign.
                free(sent_vals);
                sent_vals = new_sent;
            }
        }

        // Received state: print it.
        printf("Received state");
        for (int i = 1; i < argc; i++) {
            printf(" %s", argv[i]);
        }
        printf("\n");
    }
    else if (strcmp(argv[0], "BAD_PUT") == 0) {
        // Server indicates bad PUT.
        printf("Received BAD_PUT %s %s\n", argv[1], argv[2]);
    }
    else if (strcmp(argv[0], "PENALTY") == 0) {
        // Server indicates penalty.
        printf("Received PENALTY %s %s\n", argv[1], argv[2]);
    }
    else if (strcmp(argv[0], "SCORING") == 0) {
        // End of game: print and exit.
        printf("Game end, scoring:");
        for (int i = 1; i < argc; i += 2) {
            printf(" %s %s", argv[i], argv[i + 1]);
        }
        printf("\n");

        if (coeffs) free(coeffs);
        if (sent_vals) free(sent_vals);

        // Close and exit.
        close(sockfd);
        exit(0);
    }
    else {
        error("bad message from server: %s\n", rawline);
    }
}

// Attempt to read from server socket, accumulate into inbuf, process complete lines.
static void handle_server_data(int sockfd, char *inbuf, int *inbuf_used) {
    char buf[BUFFER_SIZE];
    ssize_t rlen = read(sockfd, buf, sizeof(buf));
    if (rlen < 0) {
        syserr("read from server");
    }
    if (rlen == 0) {
        // Server closed.
        fatal("unexpected server disconnect\n");
    }
    // Append to inbuf.
    if (rlen > BUFFER_SIZE - *inbuf_used) rlen = BUFFER_SIZE - *inbuf_used;
    memcpy(inbuf + *inbuf_used, buf, rlen);
    *inbuf_used += rlen;

    // Process complete lines ending in "\r\n".
    while (true) {
        int eol_pos = -1;
        for (int j = 0; j < *inbuf_used; j++) {
            if (j + 1 < *inbuf_used && inbuf[j] == '\r' && inbuf[j+1] == '\n') {
                eol_pos = j;
                break;
            }
            if (inbuf[j] == '\n') {
                eol_pos = j;
                break;
            }
        }
        if (eol_pos < 0) break;

        int linelen;
        if (eol_pos + 1 < *inbuf_used && inbuf[eol_pos] == '\r' && inbuf[eol_pos+1] == '\n') {
            linelen = eol_pos + 2;
        } else {
            linelen = eol_pos + 1;
        }
        // Copy the line into linebuf.
        char linebuf[BUFFER_SIZE];
        memcpy(linebuf, inbuf, linelen);
        linebuf[linelen] = '\0';

        // Remove this line from inbuf.
        int remain = *inbuf_used - linelen;
        memmove(inbuf, inbuf + linelen, remain);
        *inbuf_used = remain;

        // Build rawline.
        char rawline[BUFFER_SIZE];
        if (linelen >= 2 && linebuf[linelen-2] == '\r' && linebuf[linelen-1] == '\n') {
            memcpy(rawline, linebuf, linelen - 2);
            rawline[linelen - 2] = '\0';
        } else {
            memcpy(rawline, linebuf, linelen);
            rawline[linelen] = '\0';
        }

        process_server_line(rawline, sockfd);
    }
}

// Read a line from stdin (ending in '\n'), parse two tokens, send PUT command.
static void handle_user_input(int sockfd) {
    char line[BUFFER_SIZE];
    if (fgets(line, sizeof(line), stdin) == NULL) {
        // either EOF or error.
        if (feof(stdin)) {
            // no more input; just return.
            return;
        } else {
            error("fgets");
            return;
        }
    }
    // At this point `line` includes the trailing '\n'.
    // Strip it:
    size_t len = strlen(line);
    if (len > 0 && line[len-1] == '\n') {
        line[len-1] = '\0';
    }
    // Tokenize: expecting two tokens (point and value).
    char *argv[3];
    int argc = 0;
    tokenize_line(line, argv, &argc);
    if (argc != 2) {
        error("invalid input line \"%s\"\n", line);
        return;
    }
    long dummy;
    if (!parse_int(argv[0], &dummy) || !validate_rational(argv[1])) {
        error("invalid input line \"%s\"\n", line);
        return;
    }

    // Build and send PUT.
    char put_msg[BUFFER_SIZE];
    int pos = snprintf(put_msg, sizeof(put_msg),
                        "PUT %s %s\r\n", argv[0], argv[1]);
    if (write(sockfd, put_msg, pos) < 0) {
        fatal("write PUT: %s", strerror(errno));
    }
    printf("Putting %s in %s\n", argv[1], argv[0]);
}

static void auto_strategy_put(int sockfd) {
    // Only send if we have coefficients and no PUT is still pending.
    if (!received_coeff || pending_put) {
        return;
    }

    int x;
    double target, already, remaining, to_send;

    // Choose x = next_point (never advance until we've fully reached target).
    if (next_point < K_global || next_point <= degree) {
        x = next_point;
        // Compute target = f(x).
        double xpow = 1.0;
        target = 0.0;
        for (int i = 0; i <= degree; i++) {
            target += coeffs[i] * xpow;
            xpow *= (double)x;
        }
        already = sent_vals[x];
        remaining = target - already;

        // Determine chunk.
        if (remaining >  5.0) to_send = 5.0;
        else if (remaining < -5.0) to_send = -5.0;
        else to_send = remaining;

        if (fabs(remaining) <= 5.0) {
            next_point++;
        }
    } else {
        // Once all 0..degree are “done” just keep sending zero at x=0.
        x = 0;
        target = coeffs[0];
        already = sent_vals[0];
        remaining = target - already;

        if (remaining > 5.0) to_send = 5.0;
        else if (remaining < -5.0) to_send = -5.0;
        else to_send = remaining;

        // If we actually reached exactly f(0), then send zero..
        if (fabs(remaining) <= 5.0) {
            // We have reached target.
            to_send = 0.0;
        }
    }

    // Update our local “already sent”.
    sent_vals[x] += to_send;

    // Format and send PUT.
    char buf[BUFFER_SIZE];
    int n = snprintf(buf, sizeof(buf), "PUT %d %.7f\r\n", x, to_send);
    if (n < 0 || n >= (int)sizeof(buf)) {
        return;
    }
    if (write(sockfd, buf, n) < 0) {
        syserr("write put");
    }
    printf("Putting %.7f in %d\n", to_send, x);
    pending_put = true;
}

static void usage(const char *prog) {
    fatal(
        "Usage: %s [-u player_id] [-s server] [-p port] [-4] [-6] [-a] \n"
        "  -u player_id  player identifier (numbers and English letters, required) \n"
        "  -s server     ip or hostname of the server (required) \n"
        "  -p port       port of the server (required) \n"
        "  -4            communication with server through IPv4 \n"
        "  -6            communication with server through IPv6 \n"
        "  -a            type of strategy",
        prog
    );
}

static int create_tcp_socket_auto(const char *host, uint16_t port,
                       struct sockaddr_storage *out_addr,
                       socklen_t *out_len) {
    struct addrinfo hints, *res, *rp;
    int socket_fd = -1;

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;       // IPv4 or IPv6.
    hints.ai_socktype = SOCK_STREAM;   // TCP.
    hints.ai_protocol = IPPROTO_TCP;   // TCP.

    int errcode = getaddrinfo(host, NULL, &hints, &res);
    if (errcode != 0) {
        fatal("getaddrinfo (auto): %s", gai_strerror(errcode));
    }

    for (rp = res; rp != NULL; rp = rp->ai_next) {
        if (rp->ai_family == AF_INET) {
            struct sockaddr_in tmp4;
            memcpy(&tmp4, rp->ai_addr, sizeof(tmp4));
            tmp4.sin_port = htons(port);

            socket_fd = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
            if (socket_fd < 0) {
                continue;
            }

            memcpy(out_addr, &tmp4, sizeof(tmp4));
            *out_len = sizeof(tmp4);

            freeaddrinfo(res);
            return socket_fd;
        } else if (rp->ai_family == AF_INET6) {
            struct sockaddr_in6 tmp6;
            memcpy(&tmp6, rp->ai_addr, sizeof(tmp6));
            tmp6.sin6_port = htons(port);

            socket_fd = socket(AF_INET6, SOCK_STREAM, IPPROTO_TCP);
            if (socket_fd < 0) {
                continue;
            }

            memcpy(out_addr, &tmp6, sizeof(tmp6));
            *out_len = sizeof(tmp6);
            freeaddrinfo(res);
            return socket_fd;
        }
    }

    freeaddrinfo(res);
    fatal("Failed to create socket or select address.");
    return -1; // unreachable.
}

static int create_socket() {
    int socket_fd = -1;
    struct sockaddr_storage server_storage;
    struct sockaddr *server_addr = NULL;
    socklen_t server_addr_len = 0;

    // Must be IPv4.
    if (com_ipv4 && !com_ipv6) {
        struct sockaddr_in addr4 = get_address(server_address, server_port);
        socket_fd = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        if (socket_fd < 0) {
            fatal("socket (IPv4): %s", strerror(errno));
        }
        memcpy(&server_storage, &addr4, sizeof(addr4));
        server_addr = (struct sockaddr *)&server_storage;
        server_addr_len = sizeof(addr4);
    // Must be IPv6.
    } else if (com_ipv6 && !com_ipv4) {
        struct sockaddr_in6 addr6 = get_server_address_ipv6(server_address, server_port);
        socket_fd = socket(AF_INET6, SOCK_STREAM, IPPROTO_TCP);
        if (socket_fd < 0) {
            fatal("socket (IPv6): %s", strerror(errno));
        }
        memcpy(&server_storage, &addr6, sizeof(addr6));
        server_addr = (struct sockaddr *)&server_storage;
        server_addr_len = sizeof(addr6);
    // Any.
    } else {
        socket_fd = create_tcp_socket_auto(server_address, server_port,
                                        &server_storage, &server_addr_len);
        server_addr = (struct sockaddr *)&server_storage;
    }

    // Try connect to the server.
    if (connect(socket_fd, server_addr, server_addr_len) < 0) {
        close(socket_fd);
        fatal("connect: %s", strerror(errno));
    }

    // IP and port.
    char addr_str[INET6_ADDRSTRLEN];
    uint16_t port;

    if (server_addr->sa_family == AF_INET) {
        struct sockaddr_in *s4 = (struct sockaddr_in *)server_addr;
        inet_ntop(AF_INET, &s4->sin_addr, addr_str, sizeof(addr_str));
        port = ntohs(s4->sin_port);
    } else {  /* AF_INET6 */
        struct sockaddr_in6 *s6 = (struct sockaddr_in6 *)server_addr;
        inet_ntop(AF_INET6, &s6->sin6_addr, addr_str, sizeof(addr_str));
        port = ntohs(s6->sin6_port);
    }

    printf("Connected to the server: [%s]:%u\n", addr_str, port);

    return socket_fd;
}

static void parse_options(int argc, char *argv[]) {
    int opt;

    while ((opt = getopt(argc, argv, "u:s:p:46a")) != -1) {
        switch (opt) {
            case 'u':
                player_id = optarg;
                break;
            case 's':
                server_address = optarg;
                break;
            case 'p':
                server_port = read_port(optarg);
                if (server_port == 0) usage(argv[0]);
                break;
            case '4':
                com_ipv4 = true;
                break;
            case '6':
                com_ipv6 = true;
                break;
            case 'a':
                strategy_type = STRATEGY_AUTO;
                break;
            default:
                usage(argv[0]);
        }
    }

    if (!player_id || !server_address || server_port == 0)
        usage(argv[0]);

    for (const char *p = player_id; *p != '\0'; ++p) {
        char c = *p;
        if (!((c >= '0' && c <= '9') ||
                (c >= 'A' && c <= 'Z') ||
                (c >= 'a' && c <= 'z'))) {
            fatal("Player id must contain only numbers and English letters!");
        }
    }

    printf("Program started with: player_id=\"%s\", server=\"%s\", port=%u, com_ipv4=%d, com_ipv6=%d, strategy=%d\n",
            player_id, server_address, (unsigned)server_port, (int)com_ipv4, (int)com_ipv6, strategy_type);
}

int main(int argc, char *argv[]) {
    srand(time(NULL)); // Initialize for timeouts.

    parse_options(argc, argv);

    int sockfd = create_socket();

    // Send HELLO immediately.
    char hello_message[ID_MAX + 16];
    snprintf(hello_message, sizeof(hello_message), "HELLO %s\r\n", player_id);
    if (write(sockfd, hello_message, strlen(hello_message)) < 0) {
        fatal("write: %s", strerror(errno));
    }
    printf("Sent message: %s", hello_message);

    // Prepare poll descriptors: 0 = stdin (if own strategy), 1 = sockfd.
    struct pollfd fds[2];
    int nfds = 0;

    // Always monitor socket for incoming data.
    fds[nfds].fd = sockfd;
    fds[nfds].events = POLLIN;
    nfds++;

    // If using own strategy, also monitor stdin.
    if (strategy_type == STRATEGY_OWN) {
        fds[nfds].fd = STDIN_FILENO;
        fds[nfds].events = POLLIN;
        nfds++;
    }

    // Buffer to accumulate data from server.
    char inbuf[BUFFER_SIZE];
    int inbuf_used = 0;

    while (true) {
        int ret = poll(fds, nfds, TIMEOUT_MSEC);
        if (ret < 0) {
            if (errno == EINTR) continue;
            syserr("poll");
        }

        if (fds[0].revents & POLLIN) {
            handle_server_data(sockfd, inbuf, &inbuf_used);
        }

        if (strategy_type == STRATEGY_OWN && nfds > 1 
                    && (fds[1].revents & POLLIN) && received_coeff) {
            handle_user_input(sockfd);
        }

        if (strategy_type == STRATEGY_AUTO) {
            auto_strategy_put(sockfd);
        }
    }

    close(sockfd);
    return 0;
}
