/*
 * thalyx_app.h: SDK v1 for C, over libthalyx_app.
 *
 * The same SDK as the Rust crate thalyx-app: an app is a stack of pages,
 * each with its title, OS bars, chips, menu, keys and drawing. The library
 * runs the event loop, maps the keyboard, draws the bars, and sends only
 * the rows that changed to the panel. docs/sdk-c.md is the guide.
 *
 * The rules of the boundary:
 *
 * - Strings are UTF-8, a pointer and a length (thalyx_str), never NUL
 *   terminated. The library copies what it keeps. Bytes that are not UTF-8
 *   draw as U+FFFD.
 * - A string the library hands out stays valid until the hook it came in
 *   returns, or the next call on the same handle that hands one out.
 * - Handles given to a hook (thalyx_ui, thalyx_cx, thalyx_bars,
 *   thalyx_commands, thalyx_text) are valid only during that hook.
 * - A NULL hook does what the Rust SDK's default does.
 * - Structs the app fills start with `size`: set it to sizeof the struct.
 *   A later SDK v1 appends fields; the library reads only what `size`
 *   covers, so an app built against an older header keeps working.
 * - Enums are uint32_t. A value this header doesn't name may come from a
 *   later SDK v1: ignore it.
 * - Every call checks its pointers and lengths and does nothing on NULL.
 *   One the app owns and frees twice, or a length past its buffer, is the
 *   app's bug. A bug inside the library aborts the process: no panic or
 *   exception ever crosses into the app.
 * - One app per process, on the thread that called thalyx_run.
 *
 * SDK v1 only adds to this header: new calls, new hooks at the end of
 * thalyx_page_vtable, new fields at the end of the structs.
 */
#ifndef THALYX_APP_H
#define THALYX_APP_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define THALYX_SDK_MAJOR 1

/* ---- Basics ---------------------------------------------------------- */

typedef struct thalyx_str {
    const char *ptr;
    size_t len;
} thalyx_str;

/* A string literal: THALYX_LIT("Hello"). */
#define THALYX_LIT(s) ((thalyx_str){(s), sizeof(s) - 1})

typedef struct thalyx_rect {
    int32_t x, y, w, h;
} thalyx_rect;

/* RGB565, as the panel takes it. */
typedef uint16_t thalyx_color;

typedef struct thalyx_ui thalyx_ui;             /* drawing, during draw */
typedef struct thalyx_cx thalyx_cx;             /* the app, during an event */
typedef struct thalyx_text thalyx_text;         /* a string a hook returns */
typedef struct thalyx_bars thalyx_bars;         /* the bars a page asks for */
typedef struct thalyx_commands thalyx_commands; /* the page's commands */
typedef struct thalyx_list thalyx_list;         /* a list's selection */
typedef struct thalyx_grid thalyx_grid;         /* a grid's selection */
typedef struct thalyx_field thalyx_field;       /* a line of text */
typedef struct thalyx_scroll thalyx_scroll;     /* a long text's scroll */

/* Tones: what a toast, a tag or a status word says about itself. */
enum {
    THALYX_TONE_INFO = 0,
    THALYX_TONE_OK = 1,
    THALYX_TONE_WARNING = 2,
    THALYX_TONE_CRITICAL = 3,
};

/* ---- Keys ------------------------------------------------------------ */

enum {
    THALYX_KEY_NONE = 0,  /* a key this header doesn't name */
    THALYX_KEY_UP = 1,    /* Fn+F, or F when the page isn't typing */
    THALYX_KEY_DOWN = 2,  /* Fn+X, or X */
    THALYX_KEY_LEFT = 3,  /* Fn+Z, or Z */
    THALYX_KEY_RIGHT = 4, /* Fn+C, or C */
    THALYX_KEY_ENTER = 5,
    THALYX_KEY_BACK = 6, /* Esc, and 4 while not typing: goes to `back` */
    THALYX_KEY_TAB = 7,
    THALYX_KEY_BACKSPACE = 8,
    THALYX_KEY_DELETE = 9,
    THALYX_KEY_SOFT = 10,  /* code: the number key 5 to 7 under a chip */
    THALYX_KEY_CHAR = 11,  /* code: the Unicode scalar typed */
    THALYX_KEY_CTRL = 12,  /* code: the letter or digit with Ctrl */
    THALYX_KEY_ALT = 13,   /* code: the letter or digit with Alt */
    THALYX_KEY_OTHER = 14, /* code: the Linux input code */
};

