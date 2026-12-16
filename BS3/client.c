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

// Send the complete message, handling partial writes.
static int send_request(int request_fd, const char *message)
{
    size_t length = strlen(message);
    size_t sent = 0;

    while (sent < length) {
        ssize_t written = write(request_fd, message + sent,
                                length - sent);

        if (written == -1) {
            perror("write");
            return EXIT_FAILURE;
        }

        sent += (size_t)written;
    }

    return EXIT_SUCCESS;
}

// Read the response until the server closes its end of the connection.
static int receive_response(int response_fd)
{
    char buffer[BUFFER_SIZE];
    bool received = false;
    ssize_t count;

    while ((count = read(response_fd, buffer, sizeof(buffer))) > 0) {
        if (!received) {
            fputs("Server response: ", stdout);
            received = true;
        }

        fwrite(buffer, 1, (size_t)count, stdout);
    }

    if (received) {
        putchar('\n');
    }

    if (count == -1) {
        perror("read");
        return EXIT_FAILURE;
    }

    if (!received) {
        fprintf(stderr, "Server closed the connection without a response.\n");
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}

// Finish writing the request before waiting for the response.
static int exchange_message(int client_fd, const char *message)
{
    if (send_request(client_fd, message) == EXIT_FAILURE) {
        return EXIT_FAILURE;
    }

    if (shutdown(client_fd, SHUT_WR) == -1) {
        perror("shutdown");
        return EXIT_FAILURE;
    }

    return receive_response(client_fd);
}

// Connect to the server and exchange one message.
static int run_socket_client(const char *message)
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

    if (connect(client_fd, (const struct sockaddr *)&address,
                sizeof(address)) == -1) {
        perror("connect");
    } else {
        puts("Connected to server.");
        status = exchange_message(client_fd, message);
    }

    close(client_fd);
    return status;
}

int main(int argc, char *argv[])
{
    // Check command-line arguments.
    if (argc != 5 || strcmp(argv[1], "-t") != 0 ||
        strcmp(argv[2], "socket") != 0 || strcmp(argv[3], "-m") != 0) {
        fprintf(stderr, "Usage: %s -t socket -m \"message\"\n", argv[0]);
        return EXIT_FAILURE;
    }

    // Let write() report a broken connection as an error.
    if (signal(SIGPIPE, SIG_IGN) == SIG_ERR) {
        perror("signal");
        return EXIT_FAILURE;
    }

    return run_socket_client(argv[4]);
}