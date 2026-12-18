#ifndef IPC_H
#define IPC_H

#include <errno.h>
#include <stdio.h>
#include <unistd.h>
#include "message.h"

#define SOCKET_PATH "./BS3.sock"
#define FIFO_REQUEST_PATH "./BS3_request.fifo"
#define FIFO_RESPONSE_PATH "./BS3_response.fifo"

// Write all bytes, handling partial writes.
static int write_all(int fd, const void *data, size_t length)
{
    const char *p = data;

    while (length > 0) {
        ssize_t bytes_written = write(fd, p, length);

        if (bytes_written < 0) {
            perror("write");
            return -1;
        }

        if (bytes_written == 0) {
            fprintf(stderr, "No data written.\n");
            return -1;
        }

        p += bytes_written;
        length -= (size_t)bytes_written;
    }

    return 0;
}

// Read exactly the requested number of bytes.
static int read_exact(int fd, void *data, size_t length)
{
    unsigned char *p = data;

    while (length > 0) {
        ssize_t bytes_read = read(fd, p, length);

        if (bytes_read < 0) {
            if (errno != EINTR)
                perror("read");

            return -1;
        }

        if (bytes_read == 0) {
            fprintf(stderr, "Incomplete message.\n");
            return -1;
        }

        p += bytes_read;
        length -= (size_t)bytes_read;
    }

    return 0;
}

// Send the message header followed by its content.
static int send_message(int fd, const Message *message)
{
    uint32_t header[2] = {message->type, message->size};

    if (message->size > MAX_MESSAGE_SIZE)
        return -1;

    int status = write_all(fd, header, sizeof(header));
    if (status == -1)
        return -1;

    status = write_all(fd, message->content, message->size);
    return status;
}

// Receive the message header and validate its size.
static int receive_message(int fd, Message *message)
{
    uint32_t header[2];

    int status = read_exact(fd, header, sizeof(header));
    if (status == -1)
        return -1;

    if (header[1] > MAX_MESSAGE_SIZE) {
        fprintf(stderr, "Invalid message size.\n");
        return -1;
    }

    message->type = header[0];
    message->size = header[1];

    // Read the message content.
    status = read_exact(fd, message->content, message->size);
    if (status == -1)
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