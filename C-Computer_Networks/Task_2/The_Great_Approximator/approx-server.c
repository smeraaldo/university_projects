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
#include <signal.h>

#include "err.h"
#include "common.h"

// Default values for parameters.
#define PORT_DEFAULT 0
#define K_DEFAULT    100
#define N_DEFAULT    4
#define M_DEFAULT    131

// Max values for parameters.
#define K_MAX 10000
#define N_MAX 8
#define M_MAX 12341234

#define CONNECTIONS  1024   // Max number of simultaneous client slots.
#define BUFFER_SIZE  4096   // Per‐client read buffer size.
#define ID_MAX       128    // Maximum length of player_id.
#define TIMEOUT_MSEC 10     // poll() timeout (in milliseconds).

// Timeouts (in seconds).
#define TIMEOUT_HELLO   3
#define TIMEOUT_BAD_PUT 1

// Punishments.
#define PUNISHMENT_BAD_PUT 10
#define PUNISHMENT_PENALTY 20

static bool finish = false;

// Globals for parameters.
static uint16_t port = PORT_DEFAULT;
static size_t k_value = K_DEFAULT;
static size_t n_value = N_DEFAULT;
static size_t m_value = M_DEFAULT;
static FILE *coef_fp = NULL;

static size_t active_clients = 0;
static size_t total_puts = 0;

typedef struct {
    int      fd;                 // Client socket FD (-1 if unused).
    bool     seen_hello;         // Has this client sent HELLO yet?
    char     player_id[ID_MAX];  // Player identifier.
    double   *coeffs;            // Polynomial coefficients [0..N].
    double   *r;                 // Current approximation [0..K].
    int      inbuf_used;         // Bytes currently in inbuf.
    char     inbuf[BUFFER_SIZE]; // Buffer accumulating until "\r\n".
    time_t   connect_time;       // Time client connected (for HELLO timeout).
    int      small_letters;      // Number of lowercase letters in player_id.
    int      penalty;            // Accumulated penalty points.
    bool     coeff_sent;         // True once COEFF has been written to this client.
    size_t   puts_made;          // How many valid PUTs this client sent.
    char     ipbuf[INET6_ADDRSTRLEN]; // IP
    uint16_t portnum;                 // Port

    bool     waiting_state;       // True if delaying STATE.
    time_t   state_time;          // Time when we should send STATE.
    bool     waiting_badput;      // True if delaying BAD_PUT.
    time_t   badput_time;         // Time when we should send BAD_PUT.
    char     pending_bad_point[32]; // Buffer for the point string.
    char     pending_bad_value[32]; // Buffer for the value string.
} client_t;

static void catch_int(int sig);
static void usage(const char *prog);
static int create_listening_socket();
static void initialize_clients(client_t *clients, struct pollfd *pollfds);
static void close_client(int idx, client_t *clients, struct pollfd *pollfds);
static void accept_new_client(int listen_fd, client_t *clients, struct pollfd *pollfds);
static void handle_client_data(int idx, client_t *clients, struct pollfd *pollfds);
static bool process_hello(int idx, client_t *clients, const char *line);
static void send_coeffs(int idx, client_t *clients, const char *coeff_line);
static void process_put(int idx, client_t *clients, const char *line);
static void send_state(int idx, client_t *clients);
static void send_bad_put_schedule(int idx, client_t *clients, const char *point_str, const char *value_str);
static void send_penalty(int idx, client_t *clients, const char *point_str, const char *value_str);
static void check_hello_timeouts(client_t *clients, struct pollfd *pollfds);
static void send_scoring(client_t *clients, struct pollfd *pollfds);
static double compute_score(client_t *c);
static int cmp_clients(const void *a, const void *b);
static int count_lowercase(const char *s);
static double eval_poly(double *coeffs, int N, int x);
static void process_delayed_responses(client_t *clients);

/* Termination signal handling */
static void catch_int(int sig) {
    finish = true;
    printf("\nSignal %d caught, no new connections will be accepted\n", sig);
}

