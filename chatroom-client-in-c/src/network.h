
#ifndef NETWORK_H
#define NETWORK_H

#include <glib.h>

typedef void (*MessageCallback)(const char *message, void *data);

int network_connect(
    const char *host,
    int port,
    MessageCallback callback,
    void *data
);

int network_send(const char *command);
void network_disconnect(void);

#endif