typedef struct thalyx_key {
    uint32_t kind;
    uint32_t code;
} thalyx_key;

/* How a command was used. */
enum {
    THALYX_STEP_OTHER = 0,
    THALYX_STEP_RUN = 1,  /* Enter on its row, or its key */
    THALYX_STEP_PREV = 2, /* Left on its row, or a choice's first key */
    THALYX_STEP_NEXT = 3, /* Right, Enter on a choice, or its second key */
    THALYX_STEP_NTH = 4,  /* n: a key from a range such as 1-9, from 0 */
};

typedef struct thalyx_step {
    uint32_t kind;
    uint32_t n;
} thalyx_step;

/* ---- What hooks receive ---------------------------------------------- */

enum {
    THALYX_ANSWER_OTHER = 0,
    THALYX_ANSWER_YES = 1,  /* Enter, or the held chip: text is the field */
    THALYX_ANSWER_NO = 2,   /* Esc */
    THALYX_ANSWER_ALSO = 3, /* the held chip of a dialog's `also` */
};

enum {
    THALYX_JOB_OTHER = 0,
    THALYX_JOB_LINE = 1, /* line: one line of output, no newline */
    THALYX_JOB_DONE = 2, /* it ended: code if has_code, else a signal */
};

typedef struct thalyx_job_event {
    uint32_t kind;
    bool has_code;
    int32_t code;
    thalyx_str line;
} thalyx_job_event;

enum {
    THALYX_POINTER_OTHER = 0,
    THALYX_POINTER_PRESS = 1,
    THALYX_POINTER_RELEASE = 2,
    THALYX_POINTER_MOVE = 3,   /* a drag: the target is the press's */
    THALYX_POINTER_WHEEL = 4,  /* wheel: notches, positive is down */
    THALYX_POINTER_CANCEL = 5, /* the press ended with no release */
};

typedef struct thalyx_pointer {
    uint32_t kind;
    int32_t wheel;
    int32_t x, y;
    /* The page's own spot under it (thalyx_ui_hit), if has_raw. */
    bool has_raw;
    uint32_t raw;
    thalyx_rect rect;
    /* How far across its target, 0 to 1: a slider's value. */
    float fraction;
    int32_t from_x, from_y;
    bool touch;
} thalyx_pointer;

/* ---- A page ------------------------------------------------------------ */

/*
 * A page: hooks the library calls. `user` is the page's own pointer, given
 * to thalyx_run or thalyx_cx_push. The library owns it from then on and
 * calls `destroy` once when the page is gone. Copy the vtable or keep it:
 * the library copies it at once.
 *
 * Hooks that return a string fill `out` with thalyx_text_set.
 */
