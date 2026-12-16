#include <signal.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <sys/un.h>
#include "ipc.h"

// Send the request and receive the server response.
static int exchange_message(int fd, const Message *request)
{
    Message response;

    if (send_message(fd, request) == -1)
        return EXIT_FAILURE;

    printf("Message sent: type=%s, content=%s, size=%u\n",
           message_type_to_string(request->type),
           request->content,
           (unsigned)request->size);

    if (receive_message(fd, &response) == -1)
        return EXIT_FAILURE;

    printf("Server response: type=%s, content=%s, size=%u\n",
           message_type_to_string(response.type),
           response.content,
           (unsigned)response.size);

    return response.type == MSG_TEXT ? EXIT_SUCCESS : EXIT_FAILURE;
}

// Connect to the server and exchange one message.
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

    if (connect(client_fd, (const struct sockaddr *)&address,
                sizeof(address)) == -1) {
        perror("connect");
    } else {
        puts("Connected to server.");
        status = exchange_message(client_fd, request);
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

    // Create the request message.
    Message request;

    if (create_message(&request, MSG_TEXT, argv[4]) == -1) {
        fprintf(stderr, "Message too long (max %d bytes).\n",
                MAX_MESSAGE_SIZE);
        return EXIT_FAILURE;
    }

    // Prevent termination on a broken connection.
    if (signal(SIGPIPE, SIG_IGN) == SIG_ERR) {
        perror("signal");
        return EXIT_FAILURE;
    }

    return run_socket_client(&request);
}