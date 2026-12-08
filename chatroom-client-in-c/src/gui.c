
#include <gtk/gtk.h>
#include "gui.h"
#include "network.h"

static GtkWidget *messages;
static GtkWidget *message_entry;

static GtkWidget *window;
static GtkWidget *login_page;
static GtkWidget *chat_page;

static GtkWidget *host_entry;
static GtkWidget *port_entry;
static GtkWidget *username_entry;

static GtkWidget *members_list;

static char current_username[17];
static char selected_recipient[17];

// Add a message to the chat area
static void add_message(
    const char *username,
    const char *text
) {
    GtkWidget *row = gtk_box_new(
        GTK_ORIENTATION_VERTICAL, 4
    );

    GtkWidget *name = gtk_label_new(username);
    gtk_widget_set_halign(name, GTK_ALIGN_START);
    gtk_widget_add_css_class(name, "username");

    GtkWidget *body = gtk_label_new(text);
    gtk_label_set_wrap(GTK_LABEL(body), TRUE);
    gtk_widget_set_halign(body, GTK_ALIGN_START);
    gtk_label_set_xalign(GTK_LABEL(body), 0);

    gtk_box_append(GTK_BOX(row), name);
    gtk_box_append(GTK_BOX(row), body);
    gtk_box_append(GTK_BOX(messages), row);
}

static void on_server_message(
    const char *message,
    void *data
) {
    (void)data;

    if (g_str_has_prefix(message, "PUBLIC ")) {
        const char *content = message + 7;
        const char *space = strchr(content, ' ');

        if (space != NULL) {
            char *username = g_strndup(
                content, space - content
            );

            add_message(username, space + 1);
            g_free(username);
        }
    }
    else if (g_str_has_prefix(message, "PRIVATE ")) {
        add_message("Private Message", message + 8);
    }
    else if (g_str_has_prefix(message, "JOINED ")) {
        add_message("System", message + 7);
    }
    else {
        add_message("Server", message);
    }
}

// Send button handler

static void send_message(
    GtkWidget *widget,
    gpointer data
) {
    (void)widget;
    (void)data;

    const char *text = gtk_editable_get_text(
        GTK_EDITABLE(message_entry)
    );

    if (text[0] == '\0') {
        return;
    }

    // Send a public message to the Rust server
    char *command = g_strdup_printf("PUBLIC %s", text);

    if (network_send(command) != 0) {
        add_message("System", "Could not send message.");
    }

    g_free(command);

    gtk_editable_set_text(
        GTK_EDITABLE(message_entry), ""
    );
}


// Create a member label
static void add_member(
    GtkWidget *container,
    const char *username
) {
    GtkWidget *label = gtk_label_new(username);

    gtk_widget_set_halign(
        label, GTK_ALIGN_START
    );

    gtk_widget_add_css_class(label, "member");

    gtk_box_append(
        GTK_BOX(container), label
    );
}