typedef struct thalyx_page_vtable {
    size_t size; /* sizeof(thalyx_page_vtable) */
    void (*destroy)(void *user);
    void (*title)(void *user, thalyx_text *out);
    void (*draw)(void *user, thalyx_ui *ui);
    /* The top bar: an icon by Lucide name, a context after the title, the
     * page's Help text, and one word on the right in a tone. */
    void (*icon)(void *user, thalyx_text *out);
    void (*context)(void *user, thalyx_text *out);
    void (*about)(void *user, thalyx_text *out);
    void (*status)(void *user, thalyx_text *out, uint32_t *tone);
    void (*bars)(void *user, thalyx_bars *bars);
    void (*commands)(void *user, thalyx_commands *commands);
    /* True while a text field has focus: letters and digits type. */
    bool (*typing)(void *user);
    void (*start)(void *user, thalyx_cx *cx);
    void (*stop)(void *user, thalyx_cx *cx);
    void (*covered)(void *user, thalyx_cx *cx);
    void (*uncovered)(void *user, thalyx_cx *cx);
    void (*front)(void *user, thalyx_cx *cx, bool front);
    void (*key)(void *user, thalyx_cx *cx, const thalyx_key *key);
    /* Esc or 4. Return false to stay. NULL: true. */
    bool (*back)(void *user, thalyx_cx *cx);
    void (*command)(void *user, thalyx_cx *cx, uint32_t id, const thalyx_step *step);
    void (*answer)(void *user, thalyx_cx *cx, uint32_t id, uint32_t answer, const thalyx_str *text);
    void (*timer)(void *user, thalyx_cx *cx, uint64_t timer);
    void (*job)(void *user, thalyx_cx *cx, uint64_t job, const thalyx_job_event *event);
    void (*ready)(void *user, thalyx_cx *cx, uint64_t watch);
    void (*opened)(void *user, thalyx_cx *cx, const thalyx_str *paths, size_t n);
    void (*network_changed)(void *user, thalyx_cx *cx);
    void (*low_memory)(void *user, thalyx_cx *cx, uint8_t level);
    void (*locked)(void *user, thalyx_cx *cx, bool locked);
    /* Return true to take the event, false to let the SDK act on it. */
    bool (*pointer)(void *user, thalyx_cx *cx, const thalyx_pointer *event);
} thalyx_page_vtable;

/* What thalyx_run returns besides the app's exit code (0, or 1 when it
 * could not start). `destroy` is not called on these: `user` is still the
 * caller's. */
enum {
    THALYX_ERR_MAJOR = -1, /* the library is another SDK major */
    THALYX_ERR_ARG = -2,   /* a NULL or short vtable */
    THALYX_ERR_BUSY = -3,  /* an app already runs in this process */
};

/* The SDK major the library is: 1 for SDK v1. */
uint32_t thalyx_sdk_major(void);

/*
 * Runs an app whose first page is `page`, until its last page closes or
 * it is told to quit. `argv` is as main gets it, the program's name first;
 * NULL takes the process's own. `--sim DIR` runs it on a PC: keys come
 * from stdin, one per line, and frames land in DIR as PNGs.
 */
int thalyx_run_v(uint32_t major, const thalyx_page_vtable *page, void *user, int argc,
                const char *const *argv);

#define thalyx_run(page, user) thalyx_run_v(THALYX_SDK_MAJOR, (page), (user), 0, NULL)
#define thalyx_run_args(page, user, argc, argv)                                                     \
    thalyx_run_v(THALYX_SDK_MAJOR, (page), (user), (argc), (const char *const *)(argv))

/* Ends the running app as SIGTERM would: every page stops, top first, and
 * thalyx_run returns. Safe from any hook, even draw. */
void thalyx_quit(void);

/* Fills a hook's out string. */
void thalyx_text_set(thalyx_text *out, thalyx_str s);

/* ---- Bars and chips ---------------------------------------------------- */

enum {
    THALYX_BARS_TOP = 0,      /* the default: the top bar and the action bar */
    THALYX_BARS_TOP_ONLY = 1, /* for a page that takes every key */
    THALYX_BARS_ACTIONS = 2,  /* the action bar alone */
    THALYX_BARS_NONE = 3,     /* the whole screen */
    THALYX_BARS_FULL = 4,     /* the whole screen, the menu chip in a corner */
};

enum {
    THALYX_CHIP_DANGER = 1u << 0,   /* takes something away */
    THALYX_CHIP_HOLD = 1u << 1,     /* runs once held 0.7 s: loss of data */
    THALYX_CHIP_ARMED = 1u << 2,    /* press again to do it */
    THALYX_CHIP_MAIN = 1u << 3,     /* the main action, not on Enter */
    THALYX_CHIP_ON = 1u << 4,       /* a toggle that is on */
    THALYX_CHIP_DISABLED = 1u << 5, /* faint, and its key does nothing */
    THALYX_CHIP_BUSY = 1u << 6,     /* working on it */
};

