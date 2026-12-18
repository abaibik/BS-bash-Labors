#define _POSIX_C_SOURCE 200809L

#include <fcntl.h>
#include <signal.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <time.h>
#include "ipc.h"
#include "mq_ipc.h"

// Calculate and print the round-trip time in nanoseconds
static void print_elapsed_time(struct timespec start, struct timespec end)
{
    long long elapsed =
        (end.tv_sec - start.tv_sec) * 1000000000LL
        + (end.tv_nsec - start.tv_nsec);

    printf("Round-trip time: %lld ns\n", elapsed);
}

// Print message details
static void print_message(const char *label, const Message *message)
{
    printf("%s: type=%s, content=%s, size=%u\n",
           label,
           message_type_to_string(message->type),
           message->content,
           (unsigned)message->size);
}

// Print the request, response and measured time
static int process_response(const Message *request,
                            const Message *response,
                            struct timespec start,
                            struct timespec end)
{
    print_message("Message sent", request);
    print_message("Server response", response);

    print_elapsed_time(start, end);

    return response->type == MSG_TEXT
        ? EXIT_SUCCESS
        : EXIT_FAILURE;
}

// Connect to the server and exchange one message
static int run_socket_client(const Message *request)
{
    int client_fd = socket(AF_UNIX, SOCK_STREAM, 0);

    if (client_fd == -1) {
        perror("socket");
        return EXIT_FAILURE;
    }

    struct sockaddr_un address = {
        .sun_family = AF_UNIX,
        .sun_path = SOCKET_PATH,
    };

    int status = EXIT_FAILURE;
    Message response;
    struct timespec start, end;

    if (connect(client_fd, (const struct sockaddr *)&address,
                sizeof(address)) == -1) {
        perror("connect");
    } else {
        puts("Connected to server.");

        // Start time measurement
        if (clock_gettime(CLOCK_MONOTONIC, &start) == -1) {
            perror("clock_gettime");
            close(client_fd);
            return EXIT_FAILURE;
        }

        if (send_message(client_fd, request) == 0 &&
            receive_message(client_fd, &response) == 0) {

            // Stop time measurement
            if (clock_gettime(CLOCK_MONOTONIC, &end) == -1) {
                perror("clock_gettime");
                close(client_fd);
                return EXIT_FAILURE;
            }

            status = process_response(request, &response, start, end);
        }
    }

    close(client_fd);

    return status;
}

// Exchange a message using two named pipes
static int run_fifo_client(const Message *request)
{
    int request_fd = open(FIFO_REQUEST_PATH, O_WRONLY);

    if (request_fd == -1) {
        perror("open");
        return EXIT_FAILURE;
    }

    puts("Connected to server.");

    struct timespec start, end;
    Message response;

    // Start time measurement
    if (clock_gettime(CLOCK_MONOTONIC, &start) == -1) {
        perror("clock_gettime");
        close(request_fd);
        return EXIT_FAILURE;
    }

    // Phase 1: send the request
    int result = send_message(request_fd, request);

    close(request_fd);

    if (result == -1)
        return EXIT_FAILURE;

    // Phase 2: receive the response
    int response_fd = open(FIFO_RESPONSE_PATH, O_RDONLY);

    if (response_fd == -1) {
        perror("open");
        return EXIT_FAILURE;
    }

    int status = EXIT_FAILURE;

    if (receive_message(response_fd, &response) == 0) {

        // Stop time measurement
        if (clock_gettime(CLOCK_MONOTONIC, &end) == -1) {
            perror("clock_gettime");
            close(response_fd);
            return EXIT_FAILURE;
        }

        status = process_response(request, &response, start, end);
    }

    close(response_fd);

    return status;
}

// Exchange a message using POSIX message queues
static int run_mq_client(const Message *request)
{
    // Open the request queue for writing
    mqd_t request_queue = mq_open(MQ_REQUEST, O_WRONLY);

    if (request_queue == (mqd_t)-1) {
        perror("mq_open request");
        return EXIT_FAILURE;
    }

    // Open the response queue for reading
    mqd_t response_queue = mq_open(MQ_RESPONSE, O_RDONLY);

    if (response_queue == (mqd_t)-1) {
        perror("mq_open response");
        mq_close(request_queue);
        return EXIT_FAILURE;
    }

    puts("Connected to message queues.");

    int status = EXIT_FAILURE;
    Message response = {0};
    struct timespec start, end;

    // Start time measurement
    if (clock_gettime(CLOCK_MONOTONIC, &start) == -1) {
        perror("clock_gettime");
    } else if (mq_send_message(request_queue, request) == 0 &&
               mq_receive_message(response_queue, &response) == 0) {

        // Stop time measurement
        if (clock_gettime(CLOCK_MONOTONIC, &end) == -1) {
            perror("clock_gettime");
        } else {
            status = process_response(request, &response, start, end);
        }
    }

    // Close both message queues
    if (mq_close(request_queue) == -1) {
        perror("mq_close request");
        status = EXIT_FAILURE;
    }

    if (mq_close(response_queue) == -1) {
        perror("mq_close response");
        status = EXIT_FAILURE;
    }

    return status;
}

int main(int argc, char *argv[])
{
    // Check command-line arguments
    if (argc != 5 || strcmp(argv[1], "-t") != 0 ||
        (strcmp(argv[2], "socket") != 0 &&
         strcmp(argv[2], "fifo") != 0 &&
         strcmp(argv[2], "mq") != 0) ||
        strcmp(argv[3], "-m") != 0) {
        fprintf(stderr,
                "Usage: %s -t socket|fifo|mq -m \"message\"\n",
                argv[0]);
        return EXIT_FAILURE;
    }

    // Create the request message
    Message request = {0};

    if (create_message(&request, MSG_TEXT, argv[4]) == -1) {
        fprintf(stderr, "Message too long (max %d bytes).\n",
                MAX_MESSAGE_SIZE);
        return EXIT_FAILURE;
    }

    // Prevent termination on a broken connection
    if (signal(SIGPIPE, SIG_IGN) == SIG_ERR) {
        perror("signal");
        return EXIT_FAILURE;
    }

    if (strcmp(argv[2], "socket") == 0)
        return run_socket_client(&request);

    if (strcmp(argv[2], "fifo") == 0)
        return run_fifo_client(&request);

    return run_mq_client(&request);
}