static void usage(const char *prog) {
    fatal(
        "Usage: %s [-p port] [-k value] [-n value] [-m value] [-f file]\n"
        "  -p port      listening TCP port\n"
        "  -k value     K (1..10000)\n"
        "  -n value     N (1..8)\n"
        "  -m value     M (1..12341234)\n"
        "  -f file      coefficients file (required)",
        prog
    );
}

/**
 * Create a listening socket on the given port.
 * First try IPv6; if not supported, fall back to IPv4.
 * If IPv6 succeeds, disable IPV6_V6ONLY so that it also accepts IPv4‐mapped connections.
 */
static int create_listening_socket() {
    int socket_fd;
    int off = 0;
    struct sockaddr_storage bind_addr;
    socklen_t bind_len;

    // Try IPv6.
    socket_fd = socket(AF_INET6, SOCK_STREAM, 0);
    if (socket_fd < 0) {
        if (errno == EAFNOSUPPORT || errno == EPROTONOSUPPORT) {
            // No IPv6, fall back to IPv4.
            socket_fd = socket(AF_INET, SOCK_STREAM, 0);
            if (socket_fd < 0) syserr("socket(AF_INET)");

            struct sockaddr_in *addr4 = (struct sockaddr_in *)&bind_addr;
            memset(addr4, 0, sizeof(*addr4));
            addr4->sin_family = AF_INET;
            addr4->sin_addr.s_addr = htonl(INADDR_ANY);
            addr4->sin_port = htons(port);
            bind_len = sizeof(*addr4);

            if (bind(socket_fd, (struct sockaddr *)addr4, bind_len) < 0) syserr("bind(AF_INET)");
            if (listen(socket_fd, SOMAXCONN) < 0) syserr("listen(AF_INET)");

            printf("Server started (IPv4) on port %u\n", port);
            return socket_fd;
        } else {
            syserr("socket(AF_INET6)");
        }
    }

    // IPv6 succeeded, disable IPV6_V6ONLY.
    if (setsockopt(socket_fd, IPPROTO_IPV6, IPV6_V6ONLY, &off, sizeof(off)) < 0) {
        syserr("setsockopt(IPV6_V6ONLY)");
    }

    struct sockaddr_in6 *addr6 = (struct sockaddr_in6 *)&bind_addr;
    memset(addr6, 0, sizeof(*addr6));
    addr6->sin6_family = AF_INET6;
    addr6->sin6_addr = in6addr_any;
    addr6->sin6_port = htons(port);
    bind_len = sizeof(*addr6);

    if (bind(socket_fd, (struct sockaddr *)addr6, bind_len) < 0) syserr("bind(AF_INET6)");
    if (listen(socket_fd, SOMAXCONN) < 0) syserr("listen(AF_INET6)");

    printf("Server started (IPv6 + IPv4) on port %u\n", port);
    return socket_fd;
}

static void initialize_clients(client_t *clients, struct pollfd *pollfds) {
    for (int i = 0; i < CONNECTIONS; i++) {
        clients[i].fd             = -1;
        clients[i].seen_hello     = false;
        clients[i].coeffs         = NULL;
        clients[i].r              = NULL;
        clients[i].waiting_state  = false;
        clients[i].state_time     = 0;
        clients[i].waiting_badput = false;
        clients[i].badput_time    = 0;
        clients[i].inbuf_used     = 0;
        clients[i].connect_time   = 0;
        clients[i].small_letters  = 0;
        clients[i].penalty        = 0;
        clients[i].coeff_sent     = false;
        clients[i].puts_made      = 0;

        pollfds[i].fd     = -1;
        pollfds[i].events = POLLIN;
        pollfds[i].revents= 0;
    }
}

static void close_client(int idx, client_t *clients, struct pollfd *pollfds) {
    if (clients[idx].puts_made > 0) {
        total_puts -= clients[idx].puts_made;
    }

    close(clients[idx].fd);
    pollfds[idx].fd = -1;
    if (clients[idx].coeffs) {
        free(clients[idx].coeffs);
        clients[idx].coeffs = NULL;
    }
    if (clients[idx].r) {
        free(clients[idx].r);
        clients[idx].r = NULL;
    }
    clients[idx].fd            = -1;
    clients[idx].seen_hello    = false;
    clients[idx].waiting_state = false;
    clients[idx].inbuf_used    = 0;
    clients[idx].penalty       = 0;
    clients[idx].coeff_sent    = false;
    clients[idx].puts_made     = 0;
    clients[idx].ipbuf[0]      = '\0';
    clients[idx].portnum       = 0;

    active_clients--;
}