void thalyx_bars_set(thalyx_bars *b, uint32_t kind);
/* The action bar over the page, on a translucent strip. */
void thalyx_bars_over(thalyx_bars *b);
void thalyx_bars_no_menu(thalyx_bars *b);
/* A chip over key 4 to 7. Its key arrives as THALYX_KEY_SOFT. */
void thalyx_bars_chip(thalyx_bars *b, uint8_t key, thalyx_str icon, thalyx_str word, uint32_t flags);
/* A chip that runs command `id` instead. */
void thalyx_bars_chip_runs(thalyx_bars *b, uint8_t key, thalyx_str icon, thalyx_str word,
                          uint32_t id, uint32_t flags);
/* A key hint shown while the page types: ("Enter", "save"). */
void thalyx_bars_hint(thalyx_bars *b, thalyx_str key, thalyx_str label);

/* ---- Commands ---------------------------------------------------------- */

/*
 * A command is a menu row, its keys, a line in Help and maybe a chip. Add
 * one, then the calls after it shape that one. Key specs, groups, modes,
 * hints and chip words are kept for the life of the process, once each
 * distinct string: keep them to a fixed set.
 */
void thalyx_commands_group(thalyx_commands *c, thalyx_str name);
void thalyx_commands_action(thalyx_commands *c, uint32_t id, thalyx_str label);
void thalyx_commands_toggle(thalyx_commands *c, uint32_t id, thalyx_str label, bool on);
void thalyx_commands_choice(thalyx_commands *c, uint32_t id, thalyx_str label, thalyx_str value);
/* Keys as the keyboard shows them, split by spaces: "n", "r t", "Ctrl+s",
 * "1-9". Returns false and keeps none if a word names no key. */
bool thalyx_commands_keys(thalyx_commands *c, thalyx_str spec);
void thalyx_commands_chip(thalyx_commands *c, uint8_t key, thalyx_str icon, thalyx_str word);
void thalyx_commands_hint(thalyx_commands *c, thalyx_str word);
void thalyx_commands_mode(thalyx_commands *c, thalyx_str name, bool on);
void thalyx_commands_keys_only(thalyx_commands *c);
void thalyx_commands_repeats(thalyx_commands *c);
void thalyx_commands_confirm(thalyx_commands *c);
void thalyx_commands_closes(thalyx_commands *c);
void thalyx_commands_opens(thalyx_commands *c);
void thalyx_commands_enabled(thalyx_commands *c, bool on);

/* ---- Drawing ----------------------------------------------------------- */

/* Each call stacks below the last, inside the page's area. */
void thalyx_ui_heading(thalyx_ui *ui, thalyx_str s);
void thalyx_ui_text(thalyx_ui *ui, thalyx_str s);
void thalyx_ui_note(thalyx_ui *ui, thalyx_str s);
void thalyx_ui_section(thalyx_ui *ui, thalyx_str s);
void thalyx_ui_readout(thalyx_ui *ui, thalyx_str label, thalyx_str value);
void thalyx_ui_big(thalyx_ui *ui, thalyx_str s);
void thalyx_ui_message(thalyx_ui *ui, thalyx_str icon, thalyx_str s);
void thalyx_ui_space(thalyx_ui *ui, int32_t px);
/* A labelled bar, 0 to 100; a negative percent moves a segment at phase. */
void thalyx_ui_progress(thalyx_ui *ui, thalyx_str label, int32_t percent, uint8_t phase);

typedef struct thalyx_key_hint {
    size_t size; /* sizeof(thalyx_key_hint) */
    thalyx_str key;
    thalyx_str label;
    /* A pointer press runs this command, if runs is true. */
    bool runs;
    uint32_t command;
} thalyx_key_hint;

