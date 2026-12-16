#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

static int handle_request(int request_fd, int response_fd)
{
    char buffer[128];
    char request[1025];
    size_t received = 0;
    int too_long = 0;
    ssize_t count;

    fputs("Received: ", stdout);
    while ((count = read(request_fd, buffer, sizeof(buffer))) > 0) {
        size_t chunk_size = (size_t)count;
        fwrite(buffer, 1, chunk_size, stdout);

        if (chunk_size > sizeof(request) - 1 - received) {
            too_long = 1;
        }
        if (!too_long) {
            memcpy(request + received, buffer, chunk_size);
            received += chunk_size;
        }
    }
    putchar('\n');
    request[received] = '\0';

    if (count == -1) {
        perror("read");
        return EXIT_FAILURE;
    }

    char response[sizeof(request) + sizeof(" von Server") - 1];

    if (too_long) {
        snprintf(response, sizeof(response),
                 "Message too long (max 1024 bytes).");
    } else {
        snprintf(response, sizeof(response), "%s von Server", request);
    }

    size_t length = strlen(response);
    size_t sent = 0;

    while (sent < length) {
        ssize_t written = write(response_fd, response + sent,
                                length - sent);
        if (written == -1) {
            perror("write");
            return EXIT_FAILURE;
        }
        sent += (size_t)written;
    }

    return EXIT_SUCCESS;
}

static int run_socket_server(void)
{
    int server_fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (server_fd == -1) {
        perror("socket");
        return EXIT_FAILURE;
    }

    struct sockaddr_un address = {
        .sun_family = AF_UNIX,
        .sun_path = "./BS3.sock",
    };

    if (bind(server_fd, (const struct sockaddr *)&address,
             sizeof(address)) == -1) {
        perror("bind");
        close(server_fd);
        return EXIT_FAILURE;
    }

    int status = EXIT_FAILURE;

    if (listen(server_fd, 1) == -1) {
        perror("listen");
    } else {
        puts("Waiting for a client...");

        int client_fd = accept(server_fd, NULL, NULL);
        if (client_fd == -1) {
            perror("accept");
        } else {
            puts("Client connected.");
            status = handle_request(client_fd, client_fd);
            close(client_fd);
        }
    }

    close(server_fd);

    if (unlink(address.sun_path) == -1) {
        perror("unlink");
        return EXIT_FAILURE;
    }

    return status;
}

int main(int argc, char *argv[])
{
    if (argc != 3 || strcmp(argv[1], "-t") != 0 ||
        strcmp(argv[2], "socket") != 0) {
        fprintf(stderr, "Usage: %s -t socket\n", argv[0]);
        return EXIT_FAILURE;
    }

    return run_socket_server();
}