static void accept_new_client(int listen_fd, client_t *clients, struct pollfd *pollfds) {
    struct sockaddr_storage cli_addr;
    socklen_t cli_len = sizeof(cli_addr);
    int cli_fd = accept(listen_fd, (struct sockaddr *)&cli_addr, &cli_len);
    if (cli_fd < 0) {
        error("accept");
        return;
    }

    // Find free slot
    int slot = -1;
    for (int i = 1; i < CONNECTIONS; i++) {
        if (pollfds[i].fd == -1) {
            slot = i;
            break;
        }
    }
    if (slot == -1) {
        close(cli_fd);
        printf("Too many clients\n");
        return;
    }

    pollfds[slot].fd     = cli_fd;
    pollfds[slot].events = POLLIN;

    clients[slot].fd            = cli_fd;
    clients[slot].seen_hello    = false;
    clients[slot].coeffs        = NULL;
    clients[slot].r             = NULL;
    clients[slot].inbuf_used    = 0;
    clients[slot].connect_time  = time(NULL);
    clients[slot].small_letters = 0;
    clients[slot].penalty       = 0;
    clients[slot].coeff_sent    = false;
    clients[slot].puts_made     = 0;

    clients[slot].badput_time    = 0;
    clients[slot].waiting_badput = false;
    clients[slot].waiting_state  = false;
    clients[slot].state_time     = 0;

    // Print new client info.
    if (cli_addr.ss_family == AF_INET) {
        struct sockaddr_in *s4 = (struct sockaddr_in *)&cli_addr;
        inet_ntop(AF_INET, &s4->sin_addr, clients[slot].ipbuf, sizeof(clients[slot].ipbuf));
        clients[slot].portnum = ntohs(s4->sin_port);
    } else {
        struct sockaddr_in6 *s6 = (struct sockaddr_in6 *)&cli_addr;
        inet_ntop(AF_INET6, &s6->sin6_addr, clients[slot].ipbuf, sizeof(clients[slot].ipbuf));
        clients[slot].portnum = ntohs(s6->sin6_port);
    }

    active_clients++;

    printf("New client [%s]:%u\n", clients[slot].ipbuf, (unsigned)clients[slot].portnum);
}

