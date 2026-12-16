#include <signal.h>
#include <sys/socket.h>
#include <sys/un.h>
#include "ipc.h"

// Send the request and receive the server response.
static int exchange_message(int client_fd, const char *message)
{
    char response[MAX_MESSAGE_SIZE + sizeof(" von Server")];

    if (send_message(client_fd, message) == EXIT_FAILURE)
        return EXIT_FAILURE;

    // End the request while keeping the socket open for reading.
    if (shutdown(client_fd, SHUT_WR) == -1) {
        perror("shutdown");
        return EXIT_FAILURE;
    }

    enum receive_status status =
        receive_message(client_fd, response, sizeof(response));

    if (status == RECEIVE_ERROR)
        return EXIT_FAILURE;

    if (status == RECEIVE_TOO_LONG) {
        fprintf(stderr, "Server response too long.\n");
        return EXIT_FAILURE;
    }

    if (response[0] == '\0') {
        fprintf(stderr, "Server closed the connection without a response.\n");
        return EXIT_FAILURE;
    }

    printf("Server response: %s\n", response);

    return EXIT_SUCCESS;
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

    // Prevent termination if the server disconnects unexpectedly.
    if (signal(SIGPIPE, SIG_IGN) == SIG_ERR) {
        perror("signal");
        return EXIT_FAILURE;
    }

    return run_socket_client(argv[4]);
}