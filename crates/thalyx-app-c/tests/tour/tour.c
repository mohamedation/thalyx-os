/* The tour: a list, chips, commands, a dialog, jobs and a timer. The
 * same page in Rust (../languages.rs), C++ and Python; the test runs each
 * with one script and wants the same last frame from all four. */
#include "thalyx_app.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { RENAME = 1, NIGHT = 2, ASK = 7 };

typedef struct {
    thalyx_list *list;
    bool night, ticked;
    int count;
    char name[256];
    char line[256];
    char tool[256];
    uint64_t tool_job;
} tour;

static thalyx_str s(const char *z) { return (thalyx_str){z, strlen(z)}; }

static void copy(char *dst, thalyx_str src) {
    size_t n = src.len < 255 ? src.len : 255;
    memcpy(dst, src.ptr, n);
    dst[n] = 0;
}

static void destroy(void *u) {
    tour *t = u;
    thalyx_list_free(t->list);
    free(t);
}

static void title(void *u, thalyx_text *out) {
    (void)u;
    thalyx_text_set(out, THALYX_LIT("Tour"));
}

static void bars(void *u, thalyx_bars *b) {
    (void)u;
    thalyx_bars_chip(b, 5, THALYX_LIT("plus"), THALYX_LIT("More"), 0);
}

static void commands(void *u, thalyx_commands *c) {
    tour *t = u;
    thalyx_commands_action(c, RENAME, THALYX_LIT("Rename"));
    thalyx_commands_keys(c, THALYX_LIT("r"));
    thalyx_commands_toggle(c, NIGHT, THALYX_LIT("Night"), t->night);
    thalyx_commands_keys(c, THALYX_LIT("n"));
}

static void start(void *u, thalyx_cx *cx) {
    tour *t = u;
    thalyx_str argv[] = {THALYX_LIT("echo"), THALYX_LIT("from a job")};
    thalyx_cx_spawn(cx, argv, 2);
    thalyx_str scan[] = {THALYX_LIT("nmap"), THALYX_LIT("-sn"), THALYX_LIT("10.0.0.0/24")};
    t->tool_job = thalyx_cx_net_tool(cx, scan, 3);
    thalyx_cx_after(cx, 100);
}

static void ask(tour *t, thalyx_cx *cx) {
    thalyx_dialog d = {.size = sizeof d,
                      .kind = THALYX_DIALOG_TEXT,
                      .title = THALYX_LIT("Rename"),
                      .placeholder = THALYX_LIT("name"),
                      .value = s(t->name),
                      .yes = THALYX_LIT("rename")};
    thalyx_cx_ask(cx, ASK, &d);
}

static void key(void *u, thalyx_cx *cx, const thalyx_key *k) {
    tour *t = u;
    if (k->kind == THALYX_KEY_SOFT && k->code == 5) {
        t->count++;
        return;
    }
    thalyx_action a;
    if (!thalyx_list_key(t->list, k, &a)) return;
    if (a.kind == THALYX_ACTION_OPEN && a.index == 1) ask(t, cx);
    if (a.index == 0) t->night = !t->night;
}

static void command(void *u, thalyx_cx *cx, uint32_t id, const thalyx_step *step) {
    tour *t = u;
    (void)step;
    if (id == RENAME) ask(t, cx);
    if (id == NIGHT) t->night = !t->night;
}

static void answer(void *u, thalyx_cx *cx, uint32_t id, uint32_t kind, const thalyx_str *text) {
    tour *t = u;
    (void)cx;
    if (id == ASK && kind == THALYX_ANSWER_YES) copy(t->name, *text);
}

static void timer(void *u, thalyx_cx *cx, uint64_t id) {
    tour *t = u;
    (void)cx;
    (void)id;
    t->ticked = true;
}

static void job(void *u, thalyx_cx *cx, uint64_t id, const thalyx_job_event *e) {
    tour *t = u;
    (void)cx;
    if (e->kind == THALYX_JOB_LINE) copy(id == t->tool_job ? t->tool : t->line, e->line);
}

static thalyx_row row(uint32_t kind, const char *label) {
    thalyx_row r = {.size = sizeof r, .kind = kind, .label = s(label)};
    return r;
}

static void draw(void *u, thalyx_ui *ui) {
    tour *t = u;
    char count[16];
    snprintf(count, sizeof count, "%d", t->count);
    thalyx_row rows[5];
    rows[0] = row(THALYX_ROW_TOGGLE, "Night");
    rows[0].flags = t->night ? THALYX_ROW_ON : 0;
    rows[0].icon = THALYX_LIT("sun");
    rows[1] = row(THALYX_ROW_LINK, "Rename");
    rows[1].value = s(t->name);
    rows[2] = row(THALYX_ROW_INFO, "Count");
    rows[2].value = s(count);
    rows[3] = row(THALYX_ROW_INFO, t->line);
    rows[3].value = s(t->tool);
    rows[4] = row(THALYX_ROW_TEXT, t->ticked ? "Ticked" : "Waiting");
    thalyx_ui_list(ui, t->list, rows, 5);
}

static const thalyx_page_vtable vt = {
    .size = sizeof vt,
    .destroy = destroy,
    .title = title,
    .draw = draw,
    .bars = bars,
    .commands = commands,
    .start = start,
    .key = key,
    .command = command,
    .answer = answer,
    .timer = timer,
    .job = job,
};

int main(int argc, char **argv) {
    tour *t = calloc(1, sizeof *t);
    t->list = thalyx_list_new(false);
    strcpy(t->name, "Ann");
    return thalyx_run_args(&vt, t, argc, argv);
}