static void handle_client_data(int idx, client_t *clients, struct pollfd *pollfds) {
    client_t *c = &clients[idx];
    char buf[BUFFER_SIZE];
    ssize_t rlen = read(c->fd, buf, sizeof(buf));
    if (rlen < 0) {
        error("read from client %d", idx);
        close_client(idx, clients, pollfds);
        return;
    }
    if (rlen == 0) {
        printf("Client %d disconnected\n", idx);
        close_client(idx, clients, pollfds);
        return;
    }

    // Append to inbuf.
    int avail = BUFFER_SIZE - c->inbuf_used;
    if (rlen > avail) rlen = avail;
    memcpy(c->inbuf + c->inbuf_used, buf, rlen);
    c->inbuf_used += rlen;

    // Process complete lines ending with "\r\n".
    while (true) {
        char *eol = NULL;
        for (int j = 0; j + 1 < c->inbuf_used; j++) {
            if (c->inbuf[j] == '\r' && c->inbuf[j+1] == '\n') {
                eol = &c->inbuf[j];
                break;
            }
        }
        if (!eol) break;

        int linelen = (eol - c->inbuf) + 2;

        // Copy exactly "HELLO ...\r\n" (or "PUT ...\r\n") into linebuf.
        char linebuf[BUFFER_SIZE];
        memcpy(linebuf, c->inbuf, linelen);
        linebuf[linelen] = '\0';

        // Shift the remainder of inbuf down.
        int remain = c->inbuf_used - linelen;
        memmove(c->inbuf, c->inbuf + linelen, remain);
        c->inbuf_used = remain;

        // Build rawline = line without the trailing "\r\n".
        char rawline[BUFFER_SIZE];
        // Copy up to but not including "\r\n".
        memcpy(rawline, linebuf, linelen - 2);
        rawline[linelen - 2] = '\0';

        // Make a copy tokline[] for tokenization.
        char tokline[BUFFER_SIZE];
        strncpy(tokline, rawline, BUFFER_SIZE);
        tokline[BUFFER_SIZE - 1] = '\0';

        // Tokenize tokline.
        char *argv[16];
        int   argc = 0;
        tokenize_line(tokline, argv, &argc);

        if (!c->seen_hello) {
            // Expect HELLO <player_id>, pass rawline so errors print full string.
            if (!process_hello(idx, clients, rawline)) {
                close_client(idx, clients, pollfds);
                return;
            }
        } else {
            if (argc != 3 || strcmp(argv[0], "PUT") != 0) {
                error("Bad message from [%s]:%u, %s: %s\n", c->ipbuf, (unsigned)c->portnum, c->player_id, rawline);
                continue;
            }

            if (!c->coeff_sent) {
                // If COEFF not sent yet, any PUT is penalized immediately.
                if (argc == 3 && strcmp(argv[0], "PUT") == 0) {
                    send_penalty(idx, clients, argv[1], argv[2]);
                    continue;
                }
            }
            if (c->waiting_state) {
                // Still waiting for STATE or BAD_PUT, cannot accept new PUT.
                if (argc == 3 && strcmp(argv[0], "PUT") == 0) {
                    send_penalty(idx, clients, argv[1], argv[2]);
                    continue;
                }
            }
            // Process valid PUT, pass rawline so diagnostics show full content.
            process_put(idx, clients, rawline);
        }
    }
}

static bool process_hello(int idx, client_t *clients, const char *line) {
    client_t *c = &clients[idx];
    char *argv[16];
    int   argc = 0;
    char  temp[BUFFER_SIZE];
    strncpy(temp, line, BUFFER_SIZE);
    tokenize_line(temp, argv, &argc);

    // Bad HELLO.
    if (argc != 2 || strcmp(argv[0], "HELLO") != 0) {
        error("Bad message from [%s]:%u, UNKNOWN: %s\n", c->ipbuf, (unsigned)c->portnum, line);
        return false;
    }
    // Validate player_id.
    const char *pid = argv[1];
    if (*pid == '\0' || strlen(pid) >= ID_MAX) {
        error("Bad message from [%s]:%u, UNKNOWN: %s\n", c->ipbuf, (unsigned)c->portnum, line);
        return false;
    }
    for (const char *p = pid; *p; p++) {
        if (!(( *p >= '0' && *p <= '9') ||
              (*p >= 'A' && *p <= 'Z') ||
              (*p >= 'a' && *p <= 'z'))) {
            error("Bad message from [%s]:%u, UNKNOWN: %s\n", c->ipbuf, (unsigned)c->portnum, line);
            return false;
        }
    }
    strcpy(c->player_id, pid);
    c->small_letters = count_lowercase(pid);
    c->seen_hello   = true;

    // Print info.
    printf("%s:%u is now known as %s\n", c->ipbuf, (unsigned)c->portnum, pid);

    // Read next line from file (COEFF ...).
    char coeff_line[BUFFER_SIZE];
    if (!fgets(coeff_line, sizeof(coeff_line), coef_fp)) {
        syserr("reading coefficient file");
    }

    send_coeffs(idx, clients, coeff_line);
    return true;
}

