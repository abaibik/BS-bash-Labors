#ifndef MQ_IPC_H
#define MQ_IPC_H

#include <errno.h>
#include <fcntl.h>
#include <mqueue.h>
#include <stdio.h>
#include <sys/stat.h>
#include "message.h"

#define MQ_REQUEST "/bs3_request"
#define MQ_RESPONSE "/bs3_response"

#define MQ_MAX_MESSAGES 10
#define MQ_PERMISSIONS 0600
#define MQ_PRIORITY 0

// Send a complete message through a POSIX message queue
static inline int mq_send_message(mqd_t queue, const Message *message)
{
    if (mq_send(queue, (const char *)message,
                sizeof(Message), MQ_PRIORITY) == -1) {
        perror("mq_send");
        return -1;
    }

    return 0;
}

// Receive and validate a complete message
static inline int mq_receive_message(mqd_t queue, Message *message)
{
    ssize_t bytes = mq_receive(queue, (char *)message,
                               sizeof(Message), NULL);

    if (bytes == -1) {
        if (errno != EINTR)
            perror("mq_receive");

        return -1;
    }

    if (bytes != (ssize_t)sizeof(Message) ||
        message->size > MAX_MESSAGE_SIZE) {
        fprintf(stderr, "Invalid message.\n");
        return -1;
    }

    message->content[message->size] = '\0';

    if (strlen(message->content) != message->size) {
        fprintf(stderr, "Invalid message content.\n");
        return -1;
    }

    return 0;
}

#endif