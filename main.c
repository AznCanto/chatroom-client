
#include <gtk/gtk.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <arpa/inet.h>

GtkWidget *chat_view;
GtkWidget *message_entry;

int server_socket;

// Add text to chat window
void add_message(const char *message) {
    GtkTextBuffer *buffer =
        gtk_text_view_get_buffer(GTK_TEXT_VIEW(chat_view));

    GtkTextIter end;
    gtk_text_buffer_get_end_iter(buffer, &end);

    gtk_text_buffer_insert(buffer, &end, message, -1);
    gtk_text_buffer_insert(buffer, &end, "\n", -1);
}

// Send message to server
void send_message(GtkWidget *widget, gpointer data) {
    (void)widget;
    (void)data;

    const char *text =
        gtk_editable_get_text(GTK_EDITABLE(message_entry));

    if (strlen(text) == 0) {
        return;
    }

    char command[1200];
    snprintf(command, sizeof(command), "PUBLIC %s\r\n", text);

    send(server_socket, command, strlen(command), 0);

    gtk_editable_set_text(GTK_EDITABLE(message_entry), "");
}

// Receive messages from server
gboolean receive_messages(gpointer data) {
    (void)data;

    char buffer[2048];

    ssize_t count = recv(
        server_socket,
        buffer,
        sizeof(buffer) - 1,
        MSG_DONTWAIT
    );

    if (count > 0) {
        buffer[count] = '\0';
        add_message(buffer);
    }

    return G_SOURCE_CONTINUE;
}

// Create GUI
void activate(GtkApplication *app, gpointer data) {
    (void)data;

    GtkWidget *window =
        gtk_application_window_new(app);

    gtk_window_set_title(
        GTK_WINDOW(window), "Chatroom Client"
    );

    gtk_window_set_default_size(
        GTK_WINDOW(window), 500, 400
    );

    GtkWidget *box =
        gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);

    gtk_widget_set_margin_top(box, 10);
    gtk_widget_set_margin_bottom(box, 10);
    gtk_widget_set_margin_start(box, 10);
    gtk_widget_set_margin_end(box, 10);

    // Chat history
    chat_view = gtk_text_view_new();

    gtk_text_view_set_editable(
        GTK_TEXT_VIEW(chat_view), FALSE
    );

    gtk_text_view_set_cursor_visible(
        GTK_TEXT_VIEW(chat_view), FALSE
    );

    GtkWidget *scroll = gtk_scrolled_window_new();

    gtk_scrolled_window_set_child(
        GTK_SCROLLED_WINDOW(scroll), chat_view
    );

    gtk_widget_set_vexpand(scroll, TRUE);

    // Message input
    GtkWidget *input_box =
        gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 5);

    message_entry = gtk_entry_new();

    gtk_widget_set_hexpand(message_entry, TRUE);

    GtkWidget *send_button =
        gtk_button_new_with_label("Send");

    g_signal_connect(
        send_button,
        "clicked",
        G_CALLBACK(send_message),
        NULL
    );

    g_signal_connect(
        message_entry,
        "activate",
        G_CALLBACK(send_message),
        NULL
    );

    gtk_box_append(GTK_BOX(input_box), message_entry);
    gtk_box_append(GTK_BOX(input_box), send_button);

    gtk_box_append(GTK_BOX(box), scroll);
    gtk_box_append(GTK_BOX(box), input_box);

    gtk_window_set_child(GTK_WINDOW(window), box);

    gtk_window_present(GTK_WINDOW(window));

    // Check for incoming messages every 100 ms
    g_timeout_add(100, receive_messages, NULL);
}


int main(int argc, char *argv[]) {
    char username[17];

    printf("Enter username: ");
    fflush(stdout);

    if (fgets(username, sizeof(username), stdin) == NULL) {
        return 1;
    }

    username[strcspn(username, "\n")] = '\0';

    if (strlen(username) == 0) {
        printf("Username cannot be empty.\n");
        return 1;
    }

    server_socket = socket(AF_INET, SOCK_STREAM, 0);

    struct sockaddr_in server = {0};

    server.sin_family = AF_INET;
    server.sin_port = htons(3500);

    inet_pton(
        AF_INET, "127.0.0.1", &server.sin_addr
    );

    if (connect(
        server_socket,
        (struct sockaddr *)&server,
        sizeof(server)
    ) < 0) {
        perror("Connection failed");
        close(server_socket);
        return 1;
    }

    // Join chatroom using entered username
    char join[32];
    snprintf(join, sizeof(join), "JOIN %s\r\n", username);

    send(server_socket, join, strlen(join), 0);

    GtkApplication *app = gtk_application_new(
        "com.example.chatroom",
        G_APPLICATION_DEFAULT_FLAGS
    );

    g_signal_connect(
        app, "activate", G_CALLBACK(activate), NULL
    );

    int status = g_application_run(
        G_APPLICATION(app), argc, argv
    );

    g_object_unref(app);
    close(server_socket);

    return status;
}

