#define _POSIX_C_SOURCE 200809L

#include <fcntl.h>
#include <signal.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <sys/un.h>
#include "ipc.h"

static int send_request(int fd, const Message *request)
{
    if (send_message(fd, request) == -1)
        return EXIT_FAILURE;

    printf("Message sent: type=%s, content=%s, size=%u\n",
           message_type_to_string(request->type),
           request->content,
           (unsigned)request->size);

    return EXIT_SUCCESS;
}

static int receive_response(int fd)
{
    Message response;

    if (receive_message(fd, &response) == -1)
        return EXIT_FAILURE;

    printf("Server response: type=%s, content=%s, size=%u\n",
           message_type_to_string(response.type),
           response.content,
           (unsigned)response.size);

    return response.type == MSG_TEXT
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

    if (connect(client_fd, (const struct sockaddr *)&address,
                sizeof(address)) == -1) {
        perror("connect");
    } else {
        puts("Connected to server.");
        status = send_request(client_fd, request);

        if (status == EXIT_FAILURE) {
            close(client_fd);
            return status;
        }

        status = receive_response(client_fd);
    }

    close(client_fd);

    return status;
}

// Phase 1: send request and close request FIFO before opening response FIFO
static int run_fifo_client(const Message *request)
{
    int request_fd = open(FIFO_REQUEST_PATH, O_WRONLY);

    if (request_fd == -1) {
        perror("open");
        return EXIT_FAILURE;
    }

    puts("Connected to server.");

    if (send_message(request_fd, request) == -1) {
        close(request_fd);
        return EXIT_FAILURE;
    }

    close(request_fd);
    printf("Message sent: type=%s, content=%s, size=%u\n",
           message_type_to_string(request->type),
           request->content,
           (unsigned)request->size);

    // Phase 2: open response FIFO and read server response
    int response_fd = open(FIFO_RESPONSE_PATH, O_RDONLY);

    if (response_fd == -1) {
        perror("open");
        return EXIT_FAILURE;
    }

    Message response;
    int status = EXIT_FAILURE;

    if (receive_message(response_fd, &response) == 0) {
        printf("Server response: type=%s, content=%s, size=%u\n",
               message_type_to_string(response.type),
               response.content,
               (unsigned)response.size);
        status = response.type == MSG_TEXT ? EXIT_SUCCESS : EXIT_FAILURE;
    }

    close(response_fd);

    return status;
}

int main(int argc, char *argv[])
{
    // Check command-line arguments
    if (argc != 5 || strcmp(argv[1], "-t") != 0 ||
        (strcmp(argv[2], "socket") != 0 && strcmp(argv[2], "fifo") != 0) ||
        strcmp(argv[3], "-m") != 0) {
        fprintf(stderr, "Usage: %s -t <socket|fifo> -m \"message\"\n", argv[0]);
        return EXIT_FAILURE;
    }

    // Create the request message
    Message request;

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

    return run_fifo_client(&request);

}