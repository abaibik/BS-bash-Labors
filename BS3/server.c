#define _POSIX_C_SOURCE 200809L

#include <signal.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <sys/un.h>
#include "ipc.h"

static volatile sig_atomic_t running = 1;

// Stop the server when Ctrl+C is pressed.
static void handle_sigint(int signal_number)
{
    (void)signal_number;
    running = 0;
}

// Process the request and create a response message.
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

// Receive, process and answer a request.
static int handle_request(int request_fd, int response_fd)
{
    Message request;
    Message response;

    if (receive_message(request_fd, &request) == -1)
        return -1;

    printf("Received: type=%s, content=%s, size=%u\n",
           message_type_to_string(request.type),
           request.content,
           (unsigned)request.size);

    if (prepare_response(&request, &response) == -1)
        return -1;

    return send_message(response_fd, &response);
}

// Close the server socket and remove its filesystem entry.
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

    puts("Server stopped.");

    return status;
}

// Create, bind and initialize the server socket.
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

    // Bind the socket to a local filesystem path.
    if (bind(server_fd, (const struct sockaddr *)&address,
             sizeof(address)) == -1) {
        perror("bind");
        close(server_fd);
        return -1;
    }

    // Enable incoming connections.
    if (listen(server_fd, 5) == -1) {
        perror("listen");
        stop_socket_server(server_fd);
        return -1;
    }

    printf("Socket server listening on %s\n", SOCKET_PATH);
    puts("Server started. Press Ctrl+C to quit.");

    return server_fd;
}

// Accept and handle client connections.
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

        // A socket supports communication in both directions.
        if (running && handle_request(client_fd, client_fd) == 0)
            puts("Response sent back to client.");

        close(client_fd);
    }

    if (stop_socket_server(server_fd) == EXIT_FAILURE)
        return EXIT_FAILURE;

    return status;
}

int main(int argc, char *argv[])
{
    // Check command-line arguments.
    if (argc != 3 || strcmp(argv[1], "-t") != 0 ||
        strcmp(argv[2], "socket") != 0) {
        fprintf(stderr, "Usage: %s -t socket\n", argv[0]);
        return EXIT_FAILURE;
    }

    // Prevent termination on a broken connection.
    if (signal(SIGPIPE, SIG_IGN) == SIG_ERR) {
        perror("signal");
        return EXIT_FAILURE;
    }

    // Register the Ctrl+C signal handler.
    struct sigaction action = {0};

    action.sa_handler = handle_sigint;
    sigemptyset(&action.sa_mask);

    if (sigaction(SIGINT, &action, NULL) == -1) {
        perror("sigaction");
        return EXIT_FAILURE;
    }

    return run_socket_server();
}