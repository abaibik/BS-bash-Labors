#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

static int send_request(int request_fd, const char *message)
{
    size_t length = strlen(message);
    size_t sent = 0;

    while (sent < length) {
        ssize_t written = write(request_fd, message + sent, length - sent);
        if (written == -1) {
            perror("write");
            return EXIT_FAILURE;
        }
        sent += (size_t)written;
    }

    return EXIT_SUCCESS;
}

static int receive_response(int response_fd)
{
    char buffer[128];
    ssize_t count;

    fputs("Server response: ", stdout);
    while ((count = read(response_fd, buffer, sizeof(buffer))) > 0) {
        fwrite(buffer, 1, (size_t)count, stdout);
    }
    putchar('\n');

    if (count == -1) {
        perror("read");
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}

static int run_socket_client(const char *message)
{
    int client_fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (client_fd == -1) {
        perror("socket");
        return EXIT_FAILURE;
    }

    struct sockaddr_un address = {
        .sun_family = AF_UNIX,
        .sun_path = "./BS3.sock",
    };

    if (connect(client_fd, (const struct sockaddr *)&address,
                sizeof(address)) == -1) {
        perror("connect");
        close(client_fd);
        return EXIT_FAILURE;
    }

    puts("Connected to server.");

    if (send_request(client_fd, message) == EXIT_FAILURE) {
        close(client_fd);
        return EXIT_FAILURE;
    }

    if (shutdown(client_fd, SHUT_WR) == -1) {
        perror("shutdown");
        close(client_fd);
        return EXIT_FAILURE;
    }

    int status = receive_response(client_fd);
    close(client_fd);
    return status;
}

int main(int argc, char *argv[])
{
    if (argc != 5 || strcmp(argv[1], "-t") != 0 ||
        strcmp(argv[2], "socket") != 0 || strcmp(argv[3], "-m") != 0) {
        fprintf(stderr, "Usage: %s -t socket -m \"message\"\n", argv[0]);
        return EXIT_FAILURE;
    }

    return run_socket_client(argv[4]);
}