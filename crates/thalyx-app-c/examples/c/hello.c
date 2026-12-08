/* The smallest app: a title, two lines of text, Esc held to leave. The
 * same page as the Rust Hello in docs/sdk.md.
 *
 *   cc hello.c -I../../include -L<lib dir> -lthalyx_app -o hello
 *   printf 'down esc\nwait 800\nup esc\n' | ./hello --sim frames
 */
#include "thalyx_app.h"

static void title(void *user, thalyx_text *out) {
    (void)user;
    thalyx_text_set(out, THALYX_LIT("Hello"));
}

static void draw(void *user, thalyx_ui *ui) {
    (void)user;
    thalyx_ui_heading(ui, THALYX_LIT("Hello, CardputerZero"));
    thalyx_ui_text(ui, THALYX_LIT("This page has the OS bars. Hold Esc to leave."));
}

static const thalyx_page_vtable hello = {
    .size = sizeof(thalyx_page_vtable),
    .title = title,
    .draw = draw,
};

int main(int argc, char **argv) {
    return thalyx_run_args(&hello, NULL, argc, argv);
}
