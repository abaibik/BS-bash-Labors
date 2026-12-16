#ifndef MESSAGE_H
#define MESSAGE_H

#include <stdint.h>
#include <string.h>

#define MAX_MESSAGE_SIZE 1024

// Supported message types.
typedef enum {
    MSG_TEXT = 1,
    MSG_ERROR = 2
} MessageType;

// Common message envelope for all IPC mechanisms.
typedef struct {
    uint32_t type;
    uint32_t size;
    char content[MAX_MESSAGE_SIZE + 1];
} Message;

// Initialize a message and calculate its content size.
static inline int create_message(Message *message,
                                 MessageType type,
                                 const char *content)
{
    size_t length = strlen(content);

    if (length > MAX_MESSAGE_SIZE)
        return -1;

    message->type = type;
    message->size = (uint32_t)length;

    memcpy(message->content, content, length + 1);

    return 0;
}

// Convert a message type to a readable string.
static inline const char *message_type_to_string(uint32_t type)
{
    switch (type) {
        case MSG_TEXT:
            return "TEXT";

        case MSG_ERROR:
            return "ERROR";

        default:
            return "UNKNOWN";
    }
}

#endif