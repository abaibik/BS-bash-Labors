#ifndef IPC_H
#define IPC_H

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define SOCKET_PATH "./BS3.sock"
#define BUFFER_SIZE 128
#define MAX_MESSAGE_SIZE 1024

// Possible results of receiving a message.
enum receive_status {
    RECEIVE_OK,
    RECEIVE_ERROR,
    RECEIVE_TOO_LONG
};

// Send the complete message, handling partial writes.
static inline int send_message(int fd, const char *message)
{
    size_t length = strlen(message);
    size_t sent = 0;

    while (sent < length) {
        ssize_t written = write(fd, message + sent, length - sent);

        if (written == -1) {
            if (errno == EINTR)
                continue;

            perror("write");
            return EXIT_FAILURE;
        }

        sent += (size_t)written;
    }

    return EXIT_SUCCESS;
}

// Read a complete message and store it as a C string.
// The destination must have space for at least one byte.
static inline enum receive_status receive_message(
    int fd, char *message, size_t capacity)
{
    char buffer[BUFFER_SIZE];
    size_t received = 0;
    enum receive_status status = RECEIVE_OK;
    ssize_t count;

    while ((count = read(fd, buffer, sizeof(buffer))) > 0) {
        size_t chunk_size = (size_t)count;

        if (chunk_size > capacity - 1 - received) {
            status = RECEIVE_TOO_LONG;
        }

        if (status == RECEIVE_TOO_LONG)
            continue;

        memcpy(message + received, buffer, chunk_size);
        received += chunk_size;
    }

    message[received] = '\0';

    if (count == -1) {
        if (errno != EINTR)
            perror("read");

        return RECEIVE_ERROR;
    }

    return status;
}

#endif