static void send_coeffs(int idx, client_t *clients, const char *coeff_line) {
    client_t *c = &clients[idx];
    // Send COEFF line to client.
    ssize_t w = write(c->fd, coeff_line, strlen(coeff_line));
    if (w < 0) error("write COEFF to client %d", idx);

    // Parse a0..aN.
    char *argv[16];
    int   argc = 0;
    char  temp[BUFFER_SIZE];
    strncpy(temp, coeff_line, BUFFER_SIZE);

    tokenize_line(temp, argv, &argc);

    if (argc != (int)(n_value + 1 + 1) || strcmp(argv[0], "COEFF") != 0) {
        fatal("Malformed COEFF in file");
    }

    c->coeffs = calloc(n_value + 1, sizeof(double));
    if (!c->coeffs) syserr("calloc coeffs");
    for (int k = 0; k <= (int)n_value; k++) {
        c->coeffs[k] = parse_double(argv[k+1]);
    }
    // Initialize r[] with exactly K+1 doubles.
    c->r = calloc(k_value + 1, sizeof(double));
    if (!c->r) syserr("calloc r[]");
    c->waiting_state = false;
    c->coeff_sent    = true;
    c->puts_made     = 0;

    // Debug print.
    printf("%s get coefficients", c->player_id);
    for (int k = 0; k <= (int)n_value; k++) {
        printf(" %.7g", c->coeffs[k]);
    }
    printf("\n");
}

static void process_put(int idx, client_t *clients, const char *line) {
    client_t *c = &clients[idx];
    // Tokenize.
    char *argv[16];
    int   argc = 0;
    char  temp[BUFFER_SIZE];
    strncpy(temp, line, BUFFER_SIZE);
    tokenize_line(temp, argv, &argc);

    // Parse point.
    long point;
    if (!parse_int(argv[1], &point)) {
        send_bad_put_schedule(idx, clients, argv[1], argv[2]);
        return;
    }
    // Parse value.
    if (!validate_rational(argv[2])) {
        send_bad_put_schedule(idx, clients, argv[1], argv[2]);
        return;
    }
    double value = parse_double(argv[2]);
    if (point < 0 || point > (long)k_value || value < -5.0 || value > 5.0) {
        send_bad_put_schedule(idx, clients, argv[1], argv[2]);
        return;
    }
    // Valid PUT: increment client and global counters.
    int p = (int)point;
    c->r[p] += value;
    c->puts_made++;       // record one more PUT from this client.
    total_puts++;         // increment global total.

    printf("%s puts %.7g in %d, current state", c->player_id, value, p);
    for (size_t x = 0; x <= k_value; x++) {
        printf(" %.7g", c->r[x]);
    }
    printf("\n");

    // Schedule a STATE for now + small_letters.
    time_t now = time(NULL);
    c->state_time = now + c->small_letters;
    c->waiting_state = true;
}

static void send_state(int idx, client_t *clients) {
    client_t *c = &clients[idx];
    char state_msg[BUFFER_SIZE];
    int  pos = snprintf(state_msg, sizeof(state_msg), "STATE");
    for (size_t x = 0; x <= k_value; x++) {
        pos += snprintf(state_msg + pos, sizeof(state_msg) - pos, " %.7g", c->r[x]);
    }
    pos += snprintf(state_msg + pos, sizeof(state_msg) - pos, "\r\n");
    write(c->fd, state_msg, pos);

    printf("Sending state");
    for (size_t x = 0; x <= k_value; x++) {
        printf(" %.7g", c->r[x]);
    }
    printf(" to %s\n", c->player_id);
}

static void send_bad_put_schedule(int idx, client_t *clients, const char *point_str, const char *value_str) {
    client_t *c = &clients[idx];
    c->penalty += PUNISHMENT_BAD_PUT;
    printf("%s BAD_PUT %s %s\n", c->player_id, point_str, value_str);

    // Store them in the fixed buffers.
    strncpy(c->pending_bad_point, point_str, sizeof(c->pending_bad_point)-1);
    c->pending_bad_point[sizeof(c->pending_bad_point)-1] = '\0';
    strncpy(c->pending_bad_value, value_str, sizeof(c->pending_bad_value)-1);
    c->pending_bad_value[sizeof(c->pending_bad_value)-1] = '\0';

    // Schedule it for now + TIMEOUT_BAD_PUT seconds.
    time_t now = time(NULL);
    c->badput_time = now + TIMEOUT_BAD_PUT;
    c->waiting_badput = true;
}

