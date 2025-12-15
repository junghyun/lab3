// gui/09_gtk_calc.c
#include <gtk/gtk.h>
#include <stdlib.h>

typedef struct {
    GtkWidget* a_entry;
    GtkWidget* b_entry;
    GtkWidget* result_label;
    char op;
} App;

static void do_calc(App* app) {
    const char* a_str = gtk_entry_get_text(GTK_ENTRY(app->a_entry));
    const char* b_str = gtk_entry_get_text(GTK_ENTRY(app->b_entry));
    double a = atof(a_str);
    double b = atof(b_str);
    double r = 0.0;

    switch (app->op) {
        case '+': r = a + b; break;
        case '-': r = a - b; break;
        case '*': r = a * b; break;
        case '/': r = (b == 0.0) ? 0.0 : (a / b); break;
    }

    char out[128];
    if (app->op == '/' && b == 0.0) snprintf(out, sizeof(out), "Error: divide by zero");
    else snprintf(out, sizeof(out), "Result: %.6g", r);

    gtk_label_set_text(GTK_LABEL(app->result_label), out);
}

static void on_op_clicked(GtkButton* btn, gpointer user_data) {
    App* app = (App*)user_data;
    const char* t = gtk_button_get_label(btn);
    app->op = t[0];
    do_calc(app);
}

static void activate(GtkApplication* gapp, gpointer user_data) {
    (void)user_data;

    App* app = g_malloc0(sizeof(App));
    app->op = '+';

    GtkWidget* win = gtk_application_window_new(gapp);
    gtk_window_set_title(GTK_WINDOW(win), "GTK Calculator");
    gtk_window_set_default_size(GTK_WINDOW(win), 320, 160);

    GtkWidget* grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(grid), 8);
    gtk_grid_set_column_spacing(GTK_GRID(grid), 8);
    gtk_container_set_border_width(GTK_CONTAINER(grid), 12);

    GtkWidget* a_lbl = gtk_label_new("A:");
    GtkWidget* b_lbl = gtk_label_new("B:");
    app->a_entry = gtk_entry_new();
    app->b_entry = gtk_entry_new();
    gtk_entry_set_text(GTK_ENTRY(app->a_entry), "0");
    gtk_entry_set_text(GTK_ENTRY(app->b_entry), "0");

    GtkWidget* plus = gtk_button_new_with_label("+");
    GtkWidget* minus = gtk_button_new_with_label("-");
    GtkWidget* mul = gtk_button_new_with_label("*");
    GtkWidget* div = gtk_button_new_with_label("/");

    g_signal_connect(plus,  "clicked", G_CALLBACK(on_op_clicked), app);
    g_signal_connect(minus, "clicked", G_CALLBACK(on_op_clicked), app);
    g_signal_connect(mul,   "clicked", G_CALLBACK(on_op_clicked), app);
    g_signal_connect(div,   "clicked", G_CALLBACK(on_op_clicked), app);

    app->result_label = gtk_label_new("Result: 0");

    // layout
    gtk_grid_attach(GTK_GRID(grid), a_lbl, 0,0,1,1);
    gtk_grid_attach(GTK_GRID(grid), app->a_entry, 1,0,3,1);

    gtk_grid_attach(GTK_GRID(grid), b_lbl, 0,1,1,1);
    gtk_grid_attach(GTK_GRID(grid), app->b_entry, 1,1,3,1);

    gtk_grid_attach(GTK_GRID(grid), plus,  0,2,1,1);
    gtk_grid_attach(GTK_GRID(grid), minus, 1,2,1,1);
    gtk_grid_attach(GTK_GRID(grid), mul,   2,2,1,1);
    gtk_grid_attach(GTK_GRID(grid), div,   3,2,1,1);

    gtk_grid_attach(GTK_GRID(grid), app->result_label, 0,3,4,1);

    gtk_container_add(GTK_CONTAINER(win), grid);
    gtk_widget_show_all(win);
}

int main(int argc, char** argv) {
    GtkApplication* app = gtk_application_new("org.gtk.calc", G_APPLICATION_FLAGS_NONE);
    g_signal_connect(app, "activate", G_CALLBACK(activate), NULL);
    int status = g_application_run(G_APPLICATION(app), argc, argv);
    g_object_unref(app);
    return status;
}