/* Keys and what they do, centred. */
void thalyx_ui_keys(thalyx_ui *ui, const thalyx_key_hint *keys, size_t n);
/* An icon in a tone (-1: muted), a line, a note and the keys that act. */
void thalyx_ui_notice(thalyx_ui *ui, thalyx_str icon, int32_t tone, thalyx_str text, thalyx_str note,
                     const thalyx_key_hint *keys, size_t n);

enum {
    THALYX_ROW_TEXT = 0,   /* a label alone */
    THALYX_ROW_LINK = 1,   /* a chevron; value adds the current value */
    THALYX_ROW_INFO = 2,   /* value, read only */
    THALYX_ROW_TOGGLE = 3, /* a switch: THALYX_ROW_ON */
    THALYX_ROW_CHOICE = 4, /* value between arrows */
    THALYX_ROW_LEVEL = 5,  /* level: a bar and a percent */
    THALYX_ROW_PICK = 6,   /* a check when THALYX_ROW_ON */
    THALYX_ROW_TAG = 7,    /* value as a word in tone */
    THALYX_ROW_SIGNAL = 8, /* level 0 to 4 bars, a lock when THALYX_ROW_ON */
};

enum {
    THALYX_ROW_ON = 1u << 0,
    THALYX_ROW_DIM = 1u << 1,    /* the icon greyed: not available yet */
    THALYX_ROW_PLAIN = 1u << 2,  /* the icon with no tile */
    THALYX_ROW_BLANK = 1u << 3,  /* an empty icon column */
    THALYX_ROW_DANGER = 1u << 4, /* the icon in the critical colour */
    THALYX_ROW_ARMED = 1u << 5,  /* "Press again" on its right */
    THALYX_ROW_MARKED = 1u << 6, /* picked for an action on many */
};

typedef struct thalyx_row {
    size_t size; /* sizeof(thalyx_row) */
    uint32_t kind;
    uint32_t flags;
    thalyx_str label;
    thalyx_str value;
    thalyx_str icon;     /* a Lucide name, or empty */
    thalyx_str note;     /* a second line, or empty */
    thalyx_str disabled; /* why it can't be used now, or empty */
    uint32_t tone;
    uint32_t level;
} thalyx_row;

void thalyx_ui_list(thalyx_ui *ui, const thalyx_list *list, const thalyx_row *rows, size_t n);

/* An app as home shows it: for thalyx_ui_apps (a list) and thalyx_ui_tiles
 * (a grid). With no icon, `letter` (or the label's first) on a tint. */
typedef struct thalyx_item {
    size_t size; /* sizeof(thalyx_item) */
    thalyx_str label;
    thalyx_str note;
    thalyx_str icon;
    uint32_t letter;
    uint32_t tint; /* one of the palette's tints, by number */
    uint32_t count;
    thalyx_str tag; /* a word on a list row's right, or empty */
    uint32_t tag_tone;
} thalyx_item;

void thalyx_ui_apps(thalyx_ui *ui, const thalyx_list *list, const thalyx_item *items, size_t n);
void thalyx_ui_tiles(thalyx_ui *ui, const thalyx_grid *grid, const thalyx_item *items, size_t n);
void thalyx_ui_field(thalyx_ui *ui, const thalyx_field *field, thalyx_str placeholder, bool focused);
void thalyx_ui_scroll_text(thalyx_ui *ui, const thalyx_scroll *scroll, thalyx_str s);

/* Pixels of the page's own. Take colours and faces from the theme. */
enum {
    THALYX_COLOR_BG = 0,
    THALYX_COLOR_SURFACE = 1,
    THALYX_COLOR_FG = 2,
    THALYX_COLOR_MUTED = 3,
    THALYX_COLOR_ACCENT = 4,
    THALYX_COLOR_ACCENT_FG = 5,
    THALYX_COLOR_BORDER = 6,
    THALYX_COLOR_INFO = 7,
    THALYX_COLOR_OK = 8,
    THALYX_COLOR_WARNING = 9,
    THALYX_COLOR_CRITICAL = 10,
    THALYX_COLOR_SOFT = 11,
    THALYX_COLOR_DISABLED = 12,
    THALYX_COLOR_TINT = 16, /* + 0 to 5: the six tints */
};

