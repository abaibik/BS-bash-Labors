#define _POSIX_C_SOURCE 200809L

#include <signal.h>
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

// Receive the request, process it and send a response.
static int handle_request(int request_fd, int response_fd)
{
    char request[MAX_MESSAGE_SIZE + 1];
    char response[MAX_MESSAGE_SIZE + sizeof(" von Server")];

    enum receive_status status =
        receive_message(request_fd, request, sizeof(request));

    if (status == RECEIVE_ERROR)
        return EXIT_FAILURE;

    if (status == RECEIVE_TOO_LONG) {
        snprintf(response, sizeof(response),
                 "Message too long (max %d bytes).",
                 MAX_MESSAGE_SIZE);
    } else {
        printf("Received: %s\n", request);
        snprintf(response, sizeof(response), "%s von Server", request);
    }

    return send_message(response_fd, response);
}

// Create a Unix domain socket and serve clients sequentially.
static int run_socket_server(void)
{
    int server_fd = socket(AF_UNIX, SOCK_STREAM, 0);

    if (server_fd == -1) {
        perror("socket");
        return EXIT_FAILURE;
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
        return EXIT_FAILURE;
    }

    int status = EXIT_SUCCESS;

    if (listen(server_fd, 5) == -1) {
        perror("listen");
        status = EXIT_FAILURE;
    } else {
        printf("Socket server listening on %s\n", SOCKET_PATH);
        puts("Server started. Press Ctrl+C to quit.");

        // Wait for new clients until SIGINT is received.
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

            // A socket uses the same descriptor in both directions.
            if (running &&
                handle_request(client_fd, client_fd) == EXIT_SUCCESS) {
                puts("Response sent back to client.");
            }

            close(client_fd);
        }
    }

    // Release server resources.
    close(server_fd);

    if (unlink(SOCKET_PATH) == -1) {
        perror("unlink");
        return EXIT_FAILURE;
    }

    puts("Server stopped.");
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

    // Prevent termination if a client disconnects unexpectedly.
    if (signal(SIGPIPE, SIG_IGN) == SIG_ERR) {
        perror("signal");
        return EXIT_FAILURE;
    }

    // Allow Ctrl+C to interrupt accept() and read().
    struct sigaction action = {0};

    action.sa_handler = handle_sigint;
    sigemptyset(&action.sa_mask);

    if (sigaction(SIGINT, &action, NULL) == -1) {
        perror("sigaction");
        return EXIT_FAILURE;
    }

    return run_socket_server();
}