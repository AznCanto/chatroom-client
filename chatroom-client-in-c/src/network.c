
#define _POSIX_C_SOURCE 200809L

#include "network.h"
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/socket.h>
#include <netdb.h>

static int server_socket = -1;
static pthread_t receive_thread;
static MessageCallback message_callback = NULL;
static void *callback_data = NULL;
static pthread_mutex_t send_lock = PTHREAD_MUTEX_INITIALIZER;

typedef struct {
    char *message;
} IncomingMessage;

// Runs on the GTK main thread
static gboolean deliver_message(gpointer data) {
    IncomingMessage *incoming = data;

    if (message_callback != NULL) {
        message_callback(incoming->message, callback_data);
    }

    g_free(incoming->message);
    g_free(incoming);

    return G_SOURCE_REMOVE;
}

// Receive messages without blocking the GUI
static void *receive_messages(void *arg) {
    (void)arg;

    char buffer[4096];
    char line[8192];
    size_t used = 0;

    while (1) {
        ssize_t count = recv(
            server_socket, buffer, sizeof(buffer), 0
        );

        if (count <= 0) {
            break;
        }

        for (ssize_t i = 0; i < count; i++) {
            if (buffer[i] == '\n') {
                line[used] = '\0';

                if (used > 0 && line[used - 1] == '\r') {
                    line[used - 1] = '\0';
                }

                IncomingMessage *incoming = g_new0(
                    IncomingMessage, 1
                );

                incoming->message = g_strdup(line);

                g_main_context_invoke(
                    NULL, deliver_message, incoming
                );

                used = 0;
            } else if (used < sizeof(line) - 1) {
                line[used++] = buffer[i];
            } else {
                used = 0;
            }
        }
    }

    IncomingMessage *incoming = g_new0(
        IncomingMessage, 1
    );
    incoming->message = g_strdup("Disconnected from server.");

    g_main_context_invoke(NULL, deliver_message, incoming);

    return NULL;
}

int network_connect(
    const char *host,
    int port,
    MessageCallback callback,
    void *data
) {
    struct addrinfo hints = {0};
    struct addrinfo *result = NULL;

    char port_string[16];
    snprintf(port_string, sizeof(port_string), "%d", port);

    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;

    if (getaddrinfo(host, port_string, &hints, &result) != 0) {
        return -1;
    }

    int sock = -1;

    for (struct addrinfo *p = result; p != NULL; p = p->ai_next) {
        sock = socket(p->ai_family, p->ai_socktype, p->ai_protocol);

        if (sock < 0) {
            continue;
        }

        if (connect(sock, p->ai_addr, p->ai_addrlen) == 0) {
            break;
        }

        close(sock);
        sock = -1;
    }

    freeaddrinfo(result);

    if (sock < 0) {
        return -1;
    }

    server_socket = sock;
    message_callback = callback;
    callback_data = data;

    if (pthread_create(
        &receive_thread, NULL, receive_messages, NULL
    ) != 0) {
        close(server_socket);
        server_socket = -1;
        return -1;
    }

    pthread_detach(receive_thread);
    return 0;
}

int network_send(const char *command) {
    pthread_mutex_lock(&send_lock);

    if (server_socket < 0) {
        pthread_mutex_unlock(&send_lock);
        return -1;
    }

    // Every command ends with CRLF
    char *message = g_strdup_printf("%s\r\n", command);
    size_t length = strlen(message);
    size_t sent = 0;

    while (sent < length) {
        ssize_t count = send(
            server_socket,
            message + sent,
            length - sent,
            0
        );

        if (count <= 0) {
            g_free(message);
            pthread_mutex_unlock(&send_lock);
            return -1;
        }

        sent += (size_t)count;
    }

    g_free(message);
    pthread_mutex_unlock(&send_lock);

    return 0;
}

void network_disconnect(void) {
    pthread_mutex_lock(&send_lock);

    if (server_socket >= 0) {
        shutdown(server_socket, SHUT_RDWR);
        // The receive thread owns the socket until it exits.
    }

    pthread_mutex_unlock(&send_lock);
}
