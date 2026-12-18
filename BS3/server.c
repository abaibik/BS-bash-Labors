#define _POSIX_C_SOURCE 200809L

#include <signal.h>
#include <stdlib.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/socket.h>
#include <sys/un.h>
#include "ipc.h"
#include "mq_ipc.h"

static volatile sig_atomic_t running = 1;

// Stop the server when Ctrl+C is pressed
static void handle_sigint(int signal_number)
{
    (void)signal_number;
    running = 0;
}

// Process the request and create a response message
static int prepare_response(const Message *request, Message *response)
{
    const char suffix[] = " von Server";

    if (request->type != MSG_TEXT)
        return create_message(response, MSG_ERROR, "Expected TEXT.");

    char text[MAX_MESSAGE_SIZE + sizeof(suffix)];

    snprintf(text, sizeof(text), "%s%s", request->content, suffix);

    if (create_message(response, MSG_TEXT, text) == -1)
        return create_message(response, MSG_ERROR, "Response too long.");

    return 0;
}

// Print the received message and prepare a response
static int process_request(const Message *request, Message *response)
{
    printf("Received: type=%s, content=%s, size=%u\n",
           message_type_to_string(request->type),
           request->content,
           (unsigned)request->size);

    return prepare_response(request, response);
}

// Read a request from a socket or FIFO
static int handle_request(int request_fd, Message *response)
{
    Message request;

    if (receive_message(request_fd, &request) == -1)
        return -1;

    return process_request(&request, response);
}

// Send the prepared response and report success
static void send_response(int response_fd, const Message *response)
{
    if (send_message(response_fd, response) == 0)
        puts("Response sent back to client.");
}

// Close the server socket and remove its filesystem entry
static int stop_socket_server(int server_fd)
{
    int status = EXIT_SUCCESS;

    if (close(server_fd) == -1) {
        perror("close");
        status = EXIT_FAILURE;
    }

    if (unlink(SOCKET_PATH) == -1) {
        perror("unlink");
        status = EXIT_FAILURE;
    }

    puts("\nServer stopped.");

    return status;
}

// Create, bind and initialize the server socket
static int start_socket_server(void)
{
    int server_fd = socket(AF_UNIX, SOCK_STREAM, 0);

    if (server_fd == -1) {
        perror("socket");
        return -1;
    }

    struct sockaddr_un address = {
        .sun_family = AF_UNIX,
        .sun_path = SOCKET_PATH,
    };

    if (bind(server_fd, (const struct sockaddr *)&address,
             sizeof(address)) == -1) {
        perror("bind");
        close(server_fd);
        return -1;
    }

    if (listen(server_fd, 5) == -1) {
        perror("listen");
        stop_socket_server(server_fd);
        return -1;
    }

    printf("Socket server listening on %s\n", SOCKET_PATH);
    puts("Server started. Press Ctrl+C to quit.");

    return server_fd;
}

// Accept and handle client connections
static int run_socket_server(void)
{
    int server_fd = start_socket_server();

    if (server_fd == -1)
        return EXIT_FAILURE;

    int status = EXIT_SUCCESS;

    while (running) {
        int client_fd = accept(server_fd, NULL, NULL);

        if (client_fd == -1) {
            if (errno == EINTR)
                continue;

            perror("accept");
            status = EXIT_FAILURE;
            break;
        }

        puts("Client connected.");

        Message response;

        if (running && handle_request(client_fd, &response) == 0)
            send_response(client_fd, &response);

        close(client_fd);
    }

    if (stop_socket_server(server_fd) == EXIT_FAILURE)
        return EXIT_FAILURE;

    return status;
}

// Remove both FIFO filesystem entries
static int stop_fifo_server(void)
{
    int status = EXIT_SUCCESS;

    if (unlink(FIFO_REQUEST_PATH) == -1 && errno != ENOENT) {
        perror("unlink");
        status = EXIT_FAILURE;
    }

    if (unlink(FIFO_RESPONSE_PATH) == -1 && errno != ENOENT) {
        perror("unlink");
        status = EXIT_FAILURE;
    }

    puts("\nServer stopped.");

    return status;
}

// Create both named pipes
static int start_fifo_server(void)
{
    if (mkfifo(FIFO_REQUEST_PATH, 0666) == -1) {
        perror("mkfifo");
        return -1;
    }

    if (mkfifo(FIFO_RESPONSE_PATH, 0666) == -1) {
        perror("mkfifo");
        unlink(FIFO_REQUEST_PATH);
        return -1;
    }

    printf("FIFO server listening on %s (request) and %s (response)\n",
           FIFO_REQUEST_PATH, FIFO_RESPONSE_PATH);

    puts("Server started. Press Ctrl+C to quit.");

    return 0;
}