enum {
    THALYX_FACE_SMALL = 0,
    THALYX_FACE_SMALL_BOLD = 1,
    THALYX_FACE_BODY = 2,
    THALYX_FACE_BODY_BOLD = 3,
    THALYX_FACE_TITLE = 4,
    THALYX_FACE_BIG = 5,
    THALYX_FACE_MONO = 6,
    THALYX_FACE_MONO_BOLD = 7,
};

/* The page's rect in screen pixels. */
thalyx_rect thalyx_ui_area(const thalyx_ui *ui);
/* The next h rows of the flow, to draw by hand. */
thalyx_rect thalyx_ui_take(thalyx_ui *ui, int32_t h);
thalyx_color thalyx_ui_color(const thalyx_ui *ui, uint32_t role);
void thalyx_ui_fill(thalyx_ui *ui, thalyx_rect r, thalyx_color c);
void thalyx_ui_round_rect(thalyx_ui *ui, thalyx_rect r, int32_t radius, thalyx_color c);
/* Text on a baseline; returns the x after it. */
int32_t thalyx_ui_draw_text(thalyx_ui *ui, uint32_t face, int32_t x, int32_t baseline, thalyx_str s,
                           thalyx_color c);
int32_t thalyx_ui_measure(const thalyx_ui *ui, uint32_t face, thalyx_str s);
/* RGB565 pixels as they are, clipped: a camera frame. `px` holds
 * stride * (h - 1) + w pixels. */
void thalyx_ui_blit565(thalyx_ui *ui, int32_t x, int32_t y, int32_t w, int32_t h, size_t stride,
                      const uint16_t *px);
/* A spot of the page's own: a pointer press there comes to `pointer`. */
void thalyx_ui_hit(thalyx_ui *ui, thalyx_rect r, uint32_t id);

/* ---- Lists, grids, fields ---------------------------------------------- */

enum {
    THALYX_ACTION_OTHER = 0,
    THALYX_ACTION_OPEN = 1,   /* Enter on row index */
    THALYX_ACTION_CHANGE = 2, /* Left (-1) or Right (+1) on row index */
};

typedef struct thalyx_action {
    uint32_t kind;
    size_t index;
    int32_t delta;
} thalyx_action;

/* `stopping`: Up and Down stop at the ends instead of wrapping. */
thalyx_list *thalyx_list_new(bool stopping);
void thalyx_list_free(thalyx_list *list);
/* Moves the selection; true and *out when the key did an action. */
bool thalyx_list_key(thalyx_list *list, const thalyx_key *key, thalyx_action *out);
size_t thalyx_list_selected(const thalyx_list *list);
void thalyx_list_select(thalyx_list *list, size_t i);
void thalyx_list_set_len(thalyx_list *list, size_t n);

thalyx_grid *thalyx_grid_new(void);
void thalyx_grid_free(thalyx_grid *grid);
/* Moves on the arrows; true and *opened on Enter. */
bool thalyx_grid_key(thalyx_grid *grid, const thalyx_key *key, size_t *opened);
size_t thalyx_grid_selected(const thalyx_grid *grid);
void thalyx_grid_select(thalyx_grid *grid, size_t i);

enum {
    THALYX_EDIT_NONE = 0,
    THALYX_EDIT_CHANGED = 1,
    THALYX_EDIT_SUBMIT = 2, /* Enter */
    THALYX_EDIT_OTHER = 3, /* A caret key: the text is the same */
};

/* `masked`: dots, for a password. */
thalyx_field *thalyx_field_new(bool masked);
void thalyx_field_free(thalyx_field *field);
uint32_t thalyx_field_key(thalyx_field *field, const thalyx_key *key);
/* Valid until the field changes. */
thalyx_str thalyx_field_text(const thalyx_field *field);
void thalyx_field_set(thalyx_field *field, thalyx_str s);