static void send_penalty(int idx, client_t *clients, const char *point_str, const char *value_str) {
    client_t *c = &clients[idx];
    char penmsg[64];
    int  pos = snprintf(penmsg, sizeof(penmsg), "PENALTY %s %s\r\n", point_str, value_str);
    write(c->fd, penmsg, pos);
    c->penalty += PUNISHMENT_PENALTY;
    printf("%s PENALTY %s %s\n", c->player_id, point_str, value_str);
}

static void check_hello_timeouts(client_t *clients, struct pollfd *pollfds) {
    time_t now = time(NULL);
    for (int i = 1; i < CONNECTIONS; i++) {
        if (pollfds[i].fd != -1 && !clients[i].seen_hello) {
            if (now - clients[i].connect_time >= TIMEOUT_HELLO) {
                printf("Client [%s]:%u, UNKNOWN did not send HELLO in time, disconnecting\n",
                    clients[i].ipbuf, (unsigned)clients[i].portnum);
                close_client(i, clients, pollfds);
            }
        }
    }
}

static void send_scoring(client_t *clients, struct pollfd *pollfds) {
    // Collect active clients.
    int cnt = 0;
    client_t *list[CONNECTIONS];
    for (int i = 1; i < CONNECTIONS; i++) {
        if (pollfds[i].fd != -1) {
            list[cnt++] = &clients[i];
        }
    }
    if (cnt == 0) return;

    // Compute scores.
    double scores[cnt];
    for (int i = 0; i < cnt; i++) {
        scores[i] = compute_score(list[i]);
    }
    // Sort by player_id.
    client_t *sorted[cnt];
    memcpy(sorted, list, sizeof(list[0]) * cnt);
    qsort(sorted, cnt, sizeof(client_t *), cmp_clients);

    // Build SCORING message.
    char scoring_msg[BUFFER_SIZE];
    int  pos = snprintf(scoring_msg, sizeof(scoring_msg), "SCORING");
    for (int i = 0; i < cnt; i++) {
        double sc = 0;
        for (int j = 0; j < cnt; j++) {
            if (list[j] == sorted[i]) {
                sc = scores[j];
                break;
            }
        }
        pos += snprintf(scoring_msg + pos, sizeof(scoring_msg) - pos,
                        " %s %.7f", sorted[i]->player_id, sc);
    }
    pos += snprintf(scoring_msg + pos, sizeof(scoring_msg) - pos, "\r\n");

    // Send to all and close.
    printf("Game end, scoring:");
    for (int i = 0; i < cnt; i++) {
        double sc = 0;
        for (int j = 0; j < cnt; j++) {
            if (list[j] == sorted[i]) {
                sc = scores[j];
                break;
            }
        }
        printf(" %s %.7f", sorted[i]->player_id, sc);
    }
    printf("\n");

    for (int i = 0; i < cnt; i++) {
        write(sorted[i]->fd, scoring_msg, pos);
        for (int j = 1; j < CONNECTIONS; j++) {
            if (&clients[j] == sorted[i]) {
                close_client(j, clients, pollfds);
                break;
            }
        }
    }
}

static double compute_score(client_t *c) {
    double sumsq = 0.0;
    for (size_t x = 0; x <= k_value; x++) {
        double fx = eval_poly(c->coeffs, (int)n_value, (int)x);
        double diff = c->r[x] - fx;
        sumsq += diff * diff;
    }
    sumsq += c->penalty;
    return sumsq;
}

static int cmp_clients(const void *a, const void *b) {
    client_t *ca = *(client_t **)a;
    client_t *cb = *(client_t **)b;
    return strcmp(ca->player_id, cb->player_id);
}

static int count_lowercase(const char *s) {
    int cnt = 0;
    for (; *s; s++) if (*s >= 'a' && *s <= 'z') cnt++;
    return cnt;
}

static double eval_poly(double *coeffs, int N, int x) {
    double res = 0.0, xi = 1.0;
    for (int i = 0; i <= N; i++) {
        res += coeffs[i] * xi;
        xi *= (double)x;
    }
    return res;
}