// Handle one FIFO exchange at a time
static int run_fifo_server(void)
{
    if (start_fifo_server() == -1)
        return EXIT_FAILURE;

    int status = EXIT_SUCCESS;

    while (running) {
        // Phase 1: receive the request
        int request_fd = open(FIFO_REQUEST_PATH, O_RDONLY);

        if (request_fd == -1) {
            if (errno == EINTR)
                continue;

            perror("open");
            status = EXIT_FAILURE;
            break;
        }

        puts("Client connected.");

        Message response;
        int result = handle_request(request_fd, &response);

        close(request_fd);

        if (!running)
            break;

        if (result == -1)
            continue;

        // Phase 2: send the response
        int response_fd = open(FIFO_RESPONSE_PATH, O_WRONLY);

        if (response_fd == -1) {
            if (errno == EINTR)
                continue;

            perror("open");
            status = EXIT_FAILURE;
            break;
        }

        send_response(response_fd, &response);

        close(response_fd);
    }

    if (stop_fifo_server() == EXIT_FAILURE)
        return EXIT_FAILURE;

    return status;
}

// Close and remove both message queues
static int stop_mq_server(mqd_t request_queue, mqd_t response_queue)
{
    int status = EXIT_SUCCESS;

    if (mq_close(request_queue) == -1) {
        perror("mq_close request");
        status = EXIT_FAILURE;
    }

    if (mq_close(response_queue) == -1) {
        perror("mq_close response");
        status = EXIT_FAILURE;
    }

    if (mq_unlink(MQ_REQUEST) == -1) {
        perror("mq_unlink request");
        status = EXIT_FAILURE;
    }

    if (mq_unlink(MQ_RESPONSE) == -1) {
        perror("mq_unlink response");
        status = EXIT_FAILURE;
    }

    puts("\nServer stopped.");

    return status;
}

// Create the request and response message queues
static int start_mq_server(mqd_t *request_queue, mqd_t *response_queue)
{
    struct mq_attr attr = {
        .mq_maxmsg = MQ_MAX_MESSAGES,
        .mq_msgsize = sizeof(Message)
    };

    // Server reads requests from this queue
    *request_queue = mq_open(MQ_REQUEST,
                             O_CREAT | O_EXCL | O_RDONLY,
                             MQ_PERMISSIONS, &attr);

    if (*request_queue == (mqd_t)-1) {
        perror("mq_open request");
        return -1;
    }

    // Server writes responses to this queue
    *response_queue = mq_open(MQ_RESPONSE,
                              O_CREAT | O_EXCL | O_WRONLY,
                              MQ_PERMISSIONS, &attr);

    if (*response_queue == (mqd_t)-1) {
        perror("mq_open response");
        mq_close(*request_queue);
        mq_unlink(MQ_REQUEST);
        return -1;
    }

    printf("Message Queue server listening on %s and %s\n",
           MQ_REQUEST, MQ_RESPONSE);

    puts("Server started. Press Ctrl+C to quit.");

    return 0;
}

// Receive requests and send responses via POSIX Message Queues
static int run_mq_server(void)
{
    mqd_t request_queue;
    mqd_t response_queue;

    if (start_mq_server(&request_queue, &response_queue) == -1)
        return EXIT_FAILURE;

    int status = EXIT_SUCCESS;

    while (running) {
        Message request = {0};
        Message response = {0};

        // Wait for a request
        if (mq_receive_message(request_queue, &request) == -1) {
            if (!running)
                break;

            status = EXIT_FAILURE;
            break;
        }

        // Process the received message
        if (process_request(&request, &response) == -1)
            continue;

        // Send the response
        if (mq_send_message(response_queue, &response) == -1) {
            if (!running)
                break;

            status = EXIT_FAILURE;
            break;
        }

        puts("Response sent back to client.");
    }

    if (stop_mq_server(request_queue, response_queue) == EXIT_FAILURE)
        return EXIT_FAILURE;

    return status;
}

int main(int argc, char *argv[])
{
    // Check command-line arguments
    if (argc != 3 || strcmp(argv[1], "-t") != 0 ||
        (strcmp(argv[2], "socket") != 0 &&
         strcmp(argv[2], "fifo") != 0 &&
         strcmp(argv[2], "mq") != 0)) {
        fprintf(stderr, "Usage: %s -t socket|fifo|mq\n", argv[0]);
        return EXIT_FAILURE;
    }

    // Prevent termination on a broken connection
    if (signal(SIGPIPE, SIG_IGN) == SIG_ERR) {
        perror("signal");
        return EXIT_FAILURE;
    }

    // Handle Ctrl+C to stop the server gracefully
    struct sigaction action = {0};

    action.sa_handler = handle_sigint;
    sigemptyset(&action.sa_mask);

    if (sigaction(SIGINT, &action, NULL) == -1) {
        perror("sigaction");
        return EXIT_FAILURE;
    }

    if (strcmp(argv[2], "socket") == 0)
        return run_socket_server();

    if (strcmp(argv[2], "fifo") == 0)
        return run_fifo_server();

    return run_mq_server();
}