#ifndef IPC_H
#define IPC_H

#include <errno.h>
#include <stdio.h>
#include <unistd.h>
#include "message.h"

#define SOCKET_PATH "./BS3.sock"

// Write all bytes, handling partial writes.
static inline int write_all(int fd, const void *data, size_t length)
{
    const unsigned char *p = data;

    while (length > 0) {
        ssize_t n = write(fd, p, length);

        if (n < 0) {
            perror("write");
            return -1;
        }

        if (n == 0) {
            fprintf(stderr, "No data written.\n");
            return -1;
        }

        p += n;
        length -= (size_t)n;
    }

    return 0;
}

// Read exactly the requested number of bytes.
static inline int read_exact(int fd, void *data, size_t length)
{
    unsigned char *p = data;

    while (length > 0) {
        ssize_t n = read(fd, p, length);

        if (n < 0) {
            if (errno != EINTR)
                perror("read");

            return -1;
        }

        if (n == 0) {
            fprintf(stderr, "Incomplete message.\n");
            return -1;
        }

        p += n;
        length -= (size_t)n;
    }

    return 0;
}

// Send the message header followed by its content.
// Both processes use the same host byte order.
static inline int send_message(int fd, const Message *message)
{
    uint32_t header[2] = {message->type, message->size};

    if (message->size > MAX_MESSAGE_SIZE)
        return -1;

    if (write_all(fd, header, sizeof(header)) == -1)
        return -1;

    return write_all(fd, message->content, message->size);
}

// Receive the message header and validate its size.
static inline int receive_message(int fd, Message *message)
{
    uint32_t header[2];

    if (read_exact(fd, header, sizeof(header)) == -1)
        return -1;

    if (header[1] > MAX_MESSAGE_SIZE) {
        fprintf(stderr, "Invalid message size.\n");
        return -1;
    }

    message->type = header[0];
    message->size = header[1];

    // Read the message content.
    if (read_exact(fd, message->content, message->size) == -1)
        return -1;

    message->content[message->size] = '\0';

    // Validate the received text.
    if (strlen(message->content) != message->size) {
        fprintf(stderr, "Invalid text message.\n");
        return -1;
    }

    return 0;
}

#endif