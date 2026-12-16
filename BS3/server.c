#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <signal.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

#define SOCKET_PATH "./BS3.sock"
#define BUFFER_SIZE 128
#define MAX_MESSAGE_SIZE 1024

static volatile sig_atomic_t running = 1;

// Stop the server when Ctrl+C is pressed.
static void handle_sigint(int signal_number)
{
    (void)signal_number;
    running = 0;
}

// Send the complete response, handling partial writes.
static int send_response(int response_fd, const char *response)
{
    size_t length = strlen(response);
    size_t sent = 0;

    while (sent < length) {
        ssize_t written = write(response_fd, response + sent,
                                length - sent);

        if (written == -1) {
            if (errno == EINTR && running)
                continue;

            if (errno != EINTR)
                perror("write");

            return EXIT_FAILURE;
        }

        sent += (size_t)written;
    }

    return EXIT_SUCCESS;
}

// Read the request, process it and send a response.
static int handle_request(int request_fd, int response_fd)
{
    char buffer[BUFFER_SIZE];
    char request[MAX_MESSAGE_SIZE + 1];
    size_t received = 0;
    bool too_long = false;
    ssize_t count;

    // Read the message in chunks until EOF.
    fputs("Received: ", stdout);

    while ((count = read(request_fd, buffer, sizeof(buffer))) > 0) {
        size_t chunk_size = (size_t)count;

        fwrite(buffer, 1, chunk_size, stdout);

        // Prevent buffer overflow.
        if (received + chunk_size > MAX_MESSAGE_SIZE) {
            too_long = true;
        }

        // Continue reading but stop storing oversized messages.
        if (too_long) {
            continue;
        }

        memcpy(request + received, buffer, chunk_size);
        received += chunk_size;
    }

    putchar('\n');

    if (count == -1) {
        if (errno != EINTR)
            perror("read");

        return EXIT_FAILURE;
    }

    // Add the null terminator.
    request[received] = '\0';

    // Prepare the response.
    char response[MAX_MESSAGE_SIZE + sizeof(" von Server")];

    if (too_long) {
        snprintf(response, sizeof(response),
                 "Message too long (max %d bytes).",
                 MAX_MESSAGE_SIZE);
    } else {
        snprintf(response, sizeof(response),
                 "%s von Server", request);
    }

    return send_response(response_fd, response);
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

            if (handle_request(client_fd, client_fd) == EXIT_SUCCESS) {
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

    puts("\nServer stopped.");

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

    // Register the Ctrl+C signal handler.
    struct sigaction action = {0};

    action.sa_handler = handle_sigint;
    sigemptyset(&action.sa_mask);
    action.sa_flags = 0;

    if (sigaction(SIGINT, &action, NULL) == -1) {
        perror("sigaction");
        return EXIT_FAILURE;
    }

    return run_socket_server();
}