static void process_delayed_responses(client_t *clients) {
    time_t now = time(NULL);

    for (int i = 1; i < CONNECTIONS; ++i) {
        client_t *c = &clients[i];
        if (c->fd == -1) continue;

        // BAD_PUT.
        if (c->waiting_badput && now >= c->badput_time) {
            char badmsg[64];
            int pos = snprintf(badmsg, sizeof(badmsg),
                "BAD_PUT %s %s\r\n", c->pending_bad_point, c->pending_bad_value);
            write(c->fd, badmsg, pos);
            c->waiting_badput = false;
        }

        // STATE.
        if (c->waiting_state && now >= c->state_time) {
            send_state(i, clients);
            c->waiting_state = false;
        }
    }
}

static void parse_options(int argc, char *argv[]) {
    const char *file_coeff_name = NULL;
    int opt;
    while ((opt = getopt(argc, argv, "p:k:n:m:f:")) != -1) {
        switch (opt) {
            case 'p':
                port = read_port(optarg);
                break;
            case 'k':
                k_value = read_size(optarg);
                if (k_value < 1 || k_value > K_MAX) usage(argv[0]);
                break;
            case 'n':
                n_value = read_size(optarg);
                if (n_value < 1 || n_value > N_MAX) usage(argv[0]);
                break;
            case 'm':
                m_value = read_size(optarg);
                if (m_value < 1 || m_value > M_MAX) usage(argv[0]);
                break;
            case 'f':
                file_coeff_name = optarg;
                break;
            default:
                usage(argv[0]);
        }
    }
    if (!file_coeff_name) usage(argv[0]);

    coef_fp = fopen(file_coeff_name, "r");
    if (!coef_fp) syserr("fopen");

    printf(
        "Program started with: port=%u, K=%zu, N=%zu, M=%zu\n",
        (unsigned)port, k_value, n_value, m_value
    );
}

int main(int argc, char *argv[]) {
    srand(time(NULL));
    install_signal_handler(SIGINT, catch_int, SA_RESTART);

    parse_options(argc, argv);

    int socket_fd = create_listening_socket();

    // Prepare poll descriptors.
    struct pollfd poll_descriptors[CONNECTIONS];
    client_t clients[CONNECTIONS];
    initialize_clients(clients, poll_descriptors);

    poll_descriptors[0].fd = socket_fd;
    poll_descriptors[0].events = POLLIN;
    for (int i = 1; i < CONNECTIONS; ++i) {
        poll_descriptors[i].fd = -1;
        poll_descriptors[i].events = POLLIN;
    }

    do {
        for (int i = 0; i < CONNECTIONS; ++i) {
            poll_descriptors[i].revents = 0;
        }

        if (finish && poll_descriptors[0].fd >= 0) {
            close(poll_descriptors[0].fd);
            poll_descriptors[0].fd = -1;
        }
        check_hello_timeouts(clients, poll_descriptors);
        process_delayed_responses(clients);

        // After processing delayed responses, check if game ended.
        if (total_puts >= m_value) {
            send_scoring(clients, poll_descriptors);
            total_puts = 0;
            sleep(1);
        }

        int poll_status = poll(poll_descriptors, CONNECTIONS, TIMEOUT_MSEC);
        if (poll_status < 0) {
            if (errno == EINTR) {
                printf("Interrupted system call\n");
            } else {
                syserr("poll");
            }
        }
        else if (poll_status > 0) {
            if (!finish && (poll_descriptors[0].revents & POLLIN)) {
                accept_new_client(socket_fd, clients, poll_descriptors);
            }
            for (int i = 1; i < CONNECTIONS; ++i) {
                if (poll_descriptors[i].fd != -1 &&
                    (poll_descriptors[i].revents & (POLLIN | POLLERR))) {
                    handle_client_data(i, clients, poll_descriptors);
                }
            }
        }
    } while (!finish || active_clients > 0);

    if (poll_descriptors[0].fd >= 0) close(poll_descriptors[0].fd);

    fclose(coef_fp);
    close(socket_fd);
    return 0;
}