// Create application window
void create_window(
    GtkApplication *app,
    gpointer data
) {
    GtkWidget *window = gtk_application_window_new(app);

    gtk_window_set_title(
        GTK_WINDOW(window),
        "Chatroom Client"
    );

    gtk_window_set_default_size(
        GTK_WINDOW(window), 950, 600
    );

    // Load CSS
    GtkCssProvider *provider = gtk_css_provider_new();

    gtk_css_provider_load_from_path(
        provider, "style.css"
    );

    gtk_style_context_add_provider_for_display(
        gdk_display_get_default(),
        GTK_STYLE_PROVIDER(provider),
        GTK_STYLE_PROVIDER_PRIORITY_APPLICATION
    );

    g_object_unref(provider);

    // Main vertical layout
    GtkWidget *main_box = gtk_box_new(
        GTK_ORIENTATION_VERTICAL, 12
    );

    gtk_widget_set_margin_top(main_box, 20);
    gtk_widget_set_margin_bottom(main_box, 20);
    gtk_widget_set_margin_start(main_box, 20);
    gtk_widget_set_margin_end(main_box, 20);

    // Header
    GtkWidget *header = gtk_box_new(
        GTK_ORIENTATION_HORIZONTAL, 12
    );

    gtk_widget_add_css_class(header, "panel");

    GtkWidget *channel = gtk_label_new("# general");

    gtk_widget_add_css_class(
        channel, "channel-title"
    );

    GtkWidget *status = gtk_label_new(
        "● Interface preview"
    );

    gtk_widget_set_hexpand(channel, TRUE);
    gtk_widget_set_halign(channel, GTK_ALIGN_START);

    gtk_box_append(GTK_BOX(header), channel);
    gtk_box_append(GTK_BOX(header), status);

    // Content layout
    GtkWidget *content = gtk_box_new(
        GTK_ORIENTATION_HORIZONTAL, 12
    );

    gtk_widget_set_vexpand(content, TRUE);

    // Chat panel
    GtkWidget *chat_panel = gtk_box_new(
        GTK_ORIENTATION_VERTICAL, 12
    );

    gtk_widget_add_css_class(chat_panel, "panel");
    gtk_widget_set_hexpand(chat_panel, TRUE);

    // Scrollable messages
    GtkWidget *scroll = gtk_scrolled_window_new();

    gtk_widget_set_vexpand(scroll, TRUE);
    gtk_scrolled_window_set_policy(
        GTK_SCROLLED_WINDOW(scroll),
        GTK_POLICY_NEVER,
        GTK_POLICY_AUTOMATIC
    );

    messages = gtk_box_new(
        GTK_ORIENTATION_VERTICAL, 16
    );

    gtk_scrolled_window_set_child(
        GTK_SCROLLED_WINDOW(scroll),
        messages
    );

    gtk_box_append(GTK_BOX(chat_panel), scroll);

    // Input area
    GtkWidget *input_box = gtk_box_new(
        GTK_ORIENTATION_HORIZONTAL, 8
    );

    message_entry = gtk_entry_new();

    gtk_entry_set_placeholder_text(
        GTK_ENTRY(message_entry),
        "Message #general"
    );

    gtk_widget_set_hexpand(message_entry, TRUE);

    GtkWidget *send_button = gtk_button_new_with_label(
        "Send"
    );

    gtk_widget_add_css_class(
        send_button, "send-button"
    );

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
    gtk_box_append(GTK_BOX(chat_panel), input_box);

    // Members panel
    GtkWidget *members_panel = gtk_box_new(
        GTK_ORIENTATION_VERTICAL, 18
    );

    gtk_widget_set_size_request(
        members_panel, 230, -1
    );

    gtk_widget_add_css_class(
        members_panel, "panel"
    );

    GtkWidget *members_title = gtk_label_new(
        "MEMBERS — 3"
    );

    gtk_widget_set_halign(
        members_title, GTK_ALIGN_START
    );

    gtk_box_append(
        GTK_BOX(members_panel), members_title
    );

    add_member(members_panel, "● Richard");
    add_member(members_panel, "● Alex");
    add_member(members_panel, "● Mary");

    // Add panels
    gtk_box_append(GTK_BOX(content), chat_panel);
    gtk_box_append(GTK_BOX(content), members_panel);

    gtk_box_append(GTK_BOX(main_box), header);
    gtk_box_append(GTK_BOX(main_box), content);

    gtk_window_set_child(
        GTK_WINDOW(window), main_box
    );

    // Sample messages
    add_message(
        "Alex",
        "Hey Richard! How's the chatroom project going?"
    );

    add_message(
        "Richard",
        "Pretty good! Just finished the Rust server."
    );

    if (network_connect(
        "127.0.0.1",
        3500,
        on_server_message,
        NULL
    ) == 0) {
        network_send("JOIN Richard");
    } else {
        add_message("System", "Could not connect to server.");
    }

    gtk_window_present(GTK_WINDOW(window));
}


static GtkWidget *create_login_page(void) {
    GtkWidget *box = gtk_box_new(
        GTK_ORIENTATION_VERTICAL, 12
    );

    gtk_widget_set_halign(box, GTK_ALIGN_CENTER);
    gtk_widget_set_valign(box, GTK_ALIGN_CENTER);

    gtk_widget_set_size_request(box, 320, -1);

    GtkWidget *title = gtk_label_new(
        "Welcome to Chatroom"
    );

    gtk_widget_add_css_class(title, "channel-title");

    host_entry = gtk_entry_new();
    gtk_editable_set_text(
        GTK_EDITABLE(host_entry), "127.0.0.1"
    );

    port_entry = gtk_entry_new();
    gtk_editable_set_text(
        GTK_EDITABLE(port_entry), "3500"
    );

    username_entry = gtk_entry_new();
    gtk_entry_set_placeholder_text(
        GTK_ENTRY(username_entry), "Username"
    );

    GtkWidget *connect_button =
        gtk_button_new_with_label("Connect");

    gtk_widget_add_css_class(
        connect_button, "send-button"
    );

    gtk_box_append(GTK_BOX(box), title);
    gtk_box_append(GTK_BOX(box), host_entry);
    gtk_box_append(GTK_BOX(box), port_entry);
    gtk_box_append(GTK_BOX(box), username_entry);
    gtk_box_append(GTK_BOX(box), connect_button);

    return box;
}


static void connect_to_server(
    GtkButton *button,
    gpointer data
) {
    (void)button;
    (void)data;

    const char *host = gtk_editable_get_text(
        GTK_EDITABLE(host_entry)
    );

    const char *port_text = gtk_editable_get_text(
        GTK_EDITABLE(port_entry)
    );

    const char *username = gtk_editable_get_text(
        GTK_EDITABLE(username_entry)
    );

    int port = atoi(port_text);

    if (port < 1 || port > 65535) {
        return;
    }

    // Username must be 1-16 alphanumeric characters
    size_t length = strlen(username);

    if (length == 0 || length > 16) {
        return;
    }

    for (size_t i = 0; i < length; i++) {
        if (!g_ascii_isalnum(username[i])) {
            return;
        }
    }

    if (network_connect(
        host, port, on_server_message, NULL
    ) != 0) {
        return;
    }

    g_strlcpy(
        current_username,
        username,
        sizeof(current_username)
    );

    char *command = g_strdup_printf(
        "JOIN %s", current_username
    );

    network_send(command);
    g_free(command);

    // Switch to chat after JOIN succeeds (status 100).
    // Do not switch here: TCP connection alone
    // does not mean the server accepted the username.
}