thalyx_scroll *thalyx_scroll_new(void);
void thalyx_scroll_free(thalyx_scroll *scroll);
/* Up and Down move a line; false for other keys and at the ends. */
bool thalyx_scroll_key(thalyx_scroll *scroll, const thalyx_key *key);
void thalyx_scroll_reset(thalyx_scroll *scroll);

/* ---- The app ----------------------------------------------------------- */

/* Opens a page on top. The library owns `user` from here, even when this
 * fails: then `destroy` runs at once. Returns 0, or THALYX_ERR_ARG. */
int thalyx_cx_push(thalyx_cx *cx, const thalyx_page_vtable *page, void *user);
/* Closes this page, as Esc would. */
void thalyx_cx_back(thalyx_cx *cx);
/* Closes this page, for a step that is done. */
void thalyx_cx_done(thalyx_cx *cx);
/* Ends the app: every page stops, top first. */
void thalyx_cx_quit(thalyx_cx *cx);
/* Draws again after `ready`, which draws only when asked. */
void thalyx_cx_redraw(thalyx_cx *cx);
void thalyx_cx_toast(thalyx_cx *cx, thalyx_str s);
void thalyx_cx_toast_tone(thalyx_cx *cx, uint32_t tone, thalyx_str s);
/* A toast in the app, or the shell's over whatever is in front. */
void thalyx_cx_notify(thalyx_cx *cx, thalyx_str s);
/* Work the user waits for: after 0.3 s a card, and keys wait. */
void thalyx_cx_busy(thalyx_cx *cx, thalyx_str s);
void thalyx_cx_idle(thalyx_cx *cx);
void thalyx_cx_show_keys(thalyx_cx *cx);
bool thalyx_cx_in_front(const thalyx_cx *cx);
void thalyx_cx_keep_awake(thalyx_cx *cx, bool on);
void thalyx_cx_hold_screen(thalyx_cx *cx, bool hold);

enum {
    THALYX_DIALOG_CONFIRM = 0,         /* title and line */
    THALYX_DIALOG_TEXT = 1,            /* one line; placeholder, value */
    THALYX_DIALOG_PASSWORD = 2,        /* dots, and Alt shows it */
    THALYX_DIALOG_DEVICE_PASSWORD = 3, /* the user's own password */
};

enum {
    THALYX_DIALOG_DANGER = 1u << 0,
    THALYX_DIALOG_HOLD = 1u << 1, /* yes is a red chip on 7, held */
};

typedef struct thalyx_dialog {
    size_t size; /* sizeof(thalyx_dialog) */
    uint32_t kind;
    uint32_t flags;
    thalyx_str title;
    thalyx_str line; /* under the title, or under the field */
    thalyx_str placeholder;
    thalyx_str value;
    thalyx_str yes; /* the words for Enter and Esc */
    thalyx_str no;
    thalyx_str error; /* what was wrong with the last answer */
    thalyx_str also;  /* a second answer that loses data */
} thalyx_dialog;

/* Opens a dialog over the page; `answer` hears how it ended, with id. */
int thalyx_cx_ask(thalyx_cx *cx, uint32_t id, const thalyx_dialog *dialog);
bool thalyx_cx_asking(const thalyx_cx *cx);

/* Timers fire `timer`. Each firing wakes the CPU: keep them for things on
 * screen. A page's timers end when it closes. */
uint64_t thalyx_cx_after(thalyx_cx *cx, uint64_t ms);
uint64_t thalyx_cx_every(thalyx_cx *cx, uint64_t ms);
void thalyx_cx_cancel(thalyx_cx *cx, uint64_t timer);
/* Milliseconds to the next minute of the wall clock. */
uint64_t thalyx_cx_to_next_minute(const thalyx_cx *cx);

/* Runs a program, no shell. Its lines and its end come to `job`. It
 * gets SIGTERM when the page closes. Returns 0 for an empty argv. */
uint64_t thalyx_cx_spawn(thalyx_cx *cx, const thalyx_str *argv, size_t argc);
uint64_t thalyx_cx_spawn_with_input(thalyx_cx *cx, const thalyx_str *argv, size_t argc,
                                   const uint8_t *input, size_t len);

/* Runs a Network tool (docs/kali.md) in Kali with CAP_NET_RAW and
 * CAP_NET_ADMIN only, for an app with X-Thalyx-Permissions=nettools that
 * the user granted it. Its lines and end come to `job`; the SDK asks for
 * the password. A refusal is a line, then exit 210 (password), 211 (no
 * grant), 212 (not listed), 213 (no Kali), 214 (interface in use) or 215.
 * `_on` readies Wi-Fi interface `iface` first, in monitor mode if asked.
 * Returns 0 for an empty argv. */
uint64_t thalyx_cx_net_tool(thalyx_cx *cx, const thalyx_str *argv, size_t argc);
uint64_t thalyx_cx_net_tool_on(thalyx_cx *cx, thalyx_str iface, bool monitor,
                              const thalyx_str *argv, size_t argc);
/* ~/.local/share/net-tools/<app>: where a Network tool runs and writes. */
thalyx_str thalyx_cx_net_tool_folder(thalyx_cx *cx);

/* An fd of the app's own in the loop: `ready` when it is readable. */
uint64_t thalyx_cx_watch(thalyx_cx *cx, int fd);
void thalyx_cx_unwatch(thalyx_cx *cx, uint64_t watch);
void thalyx_cx_write(thalyx_cx *cx, uint64_t watch, const uint8_t *bytes, size_t len);

/* The shared settings, ~/.config/cardputerzero/config.json. Start keys
 * with the app's name and a dot. */
bool thalyx_cx_get_str(thalyx_cx *cx, thalyx_str key, thalyx_str *out);
bool thalyx_cx_get_int(thalyx_cx *cx, thalyx_str key, int64_t *out);
bool thalyx_cx_get_bool(thalyx_cx *cx, thalyx_str key, bool *out);
void thalyx_cx_set_str(thalyx_cx *cx, thalyx_str key, thalyx_str value);
void thalyx_cx_set_int(thalyx_cx *cx, thalyx_str key, int64_t value);
void thalyx_cx_set_bool(thalyx_cx *cx, thalyx_str key, bool value);
void thalyx_cx_remove(thalyx_cx *cx, thalyx_str key);
/* ~/.local/share/<app>, for the app's own files. */
thalyx_str thalyx_cx_data_dir(thalyx_cx *cx);

/* A notice that waits in the shell's list; the same tag replaces it. */
void thalyx_cx_post(thalyx_cx *cx, thalyx_str tag, thalyx_str title, thalyx_str body);
void thalyx_cx_unpost(thalyx_cx *cx, thalyx_str tag);
/* Another app, by its desktop file stem or program. */
void thalyx_cx_open(thalyx_cx *cx, thalyx_str name);
void thalyx_cx_open_file(thalyx_cx *cx, thalyx_str path);
bool thalyx_cx_copy(thalyx_cx *cx, const uint8_t *bytes, size_t len);
bool thalyx_cx_paste(thalyx_cx *cx, thalyx_str *out);

enum {
    THALYX_SOUND_MOVE = 0,
    THALYX_SOUND_SELECT = 1,
    THALYX_SOUND_BACK = 2,
    THALYX_SOUND_OPEN = 3,
    THALYX_SOUND_CLOSE = 4,
    THALYX_SOUND_LOCK = 5,
    THALYX_SOUND_UNLOCK = 6,
    THALYX_SOUND_ERROR = 7,
    THALYX_SOUND_NOTICE = 8,
    THALYX_SOUND_WARN = 9,
    THALYX_SOUND_BOOT = 10,
    THALYX_SOUND_SHUTTER = 11,
};

void thalyx_cx_sound(thalyx_cx *cx, uint32_t sound);

#ifdef __cplusplus
}
#endif

#endif /* THALYX_APP_H */
