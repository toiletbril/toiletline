/*
 *  toiletline 2.0.0
 *  Small single-header replacement of GNU Readline :3
 *
 *  #define TOILETLINE_IMPLEMENTATION
 *  Before you include this file in C or C++ file to create the implementation.
 *
 *  Copyright (c) 2023 toiletbril
 *
 *  Permission is hereby granted, free of charge, to any person obtaining a copy
 *  of this software and associated documentation files (the "Software"), to
 *  deal in the Software without restriction, including without limitation the
 *  rights to use, copy, modify, merge, publish, distribute, sublicense, and/or
 *  sell copies of the Software, and to permit persons to whom the Software is
 *  furnished to do so, subject to the following conditions:
 *
 *  The above copyright notice and this permission notice shall be included in
 *  all copies or substantial portions of the Software.
 *
 *  THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 *  IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 *  FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 *  AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 *  LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
 *  FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 *  IN THE SOFTWARE.
 */

#if defined __cplusplus
extern "C"
{
#endif

#if !defined TOILETLINE_H_
#define TOILETLINE_H_

#define TL_MAJOR_VERSION 2
#define TL_MINOR_VERSION 0
#define TL_PATCH_VERSION 0

/* Compile with -Werror on Windows */
#if defined TOILETLINE_IMPLEMENTATION && !defined _CRT_SECURE_NO_WARNINGS
#define ITL_WIN32_DISABLED_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif /* !_CRT_SECURE_NO_WARNINGS */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* If not defined, Ctrl-Z will raise `SIGTSTP` internally and toiletline will
 * resume normally on SIGCONT. This is the preferred way of doing `SIGTSTP`
 * without breaking terminal's state if you haven't called tl_exit yet. */
#if !defined TL_NO_SUSPEND
#define ITL_SUSPEND
#endif /* !TL_NO_SUSPEND */

/* If defined, Ctrl-Z undoes while a line is read, the same as Ctrl-_, and
 * neither suspends nor returns `TL_PRESSED_SUSPEND`. Define it with
 * `TL_NO_SUSPEND` in a host that leaves job control to the terminal while its
 * own programs run. Ctrl-Shift-Z redoes either way when the terminal reports
 * it apart from Ctrl-Z, which tl_set_extended_keys() asks the terminal for. */

/* If defined, the large line, history, hint, and highlight buffers live in
 * zero-filled static storage instead of thread-local storage. Static storage
 * costs nothing until a page is written, while thread-local storage is
 * cleared for the process and for every new thread. Define it in a host that
 * reads lines from one thread only. */

/* To use custom assertions or to disable them, you can define `TL_ASSERT` to
 * some other function or nothing before including. */
#if !defined TL_ASSERT
#define ITL_DEFAULT_ASSERT
#endif /* !TL_ASSERT */

/* Replaceable macros that are used to allocate memory. */
#if !defined TL_MALLOC
#define TL_MALLOC(size)         malloc(size)
#define TL_REALLOC(block, size) realloc(block, size)
#define TL_FREE(ptr)            free(ptr)
/* Will be called on failed allocation. */
#define TL_ABORT() abort()
#endif /* !TL_MALLOC */

/* Macros that are placed before definitions. */
#if !defined TL_DEF
/* Public prototypes */
#define TL_DEF extern
#endif /* !TL_DEF */

#if !defined ITL_DEF
/* Internal definitions */
#define ITL_DEF static
#endif /* !ITL_DEF */

/* The default longest line in bytes may be set with TL_STRING_MAX_LEN, which
 * defaults to 4095 on POSIX and 8191 on Windows. History records and several
 * stack buffers take this size, and tl_set_line_max raises the line limit. */

/* Max size of in-memory history, must be a power of 2. */
#if !defined TL_HISTORY_MAX_SIZE
#define TL_HISTORY_MAX_SIZE (256)
#endif /* TL_HISTORY_MAX_SIZE */

/**
 * Codes which may be returned from reading functions.
 */
typedef enum
{
  TL_SUCCESS                  = 0,
  TL_PRESSED_ENTER            = 1,
  TL_PRESSED_INTERRUPT        = 2,
  TL_PRESSED_EOF              = 3,
  TL_PRESSED_SUSPEND          = 4,
  TL_PRESSED_CONTROL_SEQUENCE = 5,
  TL_PRESSED_TAB              = 6,
  /* Ctrl-X Ctrl-C, M-x kill-kosh, :q, and Ctrl-D on an empty buffer leave
     without saving, and copy the buffer out as Enter does. */
  TL_PRESSED_QUIT             = 7,
  /* :wq, :wq!, :x, :wqa, and :wqa! ask to save and leave. */
  TL_PRESSED_WRITE_QUIT = 8,
  TL_PRESSED_OPEN_FILE  = 9,

  /**
   * Codes below 0 are errors.
   */
  TL_ERROR       = -1,
  TL_ERROR_SIZE  = -2,
  TL_ERROR_ALLOC = -3,
} tl_status_code;

/**
 * Control sequences.
 * Last control sequence used will be returned by `tl_last_control_sequence`.
 */
typedef enum
{
  TL_KEY_CHAR = 0,
  TL_KEY_UNKN,

  TL_KEY_UP,
  TL_KEY_DOWN,
  TL_KEY_RIGHT,
  TL_KEY_LEFT,

  TL_KEY_HISTORY_END,
  TL_KEY_HISTORY_BEGINNING,

  TL_KEY_END,
  TL_KEY_HOME,

  TL_KEY_ENTER,

  TL_KEY_BACKSPACE,
  TL_KEY_DELETE,
  TL_KEY_KILL_LINE,
  TL_KEY_KILL_LINE_BEFORE,

  TL_KEY_TAB,
  TL_KEY_CLEAR,

  TL_KEY_SUSPEND,
  TL_KEY_EOF,
  TL_KEY_INTERRUPT,

  TL_KEY_HISTORY_SEARCH,

  TL_KEY_UNDO,
  TL_KEY_REDO,

  /* Ctrl-Y inserts the newest kill and Alt-Y replaces it with an older one. */
  TL_KEY_YANK,
  TL_KEY_YANK_POP,
  /* Ctrl-T transposes characters, and with TL_MOD_ALT, words. */
  TL_KEY_TRANSPOSE,
  /* Alt-. inserts the last word of a previous history entry. */
  TL_KEY_LAST_ARGUMENT,
  /* Ctrl-X Ctrl-E hands the line to the edit callback. */
  TL_KEY_EDIT_EXTERNAL,
  /* Alt-X opens the M-x command minibuffer in emacs mode. */
  TL_KEY_EXECUTE_COMMAND,
  /* Ctrl-X Z runs the last M-x command again in emacs mode. */
  TL_KEY_REPEAT,
  /* Ctrl-X Ctrl-C leaves the shell in emacs mode, as M-x kill-kosh does. */
  TL_KEY_QUIT,
  /* Ctrl-X s and Ctrl-X Ctrl-S save through the save callback. */
  TL_KEY_SAVE,
  /* A disambiguated Ctrl-I or Ctrl-X i. */
  TL_KEY_HOVER,
  /* An SGR mouse report. */
  TL_KEY_MOUSE,
  /* Alt-U, Alt-L, and Alt-C change the case of the next word. */
  TL_KEY_UPCASE_WORD,
  TL_KEY_DOWNCASE_WORD,
  TL_KEY_CAPITALIZE_WORD,
  /* Alt-\ deletes the spaces and tabs around the cursor. */
  TL_KEY_DELETE_SPACES,
  /* Ctrl-S finds text in the buffer as it is typed, and M-x isearch-backward
     and Ctrl-R in the full-screen layout find it backward. */
  TL_KEY_FIND,
  TL_KEY_FIND_BACKWARD,
  /* Page Up and Page Down move the caret a window height up or down. */
  TL_KEY_PAGE_UP,
  TL_KEY_PAGE_DOWN,
  /* Alt-W copies the selection of the full-screen layout to the kill ring. */
  TL_KEY_COPY_REGION,
  /* Alt-Q wraps the lines of the emacs selection, or the paragraph under the
     caret, at the wrap width. */
  TL_KEY_FILL,

  /* Reported when a bracketed paste sequence begins. Handled internally. */
  TL_KEY_PASTE_BEGIN,
  TL_KEY_FIND_FILE
} tl_key_kind;

#define TL_MOD_CTRL  (1 << 24)
#define TL_MOD_SHIFT (1 << 25)
#define TL_MOD_ALT   (1 << 26)

#define TL_MASK_KEY 0x00FFFFFF
#define TL_MASK_MOD 0xFF000000

typedef enum
{
  TL_EDIT_MODE_EMACS = 0,
  TL_EDIT_MODE_VI_INSERT,
  TL_EDIT_MODE_VI_COMMAND,
  TL_EDIT_MODE_VI_VISUAL
} tl_edit_mode;

/**
 * Last pressed control sequence.
 */
TL_DEF int
tl_last_control_sequence(void);
/**
 * Initialize toiletline and put terminal in raw mode.
 */
TL_DEF tl_status_code
tl_init(void);
/**
 * Put the terminal into raw mode without doing anything else.
 */
TL_DEF tl_status_code
tl_enter_raw_mode(void);
/**
 * Exit toiletline, restore terminal state, and free internal memory.
 */
TL_DEF tl_status_code
tl_exit(void);
/**
 * Restore the terminal state without doing anything else.
 */
TL_DEF tl_status_code
tl_exit_raw_mode(void);
/**
 * Put the terminal back the way raw mode found it, withdraw every request raw
 * mode made, and leave the alternate screen of the full-screen layout, from a
 * fatal signal handler or an exit hook. It calls only async-signal-safe
 * functions and changes no editor state, so the process is expected to end
 * after it. POSIX only.
 */
TL_DEF void
tl_restore_terminal_for_exit(void);
/**
 * Read a line of input into the buffer. The returned string may contain
 * newline characters that come from multiline editing or a paste.
 */
TL_DEF tl_status_code
tl_get_input(char *buffer, size_t buffer_size, const char *prompt);
/**
 * Predefine input for `tl_get_input()`.
 */
TL_DEF void
tl_set_predefined_input(const char *str);
/**
 * Place the caret of the next `tl_get_input()` at the start of a line,
 * counted from 1. A line past the end places it at the start of the last
 * line, and 0 keeps the caret at the end.
 */
TL_DEF void
tl_set_predefined_line(size_t line_number);
/**
 * Read a character without waiting and modify `tl_last_control_sequence`.
 * `char_buffer_size` must be between 2 and 5: one UTF-8 character of up to
 * four bytes plus the null terminator.
 */
TL_DEF tl_status_code
tl_get_character(char       *char_buffer,
                 size_t      char_buffer_size,
                 const char *prompt);
/**
 * Load history from a file.
 *
 * Returns `TL_SUCCESS` or `TL_ERROR`, and sets `errno` to `EINVAL` for an
 * invalid file or to the underlying value on other failures.
 */
TL_DEF tl_status_code
tl_history_load(const char *file_path);
/**
 * Dump history to a file, overwriting it.
 *
 * Returns `TL_SUCCESS` or `TL_ERROR`, and sets `errno` to `EINVAL` for an
 * invalid file or to the underlying value on other failures.
 */
TL_DEF tl_status_code
tl_history_dump(const char *file_path);
/** Enable or disable the automatic history append performed on submission. */
TL_DEF void
tl_set_history_enabled(bool enabled);
/** Bound the number of history entries retained for recall and listing. */
TL_DEF void
tl_set_history_limit(size_t entry_count);
/**
 * Returns the number of UTF-8 characters, which strlen() cannot since it counts
 * bytes.
 */
TL_DEF size_t
tl_utf8_strlen(const char *utf8_str);
/**
 * Same as above, except it stops after reading `byte_count` bytes from the
 * string.
 */
TL_DEF size_t
tl_utf8_strnlen(const char *utf8_str, size_t byte_count);
/**
 * Moves the cursor below the input that the last tl_get_input() call drew.
 * The buffer argument is not read.
 */
TL_DEF tl_status_code
tl_emit_newlines(const char *buffer);

/**
 * The result a completion callback fills. The host owns the storage and keeps
 * it valid until the next callback call. candidates is an array of count
 * C-strings, each a full replacement for the token. token_start and token_end
 * are codepoint indices bounding the replaced span. longest_common_prefix is
 * the longest shared prefix, inserted on the first TAB.
 */
typedef struct tl_completion
{
  const char *const *candidates;
  size_t             count;
  /* An array of count description strings aligned by index with candidates, or
     NULL when no candidate carries a description. The menu shows each one
     dimmed after its candidate. */
  const char *const *descriptions;
  const char        *longest_common_prefix;
  size_t             token_start;
  size_t             token_end;
  /* Nonzero when the host offered only the best of its exact prefix,
     smart-case prefix, and subsequence tiers. An open menu then narrows by the
     same tiers. Zero for a list the host did not rank, which the menu narrows
     by prefix and keeps whole. */
  int is_tier_ranked;
  /* Nonzero when an accepted candidate takes no trailing space even with
     tl_set_space_after_completion on, for a word the user keeps typing. */
  int is_space_suppressed;
  /* Optional keys aligned with candidates, with the same ownership. A key
     may be NULL. preview returns borrowed plain text for immediate rendering
     with one row per newline, or NULL for no body. The optional borrowed
     heading precedes the body. The marker follows it in bold and the footer
     takes one gray row.
     For a directory, entry_row_count gives the rows of names and
     entry_count gives the total number of eligible entries. A file body
     marked is_file_description appears in bold. */
  const char *const *detail_keys;
  const char *(*preview)(const char  *candidate,
                         const char  *detail_key,
                         const char **heading,
                         const char **footer,
                         const char **marker,
                         size_t      *entry_row_count,
                         size_t      *entry_count,
                         int         *is_file_description);
  /* Nonzero when Ctrl-Right accepts a row and advances to the next word. */
  int is_spec_completion;
  /* A fresh Tab may insert before this token; menu acceptance replaces it. */
  int is_initial_insert;
  /* A path miss may open a search. The host fixes path_query_start at the
     first unresolved codepoint when asked to search. */
  bool   can_search_paths;
  bool   is_path_search;
  size_t path_query_start;
  bool   should_search_siblings;
  const char *(*path_parent)(const char *candidate);
  bool has_more_paths;
  /* Fuzzy search may provide only the rows the editor asks for. The next
     name lookup or gather invalidates the borrowed name. ID 0 means no row. */
  const char *(*path_row_name)(size_t row);
  uint32_t (*path_row_id)(size_t row);
  size_t (*path_row_of)(uint32_t id, size_t previous_row);
} tl_completion;

/**
 * The completion callback. The host receives the current buffer, the cursor
 * as a codepoint index, and a result to fill. It returns nonzero when it
 * filled the result and zero when it has nothing to offer.
 *
 * A host whose gather waits on background work returns TL_COMPLETE_PENDING
 * for a listing request instead of blocking. The editor keeps the loading
 * frame up and waits for input, running the idle hook at its repeat interval
 * so the host advances the work. It asks again with the same arguments once
 * the hook answers TL_IDLE_REFRESH or stops answering TL_IDLE_AGAIN, and a
 * new answer of TL_COMPLETE_PENDING keeps it waiting. A key takes the frame
 * down and is handled as typed, and the work goes on for the idle hook to
 * finish. Esc and ctrl-c close the TAB quietly and are not typed. The reply
 * is taken as 0 without an idle hook.
 */
#define TL_COMPLETE_PENDING 2

typedef int (*tl_complete_fn)(const char    *buffer,
                              size_t         cursor,
                              tl_completion *out,
                              int            for_listing);

/**
 * Register the completion callback, or NULL to disable completion. Without one
 * the TAB key returns TL_PRESSED_TAB.
 */
TL_DEF void
tl_set_complete_callback(tl_complete_fn callback);

typedef int (*tl_open_file_fn)(const char  *path,
                               bool         should_accept_current,
                               const char **out_message);
TL_DEF void
tl_set_open_file_callback(tl_open_file_fn callback);

typedef int (*tl_path_complete_fn)(const char *text, tl_completion *out);
TL_DEF void
tl_set_path_complete_callback(tl_path_complete_fn callback);

/**
 * The history selector callback. The host receives the matching history
 * entries, newest first, and picks one with a program of its own. It returns 1
 * when it wrote the chosen entry to out_selected, 0 when it ran nothing and the
 * editor is to search on its own, and a negative value when its selector ran
 * and the user chose nothing. The chosen string stays valid until the next
 * call.
 */
typedef int (*tl_history_select_fn)(const char *const *entries,
                                    size_t             count,
                                    const char       **out_selected);

/**
 * Register the history selector callback, or NULL to keep ctrl-R inside the
 * editor.
 */
TL_DEF void
tl_set_history_select_callback(tl_history_select_fn callback);

/**
 * The history search snapshot callback. The host returns a complete encoded
 * history snapshot whose bytes stay valid until the next callback. A nonzero
 * result uses that snapshot for ctrl-R without changing ordinary history.
 */
typedef int (*tl_history_search_snapshot_fn)(const char **out_contents,
                                             size_t      *out_size);

/** Register the snapshot callback, or NULL to search ordinary history. */
TL_DEF void
tl_set_history_search_snapshot_callback(tl_history_search_snapshot_fn callback);

/**
 * Temporarily hand the terminal to an interactive program while tl_get_input()
 * is active. The begin call clears the editor-owned input block and restores
 * cooked mode. The end call re-enters raw mode and invalidates the saved render
 * so the next editor refresh repaints the prompt and draft from scratch.
 */
TL_DEF tl_status_code
tl_begin_external_screen(void);
TL_DEF tl_status_code
tl_end_external_screen(void);

/**
 * The edit callback for Ctrl-X Ctrl-E. The host receives the current buffer
 * and edits it with a program of its own, handing the terminal over through
 * tl_begin_external_screen(). It returns 1 when it wrote the edited text to
 * out_edited and 0 to leave the buffer alone. The edited text replaces the
 * whole buffer and is not submitted. It stays valid until the next call.
 */
typedef int (*tl_edit_fn)(const char *buffer, const char **out_edited);

/** Register the edit callback, or NULL to make Ctrl-X Ctrl-E do nothing. */
TL_DEF void
tl_set_edit_callback(tl_edit_fn callback);

typedef enum
{
  TL_OPTION_SET = 0,
  TL_OPTION_GET,
  TL_OPTION_SAVE,
  TL_OPTION_COMPLETE,
  TL_OPTION_LIST
} tl_option_action;

/**
 * The option callback for the colon commands :set and :save and the M-x
 * commands set-option, get-option, and save-option. TL_OPTION_SET changes
 * name to value, and a NULL value asks the host to treat a bare name the way
 * the vi :set command does. TL_OPTION_GET asks for the value of name.
 * TL_OPTION_SAVE stores name in the host's settings, or every option when name
 * is NULL. TL_OPTION_COMPLETE asks for the longest name that every option
 * starting with name shares, and TL_OPTION_LIST for those options, one per
 * line. The callback returns a line that the hint rows show until the next
 * key, the completed name, the list, or NULL. The text stays valid until the
 * next call.
 */
typedef const char *(*tl_option_fn)(tl_option_action action,
                                    const char      *name,
                                    const char      *value);

/** Register the option callback, or NULL to make the option commands do
    nothing. */
TL_DEF void
tl_set_option_callback(tl_option_fn callback);

/**
 * The format callback for the colon commands :format and :%format and the M-x
 * commands format and format-buffer. The host formats the shell source text
 * and returns 1 with the result in out_text, or returns 0 with a line for the
 * hint rows in out_text. The text stays valid until the next call.
 */
typedef int (*tl_format_fn)(const char *text, const char **out_text);

/** Register the format callback, or NULL to make the format commands do
    nothing. */
TL_DEF void
tl_set_format_callback(tl_format_fn callback);

/**
 * The save callback of a host that edits a file. The host writes text and
 * returns 1, or returns 0 when the write fails, and either way can leave a
 * line for the hint rows in out_message. The message stays valid until the
 * next call.
 */
typedef int (*tl_save_fn)(const char *text, const char **out_message);

/**
 * Register the save callback, or NULL, the default. While one is registered,
 * Ctrl-X s and Ctrl-X Ctrl-S in emacs mode and :w and :write in vi mode save
 * the buffer through it and keep editing, and :wq, :wq!, :x, :wqa, and :wqa!
 * save and return TL_PRESSED_WRITE_QUIT only when the save succeeds. Enter
 * inserts a line break, or moves down a line in vi normal mode, and never
 * returns TL_PRESSED_ENTER.
 */
TL_DEF void
tl_set_save_callback(tl_save_fn callback);

/**
 * Keep text as the saved contents of the file the host edits, or forget them
 * when text is NULL. While they are kept and the buffer differs from them,
 * Ctrl-C, Ctrl-D on an empty buffer, Ctrl-X Ctrl-C, M-x kill-kosh, and the
 * Ctrl-Z that hands the line back take a second press to leave, and :q and
 * :quit refuse to leave while :q! leaves.
 * text must outlive its use.
 */
TL_DEF void
tl_set_saved_text(const char *text);

/**
 * Show title on the top row of the full-screen layout, which leaves the input
 * one row less, or show no title when title is NULL. title must outlive its
 * use.
 */
TL_DEF void
tl_set_title(const char *title);

/**
 * Keep status, one line about the edited file, for the rows the full-screen
 * layout shows under the input while no hint, message, or command line takes
 * them. The caret position with the edit mode, an empty row, and the keys
 * that open the key menu and the commands follow it. status must outlive its
 * use.
 */
TL_DEF void
tl_set_status(const char *status);

/**
 * Lay the editor out over the whole terminal for a host that edits a file:
 * the input fills every row but the title and the last two, which hold the
 * status with the caret position and the edit mode with the save message or
 * the keys, and also the hints and the command line, and the completion menu
 * is drawn over the input next to the caret. Mouse reports are on while the
 * layout is. The host keeps the layout on the alternate screen, which the
 * editor leaves while an external editor runs. Off by default.
 */
TL_DEF void
tl_set_full_screen(int enabled);

/**
 * Set the longest line in bytes the editor holds. A value below
 * TL_STRING_MAX_LEN restores that default. The buffer passed to tl_get_input
 * may then hold one more byte than this, and tl_set_predefined_input keeps
 * text up to this length.
 */
TL_DEF void
tl_set_line_max(size_t byte_count);

/**
 * Let the terminal turn the interrupt key back into SIGINT while the editor
 * stays in raw mode. A host callback that runs a slow command turns this on for
 * its duration so the key reaches the command instead of queueing as input.
 */
TL_DEF tl_status_code
tl_set_signal_keys(int enabled);

/*
 * Asks the terminal for distinct reports of modified keys while raw mode is on,
 * through kitty disambiguation and alternate keys, and xterm modifyOtherKeys
 * level 1. A terminal without either ignores the requests. A
 * key reported in one of those forms that has a legacy encoding is read as the
 * legacy bytes, so every binding behaves the same, and a key without one, such
 * as Ctrl-Shift-Z, becomes distinct. The requests are withdrawn whenever raw
 * mode is left and while signal keys are on, since the kitty form of the
 * interrupt key raises no signal. POSIX only. Disabled by default.
 */
TL_DEF void
tl_set_extended_keys(int enabled);

/*
 * Enables or disables the dimmed ghost suggestion shown ahead of the cursor.
 * Enabled by default. When disabled neither completion nor history fills it.
 */
TL_DEF void
tl_set_ghost_enabled(int enabled);

/*
 * Makes Up and Down on a non-empty line recall only the history entries that
 * begin with the text typed before the first Up. Down walks back and restores
 * the typed text. An empty line navigates the whole history. Disabled by
 * default.
 */
TL_DEF void
tl_set_history_prefix_search(int enabled);

/*
 * Makes a typed (, [, {, " or ' insert its closer after the caret. Typing that
 * closer steps over it, and Backspace between the empty pair deletes both.
 * Disabled by default.
 */
TL_DEF void
tl_set_auto_pair(int enabled);

/*
 * Sets the column at which gq, Alt-Q, and M-x fill-paragraph wrap the lines.
 * The default is 80.
 */
TL_DEF void
tl_set_wrap_width(size_t column_count);

/* The typed byte is plain text at the caret, such as inside a quoted string. */
#define TL_PAIR_NONE 0
/* The typed byte opens a pair, so the editor may insert its closer. */
#define TL_PAIR_OPENS 1
/* The typed byte closes a pair, so it may step over an inserted closer. */
#define TL_PAIR_CLOSES 2

/*
 * The auto-pair callback. The host receives the buffer, the byte offset of the
 * caret, and the typed bracket or quote, and answers TL_PAIR_NONE,
 * TL_PAIR_OPENS, or TL_PAIR_CLOSES from its own syntax. Without a callback a
 * typed opener always opens and a typed closer always closes.
 */
typedef int (*tl_pair_role_fn)(const char *buffer, size_t cursor, int byte);

/**
 * Register the auto-pair callback, or NULL to pair without one.
 */
TL_DEF void
tl_set_pair_role_callback(tl_pair_role_fn callback);

typedef enum
{
  TL_SPACE_AFTER_COMPLETION_OFF                = 0,
  TL_SPACE_AFTER_COMPLETION_ON                 = 1,
  TL_SPACE_AFTER_COMPLETION_EXCEPT_AFTER_SLASH = 2,
} tl_space_after_completion;

/**
 * Chooses whether an accepted complete candidate takes a trailing space: never,
 * always, or unless it ends in a path separator. Off by default.
 */
TL_DEF void
tl_set_space_after_completion(tl_space_after_completion mode);

/*
 * Enables or disables the selectable candidate menu opened under the prompt
 * when a second TAB finds several candidates. Disabled by default, which keeps
 * the plain printed column list.
 */
TL_DEF void
tl_set_completion_menu_enabled(int enabled);

/*
 * Enables or disables the colored parts of what the editor draws. Enabled by
 * default. The host owns the decision, since an environment variable such as
 * NO_COLOR is read by the host and not by the editor. The reversed selection
 * band of the menu survives a disabled setting, since reverse video carries no
 * color of its own.
 */
TL_DEF void
tl_set_colors_enabled(int enabled);

/*
 * The ghost history validation callback. It receives a history entry the ghost
 * is about to suggest and returns nonzero to accept it, zero to skip it. NULL
 * accepts every entry.
 */
typedef int (*tl_ghost_validate_fn)(const char *entry);

/*
 * Register the ghost history validation callback, or NULL to accept every
 * entry.
 */
TL_DEF void
tl_set_ghost_validate_callback(tl_ghost_validate_fn callback);

/**
 * One colored span of the line. start and end are codepoint indices, start
 * inclusive and end exclusive. sgr is the opening SGR escape such as
 * "\x1b[32m", owned by the host and stable for the callback and its render. The
 * renderer closes every span with a reset.
 */
typedef struct tl_highlight_span
{
  size_t      start;
  size_t      end;
  const char *sgr;
} tl_highlight_span;

/**
 * The cursor of a highlight request whose text carries no caret, such as a
 * menu candidate or a reverse search match.
 */
#define TL_HIGHLIGHT_NO_CURSOR ((size_t) -1)

/**
 * The highlight result. The editor provides spans, an array of capacity slots,
 * and the host fills the first count of them. The spans must be sorted by
 * start, non-overlapping, and within the line. cursor is the byte offset of
 * the caret in the buffer, or TL_HIGHLIGHT_NO_CURSOR.
 */
typedef struct tl_highlight
{
  tl_highlight_span *spans;
  size_t             count;
  size_t             capacity;
  size_t             cursor;
  /* The codepoint where the drawn text starts. A span that ends at or before
     it is not drawn, so the host may leave it out and keep the capacity for
     the spans after it. */
  size_t visible_start;
  /* The codepoint where the drawn text ends, or SIZE_MAX when all of it is
     drawn. A span that starts at or after it is not drawn. */
  size_t visible_end;
} tl_highlight;

/**
 * The highlight callback. The host receives the current buffer and a result to
 * fill with colored spans. It returns nonzero when it filled one or more spans
 * and zero when the line should stay plain.
 */
typedef int (*tl_highlight_fn)(const char *buffer, tl_highlight *out);

/**
 * Register the highlight callback, or NULL to disable highlighting.
 */
TL_DEF void
tl_set_highlight_callback(tl_highlight_fn callback);

/**
 * Whether the highlight depends on the caret. When nonzero, a caret move asks
 * the highlight callback again and redraws the line when the spans changed.
 * The default is zero.
 */
TL_DEF void
tl_set_highlight_follows_cursor(int follows_cursor);

/**
 * The hint callback. The host receives the buffer and the byte offset of the
 * caret. It returns the text for the rows directly under the input, or NULL or
 * an empty string for no hint. Text with a line break is a header row before
 * the break and a body after it, and text without one is a body alone. Every
 * row is indented by two columns. The header is cut with an ellipsis at the
 * terminal width. A body without line breaks wraps at spaces onto at most
 * three rows, the last of which is cut with an ellipsis. A body with line
 * breaks keeps each line on a row of its own, at most sixteen rows, and when
 * it has more lines, the rows around the first line that starts with '>' are
 * kept. Other control bytes in the body become spaces. A terminal too short
 * for the input and
 * every row gets fewer body rows, then the body alone on one row, then no
 * hint, so the input never scrolls away. The host may set *sgr to the escape
 * sequence that styles the rows, and leaves it alone for the dimmed default.
 * Both pointers only need to stay valid until the call returns. The rows are
 * never drawn while a menu or history search is open and are erased when the
 * line is submitted.
 */
typedef const char *(*tl_hint_fn)(const char  *buffer,
                                  size_t       cursor,
                                  const char **sgr);

/**
 * Register the hint callback, or NULL to disable the hint rows.
 */
TL_DEF void
tl_set_hint_callback(tl_hint_fn callback);

/**
 * Set the right prompt, or NULL for none. It is drawn right-aligned on the
 * first input row and ends at the right edge. It is hidden while the input
 * and ghost on that row would come within one column of it, while the prompt
 * is cut to fit, while a history search is open, and when it holds a line
 * break. It is never part of the submitted line. Escape sequences count as
 * zero columns. The width is measured once here, and the host keeps the string
 * valid until the next call.
 */
TL_DEF void
tl_set_right_prompt(const char *right_prompt);

/**
 * Set the right prompt a line that Enter submits or Ctrl-C interrupts is
 * redrawn with, or NULL to leave the right prompt on that line as it was
 * drawn. An empty string erases the right prompt from that line. It is
 * measured and hidden like the right prompt, and the host keeps the string
 * valid until the next call.
 */
TL_DEF void
tl_set_transient_right_prompt(const char *right_prompt);

/**
 * Set the prompt a submitted line is redrawn with, or NULL to leave the line
 * as it was drawn. When Enter submits or Ctrl-C interrupts the line,
 * everything from the top of the prompt
 * down is erased, which takes the right prompt, the ghost, the hint rows, and
 * any rows below the input, and the line is drawn again after this prompt
 * with the right prompt that tl_set_transient_right_prompt selects. The host
 * keeps the string valid until the next call.
 */
TL_DEF void
tl_set_transient_prompt(const char *transient_prompt);

/**
 * The wake hook for an out-of-band report such as a finished background job.
 * The wait loop calls phase 0 to ask whether anything must print. On a nonzero
 * answer it clears the render block, calls phase 1 for the host to write its
 * CRLF-ended rows, and re-renders the prompt and line below them.
 */
typedef int (*tl_wake_fn)(int phase);

/**
 * Register the wake hook, or NULL to disable it.
 */
TL_DEF void
tl_set_wake_callback(tl_wake_fn callback);

/* The idle hook asks for the hint rows to be composed again and redrawn when
   they changed. */
#define TL_IDLE_REFRESH 1
/* The idle hook asks to run once more after the repeat interval while the
   pause lasts. */
#define TL_IDLE_AGAIN 2

/**
 * The idle hook. The input wait calls it once no key has arrived for the delay
 * given at registration, with the buffer and the byte offset of the caret. It
 * runs at most once per pause unless it answers TL_IDLE_AGAIN, and its answer
 * may add TL_IDLE_REFRESH. A key ends the pause and the next pause waits the
 * whole delay again. Pending input, a paste, an open menu, and a history
 * search never reach it. The hook runs with the wake signals unblocked, so it
 * may start and reap child processes, and it should return quickly since keys
 * wait while it runs.
 */
typedef int (*tl_idle_fn)(const char *buffer, size_t cursor);

/**
 * Register the idle hook with its delay and repeat interval in milliseconds,
 * or NULL to disable it.
 */
TL_DEF void
tl_set_idle_callback(tl_idle_fn callback, int delay_ms, int repeat_ms);

/**
 * Called by the completion callback before work that may take noticeable
 * time, such as a user completion function. While the first gather of a Tab
 * runs, it draws the loading frame once; a menu that gathers again keeps its
 * rows on screen, and any other call does nothing.
 */
TL_DEF void
tl_show_completion_loading(void);

/**
 * Selects the key set from a tl_edit_mode value. Any vi value starts each
 * line in vi insert mode, and any other value selects emacs mode.
 * TL_EDIT_MODE_VI_COMMAND starts the next line in vi command mode instead.
 */
TL_DEF void
tl_set_edit_mode(int mode);

#endif /* TOILETLINE_H_ */ /* End of header file */

#if defined TOILETLINE_IMPLEMENTATION

#if defined _WIN32
#define ITL_WIN32
#elif defined __linux__ || defined BSD || defined __APPLE__
#define ITL_POSIX
#elif defined __COSMOCC__
#define ITL_POSIX
#else /* __COSMOCC__ */
#error "Your system is not supported"
#endif

#if defined ITL_WIN32
#define WIN32_LEAN_AND_MEAN

#include <conio.h>
#include <io.h>
#include <stdio.h> /* SEEK_SET and SEEK_END for the file seek macros */
#include <sys/stat.h>
#include <windows.h>

#define STDIN_FILENO  0
#define STDOUT_FILENO 1

#define ITL_ISATTY _isatty

#define ITL_STDIN  0
#define ITL_STDOUT 1
#define ITL_STDERR 2
#define ITL_FILE   int

/* Binary mode keeps byte offsets exact, the CRT text mode would translate each
   newline to a carriage return plus newline and desync the offset ring. */
#define ITL_FILE_OPEN_FOR_READ(path) _open(path, O_RDONLY | _O_BINARY)
#define ITL_FILE_OPEN_FOR_WRITE(path)                                          \
  _open(path, O_WRONLY | O_CREAT | O_TRUNC | _O_BINARY, _S_IREAD | _S_IWRITE)
#define ITL_FILE_OPEN_FOR_APPEND(path)                                         \
  _open(path, O_RDWR | O_CREAT | O_APPEND | _O_BINARY, _S_IREAD | _S_IWRITE)
#define ITL_FILE_IS_BAD(file) (file < 0)
#define ITL_FILE_CLOSE        _close
#define ITL_FILE_SEEK(file, offset)                                            \
  (_lseek(file, (long) (offset), SEEK_SET) == (long) (offset))
/* Seeks to the end and yields the resulting offset, the file size, or -1. */
#define ITL_FILE_SEEK_END(file) ((long) _lseek(file, 0L, SEEK_END))
#define ITL_FILE_TELL(file)     ((long) _lseek(file, 0L, SEEK_CUR))

#define ITL_WRITE(fd, buf, size) _write(fd, buf, (unsigned int) (size))
#define ITL_READ(fd, buf, size)  _read(fd, buf, (unsigned int) (size))

/* <https://learn.microsoft.com/en-US/troubleshoot/windows-client/shell-experience/command-line-string-limitation>
 */
#if defined TL_STRING_MAX_LEN
#define ITL_STRING_MAX_LEN TL_STRING_MAX_LEN
#else
#define ITL_STRING_MAX_LEN 8191
#endif

ITL_DEF bool
itl_tty_is_tty(void)
{
  DWORD input_mode;
  DWORD output_mode;

  return GetConsoleMode(GetStdHandle(STD_INPUT_HANDLE), &input_mode) != 0 &&
         GetConsoleMode(GetStdHandle(STD_OUTPUT_HANDLE), &output_mode) != 0;
}

#if !defined ITL_TTY_IS_TTY
#define ITL_TTY_IS_TTY() itl_tty_is_tty()
#endif /* ITL_TTY_IS_TTY */

#elif defined ITL_POSIX
#if !defined _DEFAULT_SOURCE
#define _DEFAULT_SOURCE
#endif

#include <poll.h>
#include <sys/ioctl.h>
#include <sys/select.h>
#include <sys/stat.h>
#include <termios.h>
#include <stdio.h>
#include <time.h>
#include <unistd.h>

#define ITL_ISATTY isatty

#define ITL_STDIN  0
#define ITL_STDOUT 1
#define ITL_STDERR 2
#define ITL_FILE   int

#define ITL_FILE_OPEN_FOR_READ(path) open(path, O_RDONLY)
#define ITL_FILE_OPEN_FOR_WRITE(path)                                          \
  open(path, O_WRONLY | O_CREAT | O_TRUNC, S_IRUSR | S_IWUSR)
#define ITL_FILE_OPEN_FOR_APPEND(path)                                         \
  open(path, O_RDWR | O_CREAT | O_APPEND, S_IRUSR | S_IWUSR)
#define ITL_FILE_IS_BAD(file) (file < 0)
#define ITL_FILE_CLOSE        close
#define ITL_FILE_SEEK(file, offset)                                            \
  (lseek(file, (off_t) (offset), SEEK_SET) == (off_t) (offset))
/* Seeks to the end and yields the resulting offset, the file size, or -1. */
#define ITL_FILE_SEEK_END(file) ((long) lseek(file, (off_t) 0, SEEK_END))
#define ITL_FILE_TELL(file)     ((long) lseek(file, (off_t) 0, SEEK_CUR))

#define ITL_WRITE(fd, buf, size) write(fd, buf, (unsigned long) (size))
#define ITL_READ(fd, buf, size)  read(fd, buf, (unsigned long) (size))

/* <https://man7.org/linux/man-pages/man3/termios.3.html> */
#if defined TL_STRING_MAX_LEN
#define ITL_STRING_MAX_LEN TL_STRING_MAX_LEN
#else
#define ITL_STRING_MAX_LEN 4095
#endif

#if !defined ITL_TTY_IS_TTY
#define ITL_TTY_IS_TTY() ITL_ISATTY(STDIN_FILENO)
#endif /* ITL_TTY_IS_TTY */
#endif /* ITL_POSIX */

#if defined TL_DEBUG || defined TL_SEE_BYTES
#include <stdio.h>
#endif /* TL_DEBUG */

#if defined ITL_WIN32
/* Windows can't read arrow keys otherwise */
#define ITL_READ_BYTE_RAW _getch
#else /* ITL_WIN32 */
ITL_DEF int
ITL_READ_BYTE_RAW(void)
{
  unsigned char byte_value;
  return (ITL_READ(ITL_STDIN, &byte_value, 1) != 1) ? -1 : (int) byte_value;
}
#endif

#if defined ITL_DEFAULT_ASSERT
#if defined TL_DEBUG
#define TL_ASSERT(condition)                                                   \
  do {                                                                         \
    if (!(condition)) {                                                        \
      fprintf(stderr, "\n%s:%d: assert fail: %s\n", __FILE__, __LINE__,        \
              #condition);                                                     \
      fflush(stderr);                                                          \
      itl_debug_trap();                                                        \
    }                                                                          \
  } while (0)
#else /* TL_DEBUG */
#define TL_ASSERT(condition)                                                   \
  do {                                                                         \
    if (!(condition)) {                                                        \
      const char *m = "\n" __FILE__ ": assert fail: " #condition "\n";         \
      ITL_WRITE(ITL_STDERR, m, strlen(m));                                     \
      itl_debug_trap();                                                        \
    }                                                                          \
  } while (0)
#endif
#endif /* ITL_DEFAULT_ASSERT */

#if !defined __STDC_VERSION__ || __STDC_VERSION__ < 199409L
#define ITL_C89
#endif /* !__STDC_VERSION__ || __STDC_VERSION__ >= 199409L */

#if defined ITL_C89 && defined __cplusplus
#define ITL_ZERO_INIT                                                          \
  {}
#else
#define ITL_ZERO_INIT {0}
#endif /* ITL_C89 && __cplusplus */

#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <signal.h> /* sig_atomic_t for the terminal resize flag */
#include <stdlib.h>
#include <string.h>

/* The ex substitution matches POSIX basic regular expressions when a regex
   header is available: TL_REGEX_HEADER when the host defines it, and the
   system header on POSIX. Otherwise it matches literal text. */
#if defined TL_REGEX_HEADER
#include TL_REGEX_HEADER
#define ITL_HAS_REGEX
#elif defined ITL_POSIX
#include <regex.h>
#define ITL_HAS_REGEX
#endif

ITL_DEF int
itl_tty_write(const char *data, size_t size)
{
  size_t write_size = size > INT_MAX ? INT_MAX : size;
#if defined ITL_WIN32
  DWORD  written = 0;
  HANDLE output  = GetStdHandle(STD_OUTPUT_HANDLE);

  if (output == NULL || output == INVALID_HANDLE_VALUE ||
      !WriteFile(output, data, (DWORD) write_size, &written, NULL))
  {
    errno = EIO;

    return -1;
  }

  return (int) written;
#else
  return (int) ITL_WRITE(ITL_STDOUT, data, write_size);
#endif
}

ITL_DEF size_t
itl_tty_write_all(const char *data, size_t size)
{
  size_t total_written = 0;

  while (total_written < size) {
    int written = itl_tty_write(data + total_written, size - total_written);

    if (written < 0 && errno == EINTR) continue;
    if (written <= 0) break;
    total_written += (size_t) written;
  }

  return total_written;
}

#define ITL_THREAD_LOCAL __thread
#if defined TL_SHARED_EDITOR_BUFFERS
#define ITL_EDITOR_BUFFER
#else
#define ITL_EDITOR_BUFFER ITL_THREAD_LOCAL
#endif
#define ITL_NO_RETURN            __attribute__((noreturn))
#define ITL_UNREACHABLE_INTRIN() __builtin_unreachable()
#define itl_debug_trap()         __builtin_trap()

#if defined TL_DEBUG
ITL_NO_RETURN ITL_DEF void
itl_unreachable_impl(const char *file, int line, const char *message)
{
  fprintf(stderr, "%s:%d: %s\n", file, line, message);
  fflush(stderr);
  ITL_UNREACHABLE_INTRIN();
}
#define ITL_UNREACHABLE()                                                      \
  itl_unreachable_impl(__FILE__, __LINE__, "unreachable fail")
#else /* TL_DEBUG */
#define ITL_UNREACHABLE() ITL_UNREACHABLE_INTRIN()
#endif

#if defined TL_DEBUG
#define ITL_TRACELN(...) fprintf(stderr, "\n[TRACE] " __VA_ARGS__)
#else /* TL_DEBUG */
#if defined ITL_C89
ITL_DEF inline void
itl_do_nothing()
{}
#define ITL_TRACELN(...) itl_do_nothing()
#else                    /* ITL_C89 */
#define ITL_TRACELN(...) /* nothing */
#endif
#endif

#define ITL_MAX(i, j) (((i) > (j)) ? (i) : (j))
#define ITL_MIN(i, j) (((i) < (j)) ? (i) : (j))

#define ITL_TRY(expr, catch_)                                                  \
  do {                                                                         \
    if (!(expr)) {                                                             \
      ITL_TRACELN("\n%s:%d: try fail: %s\n", __FILE__, __LINE__, #expr);       \
      catch_;                                                                  \
    }                                                                          \
  } while (0)

#define ITL_PTR_ASSIGN(p, val)                                                 \
  do {                                                                         \
    if ((p) != NULL) {                                                         \
      *(p) = val;                                                              \
    }                                                                          \
  } while (0)

ITL_DEF ITL_THREAD_LOCAL bool itl_g_is_active        = false;
ITL_DEF ITL_THREAD_LOCAL bool itl_g_entered_raw_mode = false;

/* The layout of tl_set_full_screen. */
ITL_DEF ITL_THREAD_LOCAL bool itl_g_full_screen = false;

/* SGR button, drag and wheel reports. Only completion needs hover. */
#define ITL_MOUSE_ON  "\x1b[?1000h\x1b[?1002h\x1b[?1006h"
#define ITL_MOUSE_OFF "\x1b[?1006l\x1b[?1002l\x1b[?1000l"
#define ITL_MOUSE_HOVER_ON  "\x1b[?1003h"
#define ITL_MOUSE_HOVER_OFF "\x1b[?1003l"

typedef enum {
  ITL_MOUSE_CONTEXT_OFF,
  ITL_MOUSE_CONTEXT_PROMPT,
  ITL_MOUSE_CONTEXT_MENU
} itl_mouse_context;

ITL_DEF ITL_THREAD_LOCAL bool itl_g_prompt_mouse_is_active = false;
ITL_DEF ITL_THREAD_LOCAL bool itl_g_menu_mouse_is_active   = false;
ITL_DEF ITL_THREAD_LOCAL itl_mouse_context itl_g_mouse_context =
    ITL_MOUSE_CONTEXT_OFF;
/* CPR has no request ID. Keep at most one outstanding, even across context
   switches. A superseded reply is drained, never applied to a new frame. */
ITL_DEF ITL_THREAD_LOCAL bool itl_g_mouse_cpr_is_pending = false;
ITL_DEF ITL_THREAD_LOCAL bool itl_g_mouse_cpr_is_stale   = false;
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_mouse_caret_row  = 0;
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_mouse_frame_rows = 0;

ITL_DEF void
itl_mouse_forget_frame(void)
{
  itl_g_mouse_caret_row = 0;
  itl_g_mouse_frame_rows = 0;
  itl_g_mouse_cpr_is_stale = itl_g_mouse_cpr_is_pending;
}

ITL_DEF int
itl_term_supports_decorations(void);

ITL_DEF void
itl_set_mouse_context(itl_mouse_context context)
{
  /* _getch does not use the POSIX queue that demultiplexes cursor replies. */
#if defined ITL_WIN32
  context = ITL_MOUSE_CONTEXT_OFF;
#endif
  if (!itl_g_entered_raw_mode || itl_g_full_screen ||
      (context == ITL_MOUSE_CONTEXT_PROMPT && !itl_g_prompt_mouse_is_active) ||
      (context != ITL_MOUSE_CONTEXT_OFF && !itl_term_supports_decorations()))
    context = ITL_MOUSE_CONTEXT_OFF;

  if (context == itl_g_mouse_context) return;
  itl_mouse_forget_frame();
  if (itl_g_menu_mouse_is_active)
    (void) itl_tty_write_all(ITL_MOUSE_HOVER_OFF, sizeof(ITL_MOUSE_HOVER_OFF) - 1);
  if (context == ITL_MOUSE_CONTEXT_OFF) {
    (void) itl_tty_write_all(ITL_MOUSE_OFF, sizeof(ITL_MOUSE_OFF) - 1);
  } else {
    /* Restore base tracking after resetting 1003. Some terminals keep only
       one mode; others (notably Termux) implement 1000 but not 1003. */
    (void) itl_tty_write_all(ITL_MOUSE_ON, sizeof(ITL_MOUSE_ON) - 1);
    if (context == ITL_MOUSE_CONTEXT_MENU)
      (void) itl_tty_write_all(ITL_MOUSE_HOVER_ON, sizeof(ITL_MOUSE_HOVER_ON) - 1);
  }
  itl_g_mouse_context = context;
  itl_g_menu_mouse_is_active = context == ITL_MOUSE_CONTEXT_MENU;
}

/* Set while the host lets the interrupt key raise a signal, so raw mode entered
   again meanwhile, such as after a program run in the middle, keeps it. */
ITL_DEF ITL_THREAD_LOCAL bool itl_g_signal_keys_enabled = false;
#if defined ITL_WIN32
ITL_DEF ITL_THREAD_LOCAL DWORD itl_g_original_tty_in_mode   = 0;
ITL_DEF ITL_THREAD_LOCAL DWORD itl_g_original_tty_out_mode  = 0;
ITL_DEF ITL_THREAD_LOCAL UINT  itl_g_original_tty_cp        = 0;
ITL_DEF ITL_THREAD_LOCAL UINT  itl_g_original_tty_output_cp = 0;
ITL_DEF ITL_THREAD_LOCAL int   itl_g_original_mode          = 0;
#elif defined ITL_POSIX
ITL_DEF ITL_THREAD_LOCAL struct termios itl_g_original_tty_mode = ITL_ZERO_INIT;
#endif /* ITL_POSIX */

ITL_DEF bool
itl_enter_raw_mode_impl(void)
{
#if defined ITL_WIN32
  int    mode        = 0;
  UINT   codepage    = 0;
  DWORD  tty_in_mode = 0, tty_out_mode = 0;
  HANDLE stdin_handle = NULL, stdout_handle = NULL;

  stdin_handle = GetStdHandle(STD_INPUT_HANDLE);
  ITL_TRY(stdin_handle != INVALID_HANDLE_VALUE, return false);
  stdout_handle = GetStdHandle(STD_OUTPUT_HANDLE);
  ITL_TRY(stdout_handle != INVALID_HANDLE_VALUE, return false);

  ITL_TRY(GetConsoleMode(stdout_handle, &tty_out_mode), return false);
  ITL_TRY(GetConsoleMode(stdin_handle, &tty_in_mode), return false);

  itl_g_original_tty_in_mode = tty_in_mode;
  /* Raw input disables every cooked-mode and event source flag, the same full
     reset the previous code did, so echo, line input, mouse, window, and
     quick-edit events are all off. */
  tty_in_mode = (DWORD) 0;
#if defined ENABLE_VIRTUAL_TERMINAL_INPUT
  /* Virtual terminal input makes the console deliver special keys as the escape
     sequences the input parser already decodes. */
  tty_in_mode |= (DWORD) ENABLE_VIRTUAL_TERMINAL_INPUT;
#endif

  itl_g_original_tty_out_mode = tty_out_mode;
  tty_out_mode                = (DWORD) ENABLE_PROCESSED_OUTPUT |
                                ENABLE_VIRTUAL_TERMINAL_PROCESSING |
                                DISABLE_NEWLINE_AUTO_RETURN;

  ITL_TRY(SetConsoleMode(stdin_handle, tty_in_mode), return false);
  ITL_TRY(SetConsoleMode(stdout_handle, tty_out_mode), return false);

  codepage = GetConsoleCP();
  ITL_TRY(codepage != 0, return false);

  itl_g_original_tty_cp = codepage;
  ITL_TRY(SetConsoleCP(CP_UTF8), return false);

  /* The editor draws UTF-8, so the output code page follows the input one
     while raw mode is active and is restored for the programs run between
     prompts. */
  codepage = GetConsoleOutputCP();
  ITL_TRY(codepage != 0, return false);

  itl_g_original_tty_output_cp = codepage;
  ITL_TRY(SetConsoleOutputCP(CP_UTF8), return false);

  mode = _setmode(STDIN_FILENO, _O_BINARY);
  ITL_TRY(mode != -1, return false);

  itl_g_original_mode = mode;
#elif defined ITL_POSIX
  struct termios term;
  ITL_TRY(tcgetattr(STDIN_FILENO, &term) == 0, return false);

  itl_g_original_tty_mode = term;
  cfmakeraw(&term);
  term.c_oflag = OPOST | ONLCR;
  if (itl_g_signal_keys_enabled) {
    term.c_lflag |= (tcflag_t) ISIG;
  }

  /* TCSADRAIN keeps the pty's queued input, so a command typed ahead while
     the previous one ran, or sent by tmux before the shell finished
     starting, is read at the prompt. TCSAFLUSH would discard that
     type-ahead. */
  ITL_TRY(tcsetattr(STDIN_FILENO, TCSADRAIN, &term) == 0, return false);
#endif /* ITL_POSIX */
  return true;
}

ITL_DEF bool
itl_exit_raw_mode_impl(void)
{
#if defined ITL_WIN32
  bool   did_something_fail = false;
  HANDLE stdin_handle = NULL, stdout_handle = NULL;

  stdin_handle = GetStdHandle(STD_INPUT_HANDLE);
  ITL_TRY(stdin_handle != INVALID_HANDLE_VALUE, did_something_fail = true);

  stdout_handle = GetStdHandle(STD_OUTPUT_HANDLE);
  ITL_TRY(stdout_handle != INVALID_HANDLE_VALUE, did_something_fail = true);

  if (stdin_handle != INVALID_HANDLE_VALUE && itl_g_original_tty_in_mode != 0) {
    ITL_TRY(SetConsoleMode(stdin_handle, itl_g_original_tty_in_mode),
            did_something_fail = true);
  }
  if (stdout_handle != INVALID_HANDLE_VALUE && itl_g_original_tty_out_mode != 0)
  {
    ITL_TRY(SetConsoleMode(stdout_handle, itl_g_original_tty_out_mode),
            did_something_fail = true);
  }
  if (itl_g_original_tty_cp != 0) {
    ITL_TRY(SetConsoleCP(itl_g_original_tty_cp), did_something_fail = true);
  }
  if (itl_g_original_tty_output_cp != 0) {
    ITL_TRY(SetConsoleOutputCP(itl_g_original_tty_output_cp),
            did_something_fail = true);
  }
  if (itl_g_original_mode != 0) {
    ITL_TRY(_setmode(STDIN_FILENO, itl_g_original_mode) != -1,
            did_something_fail = true);
  }

  return !did_something_fail;
#elif defined ITL_POSIX
  struct termios zeroed_termios = ITL_ZERO_INIT;

  if (memcmp(&itl_g_original_tty_mode, &zeroed_termios,
             sizeof(struct termios)) != 0)
  {
    /* The same TCSADRAIN as the enter side, so bytes typed during the last
       edit survive into the command about to read them. */
    ITL_TRY(tcsetattr(STDIN_FILENO, TCSADRAIN, &itl_g_original_tty_mode) == 0,
            return false);
  }

  return true;
#endif /* ITL_POSIX */
}

#define ITL_VI_CURSOR_DEFAULT_SHAPE   0
#define ITL_VI_CURSOR_BLOCK_SHAPE     2
#define ITL_VI_CURSOR_UNDERLINE_SHAPE 4
#define ITL_VI_CURSOR_BAR_SHAPE       6

ITL_DEF ITL_THREAD_LOCAL int itl_g_vi_cursor_shape =
    ITL_VI_CURSOR_DEFAULT_SHAPE;

/* Request xterm level 1 and push kitty disambiguation plus alternate keys. */
#define ITL_EXTENDED_KEYS_ON  "\x1b[>4;1m\x1b[>5u"
#define ITL_EXTENDED_KEYS_OFF "\x1b[<u\x1b[>4m"

ITL_DEF ITL_THREAD_LOCAL bool itl_g_extended_keys_enabled = false;
#if defined ITL_POSIX
ITL_DEF ITL_THREAD_LOCAL bool itl_g_extended_keys_active = false;
#endif /* ITL_POSIX */

ITL_DEF void
itl_set_extended_keys_active(bool should_be_active)
{
#if defined ITL_POSIX
  if (should_be_active == itl_g_extended_keys_active) {
    return;
  }

  if (should_be_active) {
    ITL_TRY(itl_tty_write(ITL_EXTENDED_KEYS_ON,
                          sizeof(ITL_EXTENDED_KEYS_ON) - 1) != -1,
            return);
  } else {
    ITL_TRY(itl_tty_write(ITL_EXTENDED_KEYS_OFF,
                          sizeof(ITL_EXTENDED_KEYS_OFF) - 1) != -1,
            {});
  }
  itl_g_extended_keys_active = should_be_active;
#else
  (void) should_be_active;
#endif /* ITL_POSIX */
}

TL_DEF tl_status_code
tl_enter_raw_mode(void)
{
  if (itl_g_entered_raw_mode && tl_exit_raw_mode() != TL_SUCCESS) {
    return TL_ERROR;
  }

  ITL_TRY(ITL_TTY_IS_TTY(), return TL_ERROR);

  ITL_TRY(itl_enter_raw_mode_impl(), {
    itl_exit_raw_mode_impl();
    return TL_ERROR;
  });

  itl_g_entered_raw_mode = true;

#if defined ITL_POSIX
  /* Ask the terminal to wrap pasted text in markers so a multiline paste does
     not submit. Only the POSIX parser decodes the markers, so on Windows the
     request would leak the bracket bytes as text. This is non-fatal when the
     terminal ignores it. */
  ITL_TRY(itl_tty_write("\x1b[?2004h", 8) != -1, {});
#endif
  itl_set_extended_keys_active(itl_g_extended_keys_enabled &&
                               !itl_g_signal_keys_enabled);
  itl_set_mouse_context(ITL_MOUSE_CONTEXT_PROMPT);

  return TL_SUCCESS;
}

TL_DEF tl_status_code
tl_exit_raw_mode(void)
{
  bool did_restore_mode;

  ITL_TRY(itl_g_entered_raw_mode, return TL_SUCCESS);

  ITL_TRY(ITL_TTY_IS_TTY(), return TL_ERROR);

  /* The terminal requests are withdrawn even when the mode cannot be restored,
     so a failed exit leaves no key reporting behind for the next program. */
  itl_set_mouse_context(ITL_MOUSE_CONTEXT_OFF);
  did_restore_mode = itl_exit_raw_mode_impl();

#if defined ITL_POSIX
  ITL_TRY(itl_tty_write("\x1b[?2004l", 8) != -1, {});
#endif
  itl_set_extended_keys_active(false);

  if (itl_g_vi_cursor_shape != ITL_VI_CURSOR_DEFAULT_SHAPE) {
    ITL_TRY(itl_tty_write("\x1b[0 q", 5) != -1, {});
    itl_g_vi_cursor_shape = ITL_VI_CURSOR_DEFAULT_SHAPE;
  }

  ITL_TRY(did_restore_mode, return TL_ERROR);

  itl_g_entered_raw_mode = false;

  return TL_SUCCESS;
}

TL_DEF void
tl_restore_terminal_for_exit(void)
{
#if defined ITL_POSIX
  static const char withdraw[]       = "\x1b[?2004l" ITL_EXTENDED_KEYS_OFF;
  static const char default_cursor[] = "\x1b[0 q";
  ssize_t           written;

  if (!itl_g_entered_raw_mode) {
    return;
  }

  written = write(STDOUT_FILENO, withdraw, itl_g_extended_keys_active
      ? sizeof(withdraw) - 1 : sizeof("\x1b[?2004l") - 1);
  if (itl_g_menu_mouse_is_active)
    written = write(STDOUT_FILENO, ITL_MOUSE_HOVER_OFF, sizeof(ITL_MOUSE_HOVER_OFF) - 1);
  if (itl_g_mouse_context != ITL_MOUSE_CONTEXT_OFF)
    written = write(STDOUT_FILENO, ITL_MOUSE_OFF, sizeof(ITL_MOUSE_OFF) - 1);
  if (itl_g_full_screen) {
    written = write(STDOUT_FILENO, ITL_MOUSE_OFF, sizeof(ITL_MOUSE_OFF) - 1);
    written = write(STDOUT_FILENO, "\x1b[?1049l", 8);
  }
  if (itl_g_vi_cursor_shape != ITL_VI_CURSOR_DEFAULT_SHAPE) {
    written = write(STDOUT_FILENO, default_cursor, sizeof(default_cursor) - 1);
  }
  (void) written;
  (void) tcsetattr(STDIN_FILENO, TCSANOW, &itl_g_original_tty_mode);
#endif /* ITL_POSIX */
}

/* Holds at most one pushed-back byte, or -1 when empty. The read path drains
   it before the descriptor and the pending probe counts it as input. */
ITL_DEF ITL_THREAD_LOCAL int itl_g_pushback_byte = -1;

/* The rest of an escape sequence already read from the terminal, or the legacy
   bytes that replaced it. The read path drains it after the pushback byte and
   before the descriptor, and the pending probe counts it as input. */
#define ITL_KEY_QUEUE_SIZE 32
ITL_DEF ITL_THREAD_LOCAL uint8_t itl_g_key_queue[ITL_KEY_QUEUE_SIZE];
ITL_DEF ITL_THREAD_LOCAL size_t  itl_g_key_queue_index  = 0;
ITL_DEF ITL_THREAD_LOCAL size_t  itl_g_key_queue_length = 0;

/* A bracketed paste body is text, so its bytes are never translated. */
ITL_DEF ITL_THREAD_LOCAL bool itl_g_is_reading_paste = false;

/* Returns true when the terminal has a byte to read without blocking. */
ITL_DEF bool
itl_tty_input_is_pending(void)
{
#if defined ITL_WIN32
  return _kbhit() != 0;
#elif defined __APPLE__
  /* On Darwin, poll reports POLLNVAL for /dev/tty even when read works. */
  fd_set         readable;
  struct timeval timeout = ITL_ZERO_INIT;

  FD_ZERO(&readable);
  FD_SET(STDIN_FILENO, &readable);
  return select(STDIN_FILENO + 1, &readable, NULL, NULL, &timeout) > 0;
#else
  struct pollfd pfd;
  pfd.fd      = STDIN_FILENO;
  pfd.events  = POLLIN;
  pfd.revents = 0;
  return poll(&pfd, 1, 0) > 0;
#endif /* ITL_WIN32 */
}

ITL_DEF bool
itl_read_tty_byte(uint8_t *buffer)
{
  int byte;
#if defined ITL_POSIX
  /* Retry across signals so a delivered SIGWINCH or SIGCONT does not abort
     input. Catch real `read()` errors. `_getch()` on Windows has no error
     return. */
  do {
    errno = 0;
    byte  = ITL_READ_BYTE_RAW();
  } while (byte == -1 && errno == EINTR);
  ITL_TRY(byte != -1, return false);
#else  /* ITL_POSIX */
  byte = ITL_READ_BYTE_RAW();
#endif /* ITL_POSIX */
  ITL_PTR_ASSIGN(buffer, (uint8_t) byte);
  return true;
}

#if defined ITL_POSIX
#define ITL_LEGACY_KEY_SIZE 12

ITL_DEF size_t
itl_utf8_encode_codepoint(uint32_t codepoint, uint8_t *out)
{
  if (codepoint < 0x80) {
    out[0] = (uint8_t) codepoint;
    return 1;
  }
  if (codepoint < 0x800) {
    out[0] = (uint8_t) (0xC0 | (codepoint >> 6));
    out[1] = (uint8_t) (0x80 | (codepoint & 0x3F));
    return 2;
  }
  if (codepoint < 0x10000) {
    out[0] = (uint8_t) (0xE0 | (codepoint >> 12));
    out[1] = (uint8_t) (0x80 | ((codepoint >> 6) & 0x3F));
    out[2] = (uint8_t) (0x80 | (codepoint & 0x3F));
    return 3;
  }
  out[0] = (uint8_t) (0xF0 | (codepoint >> 18));
  out[1] = (uint8_t) (0x80 | ((codepoint >> 12) & 0x3F));
  out[2] = (uint8_t) (0x80 | ((codepoint >> 6) & 0x3F));
  out[3] = (uint8_t) (0x80 | (codepoint & 0x3F));
  return 4;
}

/* The byte a legacy terminal sends for Ctrl with a character, or -1 when the
   pair has none. These are the xterm and kitty tables. */
ITL_DEF int
itl_legacy_ctrl_byte(uint32_t key)
{
  if ((key >= 'a' && key <= 'z') || (key >= 'A' && key <= 'Z')) {
    return (int) (key & 0x1F);
  }

  switch (key) {
  case ' ':
  case '@':
  case '2':  return 0;
  case '[':
  case '3':  return 27;
  case '\\':
  case '4':  return 28;
  case ']':
  case '5':  return 29;
  case '^':
  case '~':
  case '6':  return 30;
  case '_':
  case '/':
  case '7':  return 31;
  case '?':
  case '8':  return 127;
  }

  return -1;
}

/* Whether Ctrl-I stays apart from TAB, as in vi insert mode of the
   full-screen layout, where it shows the hint under the caret. A terminal
   that cannot tell the two apart sends TAB for both. */
ITL_DEF ITL_THREAD_LOCAL bool itl_g_should_keep_ctrl_i = false;

#if defined ITL_POSIX
/* The TAB menu distinguishes Ctrl-Enter and Ctrl-Tab from their legacy keys. */
ITL_DEF ITL_THREAD_LOCAL bool itl_g_keep_menu_modifiers = false;
#endif

/* The legacy bytes for a key the kitty keyboard protocol reports as CSI code ;
   modifier u, or xterm's modifyOtherKeys as CSI 27 ; modifier ; code ~. The
   modifier is one plus a bit set of shift 1, alt 2, ctrl 4, super 8, hyper 16,
   meta 32, and the lock bits 64 and 128, which are ignored. Kitty reports the
   unshifted key, so a shifted key comes from shifted_code, the case of a
   letter, or the US layout. Returns the byte count written to out, or 0 when
   the key has no legacy form of its own, such as Ctrl-Shift-Z, or would read
   as the start of another sequence, such as Alt-[. The sequence is then left
   to the key parser. */
ITL_DEF size_t
itl_legacy_key_bytes(uint32_t code,
                     uint32_t shifted_code,
                     unsigned modifier,
                     uint8_t *out)
{
  static const char        unshifted_keys[] = "`1234567890-=[]\\;',./";
  static const char        shifted_keys[]   = "~!@#$%^&*()_+{}|:\"<>?";
  static const char        keypad_text[]    = "0123456789./*-+\r=,";
  static const char *const keypad_moves[]   = {"D", "C", "A",  "B",  "5~", "6~",
                                               "H", "F", "2~", "3~", "E"};
  unsigned                 bits             = (modifier > 0) ? modifier - 1 : 0;
  uint32_t                 key              = code;
  size_t                   length           = 0;
  bool                     is_shift, is_alt, is_ctrl;
  int                      ctrl_byte;

  if ((bits & 32u) != 0) {
    bits |= 2u;
  }
  if ((bits & (8u | 16u)) != 0) {
    return 0;
  }
  bits &= 7u;
  is_shift = (bits & 1u) != 0;
  is_alt   = (bits & 2u) != 0;
  is_ctrl  = (bits & 4u) != 0;

  if (itl_g_should_keep_ctrl_i && bits == 4u && key == 'i') {
    return 0;
  }

  /* Kitty reports the keypad apart from the main keys. Its text keys read as
     their characters and its moves as the main moves. */
  if (key >= 57399 && key < 57399 + sizeof(keypad_text) - 1) {
    key = (uint8_t) keypad_text[key - 57399];
  } else if (key >= 57417 &&
             key < 57417 + sizeof(keypad_moves) / sizeof(*keypad_moves))
  {
    const char *move        = keypad_moves[key - 57417];
    size_t      move_length = strlen(move);

    out[length++] = 0x1B;
    out[length++] = '[';
    if (move_length == 1 && bits != 0) {
      out[length++] = '1';
    }
    if (move_length == 2) {
      out[length++] = (uint8_t) move[0];
    }
    if (bits != 0) {
      out[length++] = ';';
      out[length++] = (uint8_t) ('1' + bits);
    }
    out[length++] = (uint8_t) move[move_length - 1];
    return length;
  }

  if (itl_g_keep_menu_modifiers && bits == 4u && (key == 13 || key == 9)) {
    return 0;
  }

  switch (key) {
  case 27:
  case 13:
    if (is_alt) {
      out[length++] = 0x1B;
    }
    out[length++] = (uint8_t) key;
    return length;

  case 9:
    if (is_shift) {
      memcpy(out, "\x1b[Z", 3);
      return 3;
    }
    if (is_alt) {
      out[length++] = 0x1B;
    }
    out[length++] = 9;
    return length;

  case 8:
  case 127:
    if (is_alt) {
      out[length++] = 0x1B;
      out[length++] = (key == 8 || is_ctrl) ? 8 : 127;
      return length;
    }
    /* Legacy Ctrl-Backspace is Ctrl-W, which the decoder reads as the same
       backward word erase. */
    out[length++] = (is_ctrl && key == 127) ? 23 : key == 8 ? 8 : 127;
    return length;
  }

  if (key < 32 || (key >= 127 && key < 160) || key > 0x10FFFF ||
      (key >= 0xD800 && key < 0xE000) || (key >= 57344 && key < 63744))
  {
    return 0;
  }

  if (is_shift) {
    const char *unshifted =
        (key < 128) ? strchr(unshifted_keys, (int) key) : NULL;

    if (shifted_code >= 32 && shifted_code <= 0x10FFFF) {
      key = shifted_code;
    } else if (key >= 'a' && key <= 'z') {
      key -= 'a' - 'A';
    } else if (unshifted != NULL) {
      key = (uint8_t) shifted_keys[unshifted - unshifted_keys];
    }
  }

  if (is_alt) {
    out[length++] = 0x1B;
  }

  if (is_ctrl) {
    ctrl_byte = itl_legacy_ctrl_byte(key);
    if (key == 'Z' || ctrl_byte < 0) {
      return 0;
    }
    out[length++] = (uint8_t) ctrl_byte;
    return length;
  }

  if (is_alt && (key == '[' || key == 'O')) {
    return 0;
  }

  return length + itl_utf8_encode_codepoint(key, out + length);
}

ITL_DEF int
itl_alt_key(uint8_t byte);
ITL_DEF int
itl_esc_parse_modified_key(unsigned code, unsigned modifier);

/* A Ctrl byte may also be a chord prefix or a command in a modal reader. */
ITL_DEF bool
itl_has_shortcut_bytes(const uint8_t *bytes, size_t count)
{
  if (count == 0) return false;
  if (count == 1) {
    /* These C0 bytes have no editor or chord binding. */
    return bytes[0] != 15 && bytes[0] != 17 && bytes[0] != 28 && bytes[0] != 29;
  }
  if (bytes[0] != 27) return true;
  return count == 2 && itl_alt_key(bytes[1]) != (TL_KEY_CHAR | TL_MOD_ALT);
}

#define ITL_CSI_FIELD_MAX 3

/* Decodes the parameters and final byte of a CSI sequence into the legacy
   bytes of the key it reports, returning 0 for any sequence that is not a
   key in the kitty or the modifyOtherKeys form. */
ITL_DEF size_t
itl_legacy_csi_key_bytes(const uint8_t *sequence, size_t size, uint8_t *out)
{
  uint32_t fields[ITL_CSI_FIELD_MAX][ITL_CSI_FIELD_MAX] = {{0}};
  size_t   field = 0, part = 0, i;
  uint8_t  final_byte;

  if (size < 2 || sequence[0] < '0' || sequence[0] > '9') {
    return 0;
  }
  final_byte = sequence[size - 1];

  for (i = 0; i + 1 < size; ++i) {
    uint8_t byte = sequence[i];

    if (byte >= '0' && byte <= '9') {
      if (fields[field][part] > 0x10FFFF) {
        return 0;
      }
      fields[field][part] = fields[field][part] * 10 + (uint32_t) (byte - '0');
    } else if (byte == ';' && field + 1 < ITL_CSI_FIELD_MAX) {
      field += 1;
      part = 0;
    } else if (byte == ':' && part + 1 < ITL_CSI_FIELD_MAX) {
      part += 1;
    } else {
      return 0;
    }
  }

  if (final_byte == 'u') {
    if (fields[1][1] == 3) {
      return 0;
    }
    unsigned modifier = (unsigned) fields[1][0];
    unsigned bits     = modifier > 0 ? modifier - 1 : 0;
    uint32_t code     = fields[0][0];
    uint32_t base     = fields[0][2];
    size_t count = itl_legacy_key_bytes(code, fields[0][1], modifier, out);
    if (base < 32 || base >= 127 || base == code || code < 32 ||
        (code >= 57344 && code < 63744) || (bits & (2u | 4u | 32u)) == 0 ||
        (bits & ~(1u | 2u | 4u | 32u | 64u | 128u)) != 0 ||
        fields[2][0] != 0 || itl_has_shortcut_bytes(out, count))
    {
      return count;
    }
    if (count == 0) {
      int active = itl_esc_parse_modified_key(code, modifier);
      if (active != TL_KEY_UNKN && active != (TL_KEY_CHAR | TL_MOD_ALT))
        return 0;
    }

    uint8_t fallback[ITL_LEGACY_KEY_SIZE];
    size_t size = itl_legacy_key_bytes(base, 0, modifier, fallback);
    if (itl_has_shortcut_bytes(fallback, size)) {
      memcpy(out, fallback, size);
      return size;
    }
    /* Keys without legacy bytes (e.g. Ctrl-Shift-Z) stay CSI u for the
       normal key parser, with the resolved shortcut in the primary field. */
    if (size == 0 && itl_esc_parse_modified_key(base, modifier) != TL_KEY_UNKN) {
      return (size_t) snprintf((char *) out, ITL_LEGACY_KEY_SIZE,
                               "\x1b[%u;%uu", (unsigned) base, modifier);
    }
    return count;
  }
  if (final_byte == '~' && fields[0][0] == 27 && fields[0][1] == 0 &&
      field == 2)
  {
    return itl_legacy_key_bytes(fields[2][0], fields[2][0],
                                (unsigned) fields[1][0], out);
  }

  return 0;
}

/* Takes what follows an ESC from the terminal into the key queue. A key that
   the kitty keyboard protocol or modifyOtherKeys reports in a form of its own
   is replaced by the bytes a legacy terminal sends for it, so every reader of
   keys, from the parser to the vi, menu, and search loops, sees one encoding.
   Any other sequence is queued as it arrived. A lone ESC queues nothing. */
ITL_DEF void
itl_queue_escape_tail(uint8_t *first_byte)
{
  uint8_t legacy[ITL_LEGACY_KEY_SIZE];
  size_t  length = 0, legacy_length;
  uint8_t byte;

  itl_g_key_queue_index  = 0;
  itl_g_key_queue_length = 0;
  if (itl_g_is_reading_paste || !itl_tty_input_is_pending() ||
      !itl_read_tty_byte(&byte))
  {
    return;
  }

  itl_g_key_queue[length++] = byte;
  if (byte == '[') {
    while (length < ITL_KEY_QUEUE_SIZE && itl_read_tty_byte(&byte)) {
      itl_g_key_queue[length++] = byte;
      if (byte < 0x20 || byte >= 0x40) {
        break;
      }
    }

    legacy_length =
        itl_legacy_csi_key_bytes(itl_g_key_queue + 1, length - 1, legacy);
    if (legacy_length > 0) {
      *first_byte = legacy[0];
      memcpy(itl_g_key_queue, legacy + 1, legacy_length - 1);
      length = legacy_length - 1;
    }
  }

  itl_g_key_queue_length = length;
}

ITL_DEF void
itl_mouse_receive_cpr(size_t row, size_t column);

/* Inspect only a sequence the normal input decoder already collected. */
ITL_DEF bool
itl_mouse_take_queued_cpr(void)
{
  const uint8_t *q = itl_g_key_queue;
  size_t n = itl_g_key_queue_length, i = 1;
  unsigned row = 0, col = 0;
  if (!itl_g_mouse_cpr_is_pending || n < 5 || q[0] != '[' || q[n-1] != 'R')
    return false;
  while (i < n && q[i] >= '0' && q[i] <= '9' && row <= 65535u)
    row = row * 10 + (unsigned)(q[i++] - '0');
  if (i >= n || q[i++] != ';') return false;
  while (i < n && q[i] >= '0' && q[i] <= '9' && col <= 65535u)
    col = col * 10 + (unsigned)(q[i++] - '0');
  if (i != n-1 || row == 0 || col == 0) return false;
  itl_g_key_queue_length = 0;
  itl_mouse_receive_cpr(row, col);
  return true;
}
#endif /* ITL_POSIX */

/* -1 for EOF/error, 0 for a consumed terminal reply, 1 for a key byte. */
ITL_DEF int
itl_read_input_event(uint8_t *buffer)
{
  uint8_t byte;
  if (itl_g_pushback_byte != -1) {
    ITL_PTR_ASSIGN(buffer, (uint8_t) itl_g_pushback_byte);
    itl_g_pushback_byte = -1;
    return true;
  }
  if (itl_g_key_queue_index < itl_g_key_queue_length) {
    ITL_PTR_ASSIGN(buffer, itl_g_key_queue[itl_g_key_queue_index]);
    itl_g_key_queue_index += 1;
    return true;
  }

  ITL_TRY(itl_read_tty_byte(&byte), return -1);
#if defined ITL_POSIX
  if (byte == 0x1B) {
    itl_queue_escape_tail(&byte);
    if (byte == 27 && !itl_g_is_reading_paste && itl_mouse_take_queued_cpr())
      return 0;
  }
#endif /* ITL_POSIX */
  ITL_PTR_ASSIGN(buffer, byte);
  return true;
}

ITL_DEF bool
ITL_READ_BYTE(uint8_t *buffer)
{
  int result;
  do {
    result = itl_read_input_event(buffer);
  } while (result == 0);
  return result > 0;
}

#define ITL_TRY_READ_BYTE(buffer, expr) ITL_TRY(ITL_READ_BYTE(buffer), expr)

/* Returns true when a byte is already available without blocking, so the
   key wait loop skips its sleep when input is ready. */
ITL_DEF bool
itl_input_is_pending(void)
{
  if (itl_g_pushback_byte != -1 ||
      itl_g_key_queue_index < itl_g_key_queue_length)
  {
    return true;
  }

  return itl_tty_input_is_pending();
}

#if defined ITL_POSIX
ITL_DEF bool
itl_block_input_wake_signals(sigset_t *previous_signals)
{
  sigset_t blocked_signals;

  sigemptyset(&blocked_signals);
  sigaddset(&blocked_signals, SIGWINCH);
  sigaddset(&blocked_signals, SIGCHLD);
  return sigprocmask(SIG_BLOCK, &blocked_signals, previous_signals) == 0;
}

ITL_DEF bool
itl_restore_input_wake_signals(const sigset_t *previous_signals)
{
  return sigprocmask(SIG_SETMASK, previous_signals, NULL) == 0;
}

/* Waits for input or a wake signal, and for at most timeout_ms when it is not
   negative. Returns 0 when the timeout passed with nothing to read, 1 on input
   or a signal, and -1 on an error. */
ITL_DEF int
itl_wait_for_input_until(const sigset_t *previous_signals, int timeout_ms)
{
  fd_set          readable;
  struct timespec timeout;
  int             result;

  FD_ZERO(&readable);
  FD_SET(STDIN_FILENO, &readable);
  timeout.tv_sec  = timeout_ms / 1000;
  timeout.tv_nsec = (long) (timeout_ms % 1000) * 1000000L;
  result          = pselect(STDIN_FILENO + 1, &readable, NULL, NULL,
                            timeout_ms < 0 ? NULL : &timeout, previous_signals);
  if (result == 0) {
    return 0;
  }
  return result > 0 || errno == EINTR ? 1 : -1;
}
#endif /* ITL_POSIX */

/* A clock for the idle delay that never steps backwards. */
ITL_DEF uint64_t
itl_monotonic_ms(void)
{
#if defined ITL_WIN32
  return (uint64_t) GetTickCount64();
#else  /* ITL_WIN32 */
  struct timespec now;
  if (clock_gettime(CLOCK_MONOTONIC, &now) != 0) {
    return 0;
  }
  return (uint64_t) now.tv_sec * 1000u + (uint64_t) now.tv_nsec / 1000000u;
#endif /* ITL_WIN32 */
}

ITL_DEF volatile sig_atomic_t itl_g_tty_changed_size = 1;

/* True until the first render of an input session. The first render has no
   previous block on screen to reflow, so it must draw in place rather than
   moving up and clearing as a resize would. */
ITL_DEF ITL_THREAD_LOCAL bool itl_g_tty_first_render = true;

#if defined ITL_SUSPEND
#if defined ITL_POSIX
ITL_DEF void
itl_raise_suspend(void)
{
  /* Leave raw mode, stop, and resume here when continued. raise() returns only
     after SIGCONT, so raw mode is restored in normal context without a handler
     calling unsafe terminal functions. */
  if (itl_g_full_screen) {
    ITL_TRY(itl_tty_write(ITL_MOUSE_OFF, sizeof(ITL_MOUSE_OFF) - 1) != -1, {});
  }
  tl_exit_raw_mode();
  raise(SIGTSTP);
  tl_enter_raw_mode();
  if (itl_g_full_screen) {
    ITL_TRY(itl_tty_write(ITL_MOUSE_ON, sizeof(ITL_MOUSE_ON) - 1) != -1, {});
  }
  itl_g_tty_changed_size = 1;
}

#else /* ITL_POSIX */
ITL_NO_RETURN ITL_DEF void
itl_raise_suspend(void)
{
  tl_exit();
  exit(0);
}
#endif
#endif /* ITL_SUSPEND */

ITL_DEF ITL_THREAD_LOCAL size_t itl_g_alloc_count = 0;
/* The longest line in bytes the editor holds. The host may raise it above
   ITL_STRING_MAX_LEN for a long document, and its output buffer then needs one
   more byte than this. */
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_line_max = ITL_STRING_MAX_LEN;
/* The line, counted from 1, where the next tl_get_input places the caret, or
   0 to place it at the end. */
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_predefined_line = 0;

ITL_DEF void *
itl_malloc(size_t size)
{
  void *allocated;

  TL_ASSERT(size > 0);

  allocated = TL_MALLOC(size);
  itl_g_alloc_count += 1;

  ITL_TRY(allocated != NULL, TL_ABORT());

  return allocated;
}

ITL_DEF void *
itl_realloc(void *block, size_t size)
{
  void *allocated;

  TL_ASSERT(size > 0);

  if (block == NULL) {
    allocated = TL_MALLOC(size);
    itl_g_alloc_count += 1;
  } else {
    allocated = TL_REALLOC(block, size);
  }

  ITL_TRY(allocated != NULL, TL_ABORT());

  return allocated;
}

#if defined TL_DEBUG
#define ITL_FREE(ptr)                                                          \
  do {                                                                         \
    TL_ASSERT((ptr) != NULL);                                                  \
    memset(ptr, 0x7F, sizeof(*ptr));                                           \
    TL_FREE(ptr);                                                              \
    itl_g_alloc_count -= 1;                                                    \
  } while (0)
#else /* TL_DEBUG */
#define ITL_FREE(ptr)                                                          \
  do {                                                                         \
    itl_g_alloc_count -= 1;                                                    \
    TL_FREE(ptr);                                                              \
  } while (0)
#endif

typedef struct itl_utf8 itl_utf8_t;

struct itl_utf8
{
  uint8_t bytes[4];
  uint8_t size;
};

ITL_DEF itl_utf8_t
itl_utf8_new(const uint8_t *bytes, uint8_t size)
{
  itl_utf8_t ch;

  TL_ASSERT(size <= 4);

  memcpy(ch.bytes, bytes, size);
  ch.size = size;

  return ch;
}

ITL_DEF bool
itl_utf8_equal(itl_utf8_t ch1, itl_utf8_t ch2)
{
  TL_ASSERT(ch1.size <= 4 && ch2.size <= 4);

  if (ch1.size != ch2.size ||
      memcmp(ch1.bytes, ch2.bytes, ch1.size * sizeof(uint8_t)) != 0)
  {
    return false;
  }

  return true;
}

ITL_DEF uint8_t
itl_ascii_fold_byte(uint8_t byte)
{
  if (byte >= 'A' && byte <= 'Z') {
    return (uint8_t) (byte - 'A' + 'a');
  }
  return byte;
}

ITL_DEF uint8_t
itl_utf8_width(int byte)
{
  if ((byte & 0x80) == 0)
    return 1;
  else if ((byte & 0xE0) == 0xC0)
    return 2;
  else if ((byte & 0xF0) == 0xE0)
    return 3;
  else if ((byte & 0xF8) == 0xF0)
    return 4;
  else
    return 0; /* invalid character */
}

#define ITL_UTF8_IS_SURROGATE(first_byte, second_byte)                         \
  (((first_byte) == 0xED) && ((second_byte) >= 0xA0 && (second_byte) <= 0xBF))

ITL_DEF const itl_utf8_t itl_replacement_character = {
    {0xEF, 0xBF, 0xBD},
    3
};

ITL_DEF const itl_utf8_t itl_newline_char = {{0x0A}, 1};

#define ITL_LE_IS_NEWLINE(ch)   ((ch).size == 1 && (ch).bytes[0] == 0x0A)
#define ITL_LE_IS_BACKSLASH(ch) ((ch).size == 1 && (ch).bytes[0] == 0x5C)
#define ITL_LE_IS_BLANK(ch)                                                    \
  ((ch).size == 1 && ((ch).bytes[0] == ' ' || (ch).bytes[0] == '\t'))

ITL_DEF itl_utf8_t
itl_utf8_parse(uint8_t first_byte)
{
  uint8_t i, size;
  uint8_t bytes[4];

  if ((size = itl_utf8_width(first_byte)) == 0) { /* invalid character */
    ITL_TRACELN("Invalid UTF-8 sequence '%d'\n", (uint8_t) first_byte);
    return itl_replacement_character;
  }

  bytes[0] = first_byte;

  for (i = 1; i < size; ++i) {
    ITL_TRY_READ_BYTE(&bytes[i], return itl_replacement_character);
    /* Each continuation byte must match the bit pattern 0b10xxxxxx. */
    if ((bytes[i] & 0xC0) != 0x80) {
      ITL_TRACELN("Invalid UTF-8 continuation byte '%02X'\n", bytes[i]);
      return itl_replacement_character;
    }
  }

  /* Codepoints U+D800 to U+DFFF (known as UTF-16 surrogates) are invalid. */
  if (size > 1 && ITL_UTF8_IS_SURROGATE(first_byte, bytes[1])) {
    ITL_TRACELN("Invalid UTF-16 surrogate: '%02X %02X'\n", first_byte,
                bytes[1]);
    return itl_replacement_character;
  }

  /* Overlong forms and codepoints past U+10FFFF are invalid, as in
     itl_string_from_bytes. A line that holds one could not be stored. */
  if ((size == 2 && first_byte < 0xC2) ||
      (first_byte == 0xE0 && bytes[1] < 0xA0) ||
      (first_byte == 0xF0 && bytes[1] < 0x90) || first_byte > 0xF4 ||
      (first_byte == 0xF4 && bytes[1] >= 0x90))
  {
    ITL_TRACELN("Invalid UTF-8 codepoint range: '%02X %02X'\n", first_byte,
                bytes[1]);
    return itl_replacement_character;
  }

#if defined TL_DEBUG
  ITL_TRACELN("utf8 char size: %u\n", size);
  ITL_TRACELN("utf8 char bytes: '");

  for (i = 0; i < size; ++i) {
    ITL_TRACELN("%02X ", bytes[i]);
  }
#endif /* TL_DEBUG */

  return itl_utf8_new(bytes, size);
}

#define ITL_COUNTOF(a) (sizeof(a) / sizeof((a)[0]))

typedef struct itl_cp_interval itl_cp_interval_t;

struct itl_cp_interval
{
  uint32_t first;
  uint32_t last;
};

/* Sorted ranges of zero-width and combining codepoints. An emoji skin tone
   modifier draws on the cell of the emoji before it. */
ITL_DEF const itl_cp_interval_t itl_zero_width_intervals[] = {
    {0x0300,  0x036F },
    {0x0483,  0x0489 },
    {0x0591,  0x05BD },
    {0x0610,  0x061A },
    {0x064B,  0x065F },
    {0x0670,  0x0670 },
    {0x06D6,  0x06DC },
    {0x0E31,  0x0E31 },
    {0x0E34,  0x0E3A },
    {0x200B,  0x200F },
    {0x2060,  0x2064 },
    {0xFE00,  0xFE0F },
    {0xFE20,  0xFE2F },
    {0x1F3FB, 0x1F3FF},
};

/* Sorted ranges of East Asian wide, fullwidth, and common emoji codepoints. */
ITL_DEF const itl_cp_interval_t itl_wide_intervals[] = {
    {0x1100,  0x115F },
    {0x2E80,  0x303E },
    {0x3041,  0x33FF },
    {0x3400,  0x4DBF },
    {0x4E00,  0x9FFF },
    {0xA000,  0xA4CF },
    {0xAC00,  0xD7A3 },
    {0xF900,  0xFAFF },
    {0xFE10,  0xFE19 },
    {0xFE30,  0xFE6F },
    {0xFF00,  0xFF60 },
    {0xFFE0,  0xFFE6 },
    {0x1F300, 0x1FAFF},
    {0x20000, 0x3FFFD},
};

ITL_DEF bool
itl_cp_in_table(uint32_t cp, const itl_cp_interval_t *table, size_t count)
{
  size_t low = 0, high = count;

  while (low < high) {
    size_t mid = low + (high - low) / 2;
    if (cp < table[mid].first) {
      high = mid;
    } else if (cp > table[mid].last) {
      low = mid + 1;
    } else {
      return true;
    }
  }
  return false;
}

ITL_DEF uint32_t
itl_utf8_codepoint(itl_utf8_t ch)
{
  switch (ch.size) {
  case 1: return ch.bytes[0];
  case 2:
    return (uint32_t) (((ch.bytes[0] & 0x1F) << 6) | (ch.bytes[1] & 0x3F));
  case 3:
    return (uint32_t) (((ch.bytes[0] & 0x0F) << 12) |
                       ((ch.bytes[1] & 0x3F) << 6) | (ch.bytes[2] & 0x3F));
  default:
    return (uint32_t) (((ch.bytes[0] & 0x07) << 18) |
                       ((ch.bytes[1] & 0x3F) << 12) |
                       ((ch.bytes[2] & 0x3F) << 6) | (ch.bytes[3] & 0x3F));
  }
}

ITL_DEF bool
itl_utf8_is_plain_ascii(itl_utf8_t ch)
{
  return ch.size == 1 && ch.bytes[0] >= 0x20 && ch.bytes[0] < 0x7F;
}

/* Returns the terminal column width of a character, which is 0, 1, or 2. Tab is
   counted as a single column. A newline is handled by the renderer, not here.
 */
ITL_DEF size_t
itl_char_width(itl_utf8_t ch)
{
  uint32_t cp;

  /* An ASCII rune is answered without a table search. The zero width table
     starts at U+0300 and the wide table at U+1100, so neither can hold one. */
  if (ch.size == 1 && ch.bytes[0] < 0x80) {
    if (ch.bytes[0] == 0x09) {
      return 1;
    }

    if (ch.bytes[0] < 0x20 || ch.bytes[0] == 0x7F) {
      return 0;
    }

    return 1;
  }

  cp = itl_utf8_codepoint(ch);

  if (cp == 0x09) {
    return 1;
  }
  if (cp < 0x20 || (cp >= 0x7F && cp < 0xA0)) {
    return 0;
  }
  if (itl_cp_in_table(cp, itl_zero_width_intervals,
                      ITL_COUNTOF(itl_zero_width_intervals)))
  {
    return 0;
  }
  if (itl_cp_in_table(cp, itl_wide_intervals, ITL_COUNTOF(itl_wide_intervals)))
  {
    return 2;
  }
  return 1;
}

/* A C0 control, DEL, or a C1 control never reaches the terminal raw from
   edited or offered text, since a file name or a description could otherwise
   move the cursor or set the title. It draws as caret notation, such as ^[ for
   ESC and ^? for DEL, or as \x9b for a C1 control. */
ITL_DEF bool
itl_char_has_visible_notation(itl_utf8_t ch)
{
  if (ch.size == 1) {
    return ch.bytes[0] < 0x20 || ch.bytes[0] == 0x7F;
  }

  return ch.size == 2 && ch.bytes[0] == 0xC2 && ch.bytes[1] < 0xA0;
}

#define ITL_CARET_NOTATION_WIDTH 2
#define ITL_HEX_NOTATION_WIDTH   4
#define ITL_TAB_WIDTH            4

/* The columns a character of the edited line takes as drawn. A tab takes
   ITL_TAB_WIDTH columns and a newline is handled by the renderer, so only the
   other controls take their notation width. */
ITL_DEF size_t
itl_char_line_width(itl_utf8_t ch)
{
  if (ch.size == 1 && ch.bytes[0] == 0x09) {
    return ITL_TAB_WIDTH;
  }
  if (ch.size == 1 && ch.bytes[0] == 0x0A) {
    return itl_char_width(ch);
  }

  if (itl_char_has_visible_notation(ch)) {
    return ch.size == 1 ? ITL_CARET_NOTATION_WIDTH : ITL_HEX_NOTATION_WIDTH;
  }

  return itl_char_width(ch);
}

ITL_DEF bool
itl_char_is_zero_width_joiner(itl_utf8_t ch)
{
  return ch.size == 3 && ch.bytes[0] == 0xE2 && ch.bytes[1] == 0x80 &&
         ch.bytes[2] == 0x8D;
}

/* The columns the character at position of the line takes as drawn. The
   character after a zero-width joiner draws on the cell of the emoji before
   the joiner, so a joined sequence takes the width of its first emoji. */
ITL_DEF size_t
itl_line_char_width(const itl_utf8_t *chars, size_t position)
{
  if (position > 0 && chars[position].size > 1 &&
      itl_char_is_zero_width_joiner(chars[position - 1]) &&
      !itl_char_has_visible_notation(chars[position]))
  {
    return 0;
  }

  return itl_char_line_width(chars[position]);
}

/* Decodes the codepoint that starts the text. A false result means the first
   byte begins no valid sequence that fits in byte_length bytes. */
ITL_DEF bool
itl_utf8_decode_at(const char *text, size_t byte_length, itl_utf8_t *ch)
{
  uint8_t rune_width = itl_utf8_width((uint8_t) text[0]);
  uint8_t j;

  if (rune_width == 0 || rune_width > (int) sizeof ch->bytes ||
      (size_t) rune_width > byte_length)
  {
    return false;
  }

  for (j = 1; j < rune_width; ++j) {
    if (((uint8_t) text[j] & 0xC0) != 0x80) {
      return false;
    }
  }

  for (j = 0; j < rune_width; ++j) {
    ch->bytes[j] = (uint8_t) text[j];
  }
  ch->size = rune_width;

  return true;
}

/* The walker consumes at most byte_length bytes and stops at a null byte. */
ITL_DEF size_t
itl_strn_width_walk(const char *cstr,
                    size_t      byte_length,
                    size_t      stop_after,
                    size_t     *out_offset)
{
  size_t width = 0, i = 0;
  bool   is_after_joiner = false;

  if (cstr == NULL) {
    if (out_offset != NULL) {
      *out_offset = 0;
    }
    return 0;
  }

  while (i < byte_length && cstr[i] != '\0') {
    /* An ANSI escape sequence such as a color code or a window-title set
       occupies no terminal columns, so skip it whole. A prompt that carries one
       would otherwise push the caret right by the length of its escape bytes.
     */
    if ((uint8_t) cstr[i] == 0x1b) {
      i += 1;
      if (i >= byte_length) break;
      if (cstr[i] == '[') {
        /* A CSI sequence runs until a byte in the final range. */
        i += 1;
        while (i < byte_length && cstr[i] != '\0' &&
               (cstr[i] < 0x40 || cstr[i] > 0x7e))
        {
          i += 1;
        }
        if (i < byte_length && cstr[i] != '\0') {
          i += 1;
        }
      } else if (cstr[i] == ']') {
        /* An OSC sequence such as a title set runs until a BEL or a string
           terminator, ESC backslash. Its body is non-printing, so the whole run
           is skipped or the title text would be counted as caret columns. */
        i += 1;
        while (i < byte_length && cstr[i] != '\0' &&
               (uint8_t) cstr[i] != 0x07 &&
               !(i + 1 < byte_length && (uint8_t) cstr[i] == 0x1b &&
                 cstr[i + 1] == '\\'))
        {
          i += 1;
        }
        if (i + 1 < byte_length && (uint8_t) cstr[i] == 0x1b &&
            cstr[i + 1] == '\\')
        {
          i += 2;
        } else if (i < byte_length && cstr[i] != '\0') {
          i += 1;
        }
      } else if (i < byte_length && cstr[i] != '\0') {
        /* A two-byte escape such as a charset select, ESC then one byte. */
        i += 1;
      }
      continue;
    }

    if ((uint8_t) cstr[i] >= 0x20 && (uint8_t) cstr[i] < 0x7F) {
      if (width >= stop_after) {
        break;
      }

      width += 1;
      i += 1;
      is_after_joiner = false;
      continue;
    }

    itl_utf8_t ch;

    if (!itl_utf8_decode_at(cstr + i, byte_length - i, &ch)) {
      if (width >= stop_after) break;
      width += 1;
      i += 1;
      is_after_joiner = false;
      continue;
    }
    {
      size_t character_width =
          is_after_joiner && ch.size > 1 ? 0 : itl_char_width(ch);
      if (character_width > 0 && width >= stop_after) {
        break;
      }
      width += character_width;
    }
    is_after_joiner = itl_char_is_zero_width_joiner(ch);
    i += ch.size;
  }

  if (out_offset != NULL) {
    *out_offset = i;
  }
  return width;
}

ITL_DEF size_t
itl_cstr_width_walk(const char *cstr, size_t stop_after, size_t *out_offset)
{
  return itl_strn_width_walk(cstr, (size_t) -1, stop_after, out_offset);
}

ITL_DEF size_t
itl_cstr_display_width(const char *cstr)
{
  return itl_cstr_width_walk(cstr, (size_t) -1, NULL);
}

/* The display width of the prompt's last row and, through out_rows, the count
   of newlines before it. A single-row prompt reports its whole width and
   zero rows, so the caller's existing math is unchanged, while a multi-row
   prompt reports only the trailing row the cursor sits after. */
ITL_DEF size_t
itl_prompt_last_row_width(const char *cstr, size_t *out_rows)
{
  size_t      rows     = 0;
  const char *last_row = cstr;
  const char *p;

  if (cstr == NULL) {
    if (out_rows != NULL) *out_rows = 0;
    return 0;
  }
  for (p = cstr; *p != '\0'; ++p) {
    if (*p == '\n') {
      rows += 1;
      last_row = p + 1;
    }
  }
  if (out_rows != NULL) *out_rows = rows;
  return itl_cstr_display_width(last_row);
}

#define ITL_PROMPT_ELLIPSIS       "..."
#define ITL_PROMPT_ELLIPSIS_WIDTH 3
/* The input cells a clamped prompt always leaves free on the first row. */
#define ITL_PROMPT_MIN_INPUT_CELLS 8

/* The byte offset prompt rendering starts from and the cells the rendered
   prompt occupies, for the given terminal width. A prompt narrower than the
   terminal renders whole from offset zero. A wider one renders as the
   ellipsis marker and its own tail, so the cursor math never sees a prompt at
   or past the terminal width and the first row keeps room for input. */
ITL_DEF size_t
itl_prompt_render_cut(const char *prompt,
                      size_t      prompt_width,
                      size_t      cols,
                      size_t     *out_width)
{
  size_t budget, dropped, cut_offset;

  if (prompt == NULL) {
    *out_width = 0;
    return 0;
  }
  if (prompt_width < cols) {
    *out_width = prompt_width;
    return 0;
  }
  if (cols <= ITL_PROMPT_ELLIPSIS_WIDTH + ITL_PROMPT_MIN_INPUT_CELLS) {
    /* The terminal is too narrow for a useful tail, so the prompt renders as
       nothing and the whole row belongs to the input. */
    *out_width = 0;
    return strlen(prompt);
  }
  const char *last_row = strrchr(prompt, '\n');
  last_row = last_row != NULL ? last_row + 1 : prompt;
  budget   = cols - ITL_PROMPT_ELLIPSIS_WIDTH - ITL_PROMPT_MIN_INPUT_CELLS;
  dropped  = itl_cstr_width_walk(last_row, prompt_width - budget, &cut_offset);
  cut_offset += (size_t) (last_row - prompt);
  *out_width = ITL_PROMPT_ELLIPSIS_WIDTH + (prompt_width - dropped);
  return cut_offset;
}

#define ITL_STRING_INIT_SIZE                      64
#define ITL_STRING_REALLOC_CAPACITY(old_capacity) (((old_capacity) * 3) >> 1)

typedef struct itl_string itl_string_t;

struct itl_string
{
  itl_utf8_t *chars;
  size_t      length;   /* N of chars in the string */
  size_t      size;     /* N of bytes in all chars, size >= length */
  size_t      capacity; /* N of chars this string can store */
};

ITL_DEF void
itl_string_init(itl_string_t *str)
{
  str->length = 0;
  str->size   = 0;

  str->capacity = ITL_STRING_INIT_SIZE;
  str->chars    = (itl_utf8_t *) itl_malloc(str->capacity * sizeof(itl_utf8_t));
}

ITL_DEF itl_string_t *
itl_string_alloc(void)
{
  itl_string_t *ptr = (itl_string_t *) itl_malloc(sizeof(itl_string_t));
  itl_string_init(ptr);
  return ptr;
}

ITL_DEF void
itl_string_reserve(itl_string_t *str, size_t length)
{
  size_t capacity = str->capacity;

  if (capacity >= length) return;

  do {
    capacity = ITL_STRING_REALLOC_CAPACITY(capacity);
  } while (capacity < length);

  str->chars =
      (itl_utf8_t *) itl_realloc(str->chars, capacity * sizeof(itl_utf8_t));
  str->capacity = capacity;
}

ITL_DEF bool
itl_string_equal(const itl_string_t *str1, const itl_string_t *str2)
{
  size_t i;

  if (str1->size != str2->size) {
    return false;
  }

  for (i = 0; i < str1->length && i < str2->length; ++i) {
    if (!itl_utf8_equal(str1->chars[i], str2->chars[i])) {
      return false;
    }
  }

  return i == str1->length;
}

/* Compares a string with the raw bytes of a decoded entry, so a caller that
   already holds bytes does not have to build a string to compare it. */
ITL_DEF bool
itl_string_equal_bytes(const itl_string_t *str, const char *data, size_t size)
{
  size_t i;
  size_t position = 0;

  if (str->size != size) {
    return false;
  }

  for (i = 0; i < str->length; ++i) {
    if (memcmp(str->chars[i].bytes, data + position, str->chars[i].size) != 0) {
      return false;
    }

    position += str->chars[i].size;
  }

  return true;
}

ITL_DEF void
itl_string_copy(itl_string_t *dst, const itl_string_t *src)
{
  TL_ASSERT(dst != NULL);
  TL_ASSERT(src != NULL);

  itl_string_reserve(dst, src->length);

  memcpy(dst->chars, src->chars, src->length * sizeof(itl_utf8_t));

  dst->length = src->length;
  dst->size   = src->size;
}

ITL_DEF void
itl_string_recalc_size(itl_string_t *str)
{
  size_t i;
  str->size = 0;

  TL_ASSERT(str->length <= itl_g_line_max);

  for (i = 0; i < str->length; ++i) {
    TL_ASSERT(str->chars[i].size > 0);
    TL_ASSERT(str->chars[i].size <= 4);
    str->size += str->chars[i].size;
  }
}

ITL_DEF void
itl_string_shrink(itl_string_t *str)
{
  str->capacity = ITL_STRING_INIT_SIZE;
  str->chars = (itl_utf8_t *) itl_realloc(str->chars,
                                          str->capacity * sizeof(itl_utf8_t));

  if (str->length > str->capacity) {
    str->length = str->capacity;
  }

  itl_string_recalc_size(str);
}

ITL_DEF void
itl_string_clear(itl_string_t *str)
{
  str->size   = 0;
  str->length = 0;
  itl_string_shrink(str);
}

/* Shifts all characters after `position`. When shifting forward, character on
   `position` is duplicated `shift_by` times. Does not recalculate the size */
ITL_DEF void
itl_string_shift(itl_string_t *str,
                 size_t        position,
                 size_t        shift_by,
                 bool          backwards)
{
  size_t moved_count;

  TL_ASSERT(position <= str->length);

  /* The tail after `position` keeps its order in both directions, so one
     overlapping move carries it. */
  if (backwards) {
    moved_count = str->length - position;

    memmove(str->chars + position - shift_by, str->chars + position,
            moved_count * sizeof(itl_utf8_t));

    TL_ASSERT(str->length >= shift_by);
    str->length -= shift_by;
  } else {
    str->length += shift_by;

    itl_string_reserve(str, str->length);

    TL_ASSERT(str->length >= shift_by + 1);
    moved_count = str->length - shift_by - position;

    memmove(str->chars + position + shift_by, str->chars + position,
            moved_count * sizeof(itl_utf8_t));
  }
}

ITL_DEF void
itl_string_erase(itl_string_t *str,
                 size_t        position,
                 size_t        count,
                 bool          backwards)
{
  size_t erased_size = 0;
  size_t erased_position;
  size_t erased_end;

  ITL_TRACELN("string_erase: pos: %zu, count: %zu, backwards: %d, len %zu\n",
              position, count, backwards, str->length);

  if (count > str->length) {
    count = str->length;
  }

  if (backwards) {
    if (position >= str->length) {
      position = str->length;
    }
    if (count > position) count = position;
  } else {
    if (position >= str->length) {
      return;
    }
    if (count > str->length - position) {
      count = str->length - position;
    }
    position += count;
  }

  erased_position = position - count;
  erased_end      = position;
  while (erased_position < erased_end) {
    erased_size += str->chars[erased_position].size;
    erased_position += 1;
  }
  itl_string_shift(str, position, count, true);
  TL_ASSERT(str->size >= erased_size);
  str->size -= erased_size;
}

ITL_DEF void
itl_string_insert(itl_string_t *str, size_t position, itl_utf8_t ch)
{
  TL_ASSERT(ch.size > 0);
  TL_ASSERT(ch.size <= 4);

  itl_string_reserve(str, str->length + 1);

  if (position == str->length) {
    str->length += 1;
  } else {
    itl_string_shift(str, position, 1, false);
  }

  str->chars[position] = ch;
  str->size += ch.size;
}

#define ITL_STRING_FREE(str)                                                   \
  do {                                                                         \
    ITL_FREE((str)->chars);                                                    \
    ITL_FREE(str);                                                             \
  } while (0)

#if defined ITL_WIN32
#define ITL_LF     "\r\n"
#define ITL_LF_LEN 2
#elif defined ITL_POSIX
#define ITL_LF     "\n"
#define ITL_LF_LEN 1
#endif /* ITL_POSIX */

ITL_DEF tl_status_code
itl_string_to_cstr(const itl_string_t *str, char *cstr, size_t cstr_size)
{
  size_t i, k;

  /* A zero size buffer has no room for even the null terminator, so writing it
     would land past the end. */
  if (cstr_size == 0) {
    return TL_ERROR_SIZE;
  }

  /* With room for the line, its terminator, and three spare bytes, every
     character is copied as four bytes and the next one starts at its size. */
  if (str->size + 4 <= cstr_size) {
    for (i = 0, k = 0; i < str->length; ++i) {
      memcpy(cstr + k, str->chars[i].bytes, 4);
      k += str->chars[i].size;
    }

    cstr[k] = '\0';

    return TL_SUCCESS;
  }

  for (i = 0, k = 0; i < str->length; ++i) {
    if (k + 1 >= cstr_size || cstr_size - k - 1 < str->chars[i].size) {
      break;
    }

    /* A one-byte character is copied without a call to memcpy. */
    if (str->chars[i].size == 1) {
      cstr[k] = (char) str->chars[i].bytes[0];
      k += 1;
      continue;
    }

    memcpy(cstr + k, str->chars[i].bytes, str->chars[i].size);
    k += str->chars[i].size;
  }

  cstr[k] = '\0';

  if (k != str->size) {
    return TL_ERROR_SIZE;
  }

  return TL_SUCCESS;
}

/* Copies str into storage, or into a block from TL_MALLOC when it does not
   fit, so a document longer than ITL_STRING_MAX_LEN still reaches the
   completion host. Returns NULL when the block cannot be allocated. The
   caller hands the result to itl_string_release_cstr. */
ITL_DEF char *
itl_string_acquire_cstr(const itl_string_t *str,
                        char               *storage,
                        size_t              storage_size)
{
  char  *block;
  size_t block_size = str->size + 4;

  if (str->size < storage_size &&
      itl_string_to_cstr(str, storage, storage_size) == TL_SUCCESS) {
    return storage;
  }

  block = (char *) TL_MALLOC(block_size);
  if (block == NULL) {
    return NULL;
  }
  if (itl_string_to_cstr(str, block, block_size) != TL_SUCCESS) {
    TL_FREE(block);
    return NULL;
  }

  return block;
}

/* Frees a copy from itl_string_acquire_cstr when it is not storage. */
ITL_DEF void
itl_string_release_cstr(char *cstr, char *storage)
{
  if (cstr != NULL && cstr != storage) {
    TL_FREE(cstr);
  }
}

ITL_DEF bool
itl_string_from_bytes(itl_string_t *str, const char *data, size_t size)
{
  size_t   i, j, k;
  size_t   rune_count = 0;
  uint8_t  rune_width;
  uint32_t codepoint;

  /* Clamp the byte count to the platform cap at a character boundary, so a
     host setter that feeds an oversized string never trips the length assert
     in itl_string_recalc_size. */
  if (size > itl_g_line_max) {
    size = itl_g_line_max;
    while (size > 0 && (data[size] & 0xC0) == 0x80) {
      --size;
    }
  }

  for (k = 0; k < size;) {
    rune_width = itl_utf8_width((uint8_t) data[k]);
    if (rune_width == 0 || k + rune_width > size) {
      return false;
    }

    codepoint = (uint8_t) data[k] & (rune_width == 1   ? 0x7FU
                                     : rune_width == 2 ? 0x1FU
                                     : rune_width == 3 ? 0x0FU
                                                       : 0x07U);
    for (j = 1; j < rune_width; ++j) {
      uint8_t continuation_byte = (uint8_t) data[k + j];
      if ((continuation_byte & 0xC0) != 0x80) return false;
      codepoint = (codepoint << 6) | (continuation_byte & 0x3F);
    }
    if ((rune_width == 2 && codepoint < 0x80U) ||
        (rune_width == 3 && codepoint < 0x800U) ||
        (rune_width == 4 && codepoint < 0x10000U) || codepoint > 0x10FFFFU ||
        (codepoint >= 0xD800U && codepoint <= 0xDFFFU))
    {
      return false;
    }
    k += rune_width;
    rune_count += 1;
  }

  itl_string_reserve(str, rune_count);

  for (i = 0, k = 0; k < size; ++i) {
    rune_width = itl_utf8_width((uint8_t) data[k]);

    str->chars[i].size = rune_width;
    memcpy(str->chars[i].bytes, data + k, rune_width);

    k += rune_width;
  }

  str->length = rune_count;
  str->size   = size;

  return true;
}

/* Requires null-terminated string. */
#define ITL_STRING_FROM_CSTR(str, cstr)                                        \
  itl_string_from_bytes(str, cstr, strlen(cstr))

#define ITL_HISTORY_FILE_BUFFER_SIZE (1024 * 2)

#if !defined ITL_HISTORY_ENTRY_MAX_BYTES
#define ITL_HISTORY_ENTRY_MAX_BYTES 2048
#endif /* ITL_HISTORY_ENTRY_MAX_BYTES */

ITL_DEF ITL_THREAD_LOCAL char   *itl_g_history_path = NULL;
ITL_DEF ITL_EDITOR_BUFFER size_t itl_g_history_offsets[TL_HISTORY_MAX_SIZE];
ITL_DEF ITL_EDITOR_BUFFER size_t
    itl_g_history_durable_offsets[TL_HISTORY_MAX_SIZE];
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_history_head              = 0;
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_history_count             = 0;
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_history_total_count       = 0;
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_last_history_event_number = 0;
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_history_file_size         = 0;
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_history_limit   = TL_HISTORY_MAX_SIZE;
ITL_DEF ITL_THREAD_LOCAL bool   itl_g_history_enabled = true;

typedef struct itl_history_search_snapshot
{
  const char *contents;
  size_t      size;
  size_t     *offsets;
  size_t      capacity;
  size_t      count;
  bool        is_active;
} itl_history_search_snapshot;

ITL_DEF ITL_THREAD_LOCAL tl_history_search_snapshot_fn
    itl_g_history_search_snapshot_callback = NULL;
ITL_DEF ITL_EDITOR_BUFFER itl_history_search_snapshot
    itl_g_history_search_snapshot = {NULL, 0, NULL, 0, 0, false};

typedef struct itl_history_corpus_entry
{
  size_t      offset;
  size_t      length;
  size_t      index;
  const char *text;
  unsigned    rank;
} itl_history_corpus_entry;

typedef struct itl_history_corpus
{
  char                     *bytes;
  itl_history_corpus_entry *entries;
  const char              **ordered;
  size_t                    count;
  bool                      is_ready;
} itl_history_corpus;

ITL_DEF ITL_THREAD_LOCAL itl_history_corpus itl_g_history_corpus =
    ITL_ZERO_INIT;

ITL_DEF void
itl_history_search_snapshot_end(void);

struct itl_char_buf;
ITL_DEF ITL_THREAD_LOCAL struct itl_char_buf *itl_g_history_read_buffer = NULL;
ITL_DEF ITL_THREAD_LOCAL bool   itl_g_history_read_buffer_loaded        = false;
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_history_read_buffer_offset        = 0;
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_history_read_buffer_start         = 0;
ITL_DEF void
itl_history_read_fd_invalidate(void);

/* False when the loaded file's last line lacked a terminating newline, so the
   next append writes a separator first instead of gluing onto that line. */
ITL_DEF ITL_THREAD_LOCAL bool itl_g_history_ends_with_newline = true;

/* The line the user was editing before history navigation started, restored
   when navigation steps back past the newest entry. */
ITL_DEF ITL_THREAD_LOCAL itl_string_t *itl_g_history_draft = NULL;

/* Selected entry index sentinel meaning the editor shows the draft line rather
   than a stored entry. */
#define ITL_HISTORY_NONE ((size_t) -1)

/* Whether Up and Down on a non-empty line recall only the entries that begin
   with the text typed before the first Up. */
ITL_DEF ITL_THREAD_LOCAL int itl_g_history_prefix_search_enabled = 0;

/* The typed text a prefix search matches entries against. */
ITL_DEF ITL_EDITOR_BUFFER char itl_g_history_prefix[ITL_STRING_MAX_LEN + 1] = {
    0};
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_history_prefix_length = 0;

/* The entry the last prefix step selected. Navigation continues the prefix
   search only while the selected entry is still this one, so any other way of
   moving through history ends it. */
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_history_prefix_selected = ((size_t) -1);

ITL_DEF ITL_THREAD_LOCAL itl_string_t itl_g_line_buffer = ITL_ZERO_INIT;

/* The whole history entry the ghost currently suggests, kept across keystrokes
   so typing further into the suggestion stays on the same entry rather than
   re-scanning and flipping to a more recent one. Empty when no history entry is
   being suggested. Cleared when a fresh line starts in itl_le_init. */
ITL_DEF ITL_EDITOR_BUFFER char itl_g_ghost_sticky_target[ITL_STRING_MAX_LEN] = {
    0};
ITL_DEF ITL_EDITOR_BUFFER char
    itl_g_ghost_completion_miss_prefix[ITL_STRING_MAX_LEN]                = {0};
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_ghost_completion_miss_prefix_length = 0;
ITL_DEF ITL_EDITOR_BUFFER char
    itl_g_ghost_history_miss_prefix[ITL_STRING_MAX_LEN]                = {0};
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_ghost_history_miss_prefix_length = 0;
/* The line as text, grown on demand to hold the whole line. */
ITL_DEF ITL_THREAD_LOCAL char  *itl_g_serialized_line          = NULL;
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_serialized_line_capacity = 0;
ITL_DEF ITL_THREAD_LOCAL bool   itl_g_serialized_line_ready    = false;

/* Grow a line buffer so it holds size bytes and a terminator. */
ITL_DEF void
itl_line_buffer_reserve(char **buffer, size_t *capacity, size_t size)
{
  size_t wanted = *capacity > 0 ? *capacity : 256;

  if (size < *capacity) {
    return;
  }

  while (wanted <= size) {
    wanted *= 2;
  }

  *buffer   = (char *) itl_realloc(*buffer, wanted);
  *capacity = wanted;
}

/* Release a line buffer that itl_line_buffer_reserve grew. */
ITL_DEF void
itl_line_buffer_release(char **buffer, size_t *capacity)
{
  if (*buffer != NULL) {
    ITL_FREE(*buffer);
  }

  *buffer   = NULL;
  *capacity = 0;
}
/* True while the row index describes the line as the last frame drew it,
   which holds until an edit or a key that asks for a text refresh. */
ITL_DEF ITL_THREAD_LOCAL bool itl_g_row_index_is_current = false;

typedef struct itl_le itl_le_t;

/* Line editor */
struct itl_le
{
  itl_string_t *line;
  size_t        cursor_position;

  /* Selected history entry index, ITL_HISTORY_NONE while editing the draft. */
  size_t history_selected_index;

  char  *out_buf;
  size_t out_size;

  const char *prompt;
  size_t      prompt_size;  /* N of bytes in the prompt */
  size_t      prompt_width; /* N of columns the prompt's last row occupies */
  size_t      prompt_rows; /* N of newlines in the prompt, 0 for a single row */

  size_t goal_column;
};

#define ITL_VI_REGISTER_COUNT   27
#define ITL_VI_REGISTER_UNNAMED 26
#define ITL_UNDO_STACK_DEPTH    64
#define ITL_VI_SGR_SELECT       "\x1b[1;7m"

typedef enum
{
  ITL_VI_OP_NONE = 0,
  ITL_VI_OP_DELETE,
  ITL_VI_OP_CHANGE,
  ITL_VI_OP_YANK,
  ITL_VI_OP_WRAP
} itl_vi_operator_kind;

typedef enum
{
  ITL_VI_CHANGE_NONE = 0,
  ITL_VI_CHANGE_OPERATOR,
  ITL_VI_CHANGE_INSERT,
  ITL_VI_CHANGE_REPLACE,
  ITL_VI_CHANGE_TILDE,
  ITL_VI_CHANGE_PASTE
} itl_vi_change_kind;

typedef struct itl_vi_find_state
{
  itl_utf8_t target_char;
  bool       is_forward;
  bool       is_till;
  bool       has_pending;
} itl_vi_find_state;

typedef struct itl_vi_change_record
{
  itl_vi_change_kind kind;
  size_t             repeat_count;
  int                operator_kind;
  int                motion_key;
  itl_utf8_t         find_char;
  itl_utf8_t         replace_char;
  bool               did_enter_insert;
  bool               is_paste_before;
  itl_string_t      *inserted_text;
} itl_vi_change_record;

/* One state of the undo ring. The text of a state is not stored: the ring
   keeps the newest stored state in full and, in each slot, the characters that
   differ between that state and the next newer one. */
typedef struct itl_undo_snapshot
{
  size_t        cursor_position;
  size_t        length;
  size_t        change_start;
  itl_string_t *older_chars;
  itl_string_t *newer_chars;
} itl_undo_snapshot;

ITL_DEF ITL_THREAD_LOCAL int itl_g_edit_mode      = TL_EDIT_MODE_EMACS;
ITL_DEF ITL_THREAD_LOCAL int itl_g_edit_mode_base = TL_EDIT_MODE_EMACS;
/* The mode the next input starts in when it differs from the base, or -1. */
ITL_DEF ITL_THREAD_LOCAL int itl_g_edit_mode_start = -1;

ITL_DEF ITL_THREAD_LOCAL itl_vi_operator_kind itl_g_vi_pending_operator =
    ITL_VI_OP_NONE;
ITL_DEF ITL_THREAD_LOCAL size_t            itl_g_vi_operator_count   = 0;
ITL_DEF ITL_THREAD_LOCAL size_t            itl_g_vi_pending_count    = 0;
ITL_DEF ITL_THREAD_LOCAL char              itl_g_vi_pending_register = 0;
ITL_DEF ITL_THREAD_LOCAL itl_vi_find_state itl_g_vi_find = ITL_ZERO_INIT;
ITL_DEF ITL_THREAD_LOCAL size_t            itl_g_vi_visual_anchor = 0;

/* The lines a colon command opened from visual mode acts on, as codepoint
   indices from the start of the first line to the end of the last, while
   itl_g_vi_ex_has_range holds. */
ITL_DEF ITL_THREAD_LOCAL bool   itl_g_vi_ex_has_range   = false;
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_vi_ex_range_start = 0;
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_vi_ex_range_end   = 0;

ITL_DEF ITL_THREAD_LOCAL size_t itl_g_vi_block_anchor           = 0;
ITL_DEF ITL_THREAD_LOCAL bool   itl_g_vi_block_insert_active    = false;
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_vi_block_insert_top_line  = 0;
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_vi_block_insert_row_count = 0;
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_vi_block_insert_column    = 0;
ITL_DEF ITL_THREAD_LOCAL int    itl_g_vi_block_return_mode = TL_EDIT_MODE_EMACS;
ITL_DEF ITL_THREAD_LOCAL itl_string_t
    *itl_g_vi_registers[ITL_VI_REGISTER_COUNT] = ITL_ZERO_INIT;
ITL_DEF ITL_THREAD_LOCAL bool
    itl_g_vi_register_is_linewise[ITL_VI_REGISTER_COUNT] = ITL_ZERO_INIT;
ITL_DEF ITL_THREAD_LOCAL itl_vi_change_record itl_g_vi_last_change =
    ITL_ZERO_INIT;

ITL_DEF ITL_EDITOR_BUFFER itl_undo_snapshot
    itl_g_undo_stack[ITL_UNDO_STACK_DEPTH]                 = ITL_ZERO_INIT;
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_undo_count           = 0;
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_undo_head            = 0;
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_redo_count           = 0;
ITL_DEF ITL_THREAD_LOCAL bool   itl_g_undo_insert_run_open = false;
/* The text of the state in the slot before itl_g_undo_head while
   itl_g_undo_count is above zero. */
ITL_DEF ITL_THREAD_LOCAL itl_string_t *itl_g_undo_top_text = NULL;

ITL_DEF ITL_THREAD_LOCAL bool itl_g_vi_is_recording_insert = false;

ITL_DEF void
itl_undo_assign_chars(itl_string_t **dst, const itl_utf8_t *chars, size_t count)
{
  size_t i;

  if (*dst == NULL) {
    *dst = itl_string_alloc();
  }

  itl_string_reserve(*dst, count);

  if (count > 0) {
    memcpy((*dst)->chars, chars, count * sizeof(itl_utf8_t));
  }
  (*dst)->length = count;
  (*dst)->size   = 0;
  for (i = 0; i < count; ++i) {
    (*dst)->size += chars[i].size;
  }
}

/* Records in slot the characters that differ between older and newer, which
   share every character before change_start and after the two runs. Returns
   false when the texts are equal. */
ITL_DEF bool
itl_undo_record_change(itl_undo_snapshot  *slot,
                       const itl_string_t *older,
                       const itl_string_t *newer)
{
  enum
  {
    BLOCK_LENGTH = 512
  };
  size_t shorter =
      older->length < newer->length ? older->length : newer->length;
  size_t prefix = 0;
  size_t suffix = 0;

  /* whole blocks with equal bytes hold equal characters, so only the first
     block that differs is compared character by character. */
  while (prefix + BLOCK_LENGTH <= shorter &&
         memcmp(older->chars + prefix, newer->chars + prefix,
                BLOCK_LENGTH * sizeof(itl_utf8_t)) == 0)
  {
    prefix += BLOCK_LENGTH;
  }

  while (prefix < shorter &&
         itl_utf8_equal(older->chars[prefix], newer->chars[prefix]))
  {
    prefix += 1;
  }

  if (prefix == older->length && prefix == newer->length) {
    return false;
  }

  while (suffix + BLOCK_LENGTH <= shorter - prefix &&
         memcmp(older->chars + older->length - suffix - BLOCK_LENGTH,
                newer->chars + newer->length - suffix - BLOCK_LENGTH,
                BLOCK_LENGTH * sizeof(itl_utf8_t)) == 0)
  {
    suffix += BLOCK_LENGTH;
  }

  while (suffix < shorter - prefix &&
         itl_utf8_equal(older->chars[older->length - 1 - suffix],
                        newer->chars[newer->length - 1 - suffix]))
  {
    suffix += 1;
  }

  slot->change_start = prefix;
  itl_undo_assign_chars(&slot->older_chars, older->chars + prefix,
                        older->length - prefix - suffix);
  itl_undo_assign_chars(&slot->newer_chars, newer->chars + prefix,
                        newer->length - prefix - suffix);

  return true;
}

/* Replaces removed_count characters at start of str with the characters of
   inserted. */
ITL_DEF void
itl_undo_splice(itl_string_t       *str,
                size_t              start,
                size_t              removed_count,
                const itl_string_t *inserted)
{
  size_t removed_size = 0;
  size_t new_length   = str->length - removed_count + inserted->length;
  size_t i;

  TL_ASSERT(start + removed_count <= str->length);

  for (i = start; i < start + removed_count; ++i) {
    removed_size += str->chars[i].size;
  }

  itl_string_reserve(str, new_length);

  memmove(str->chars + start + inserted->length,
          str->chars + start + removed_count,
          (str->length - start - removed_count) * sizeof(itl_utf8_t));
  memcpy(str->chars + start, inserted->chars,
         inserted->length * sizeof(itl_utf8_t));
  str->length = new_length;
  str->size   = str->size - removed_size + inserted->size;
}

/* Turns the text of the state in slot into the text of the next newer one. */
ITL_DEF void
itl_undo_apply_newer(itl_string_t *str, const itl_undo_snapshot *slot)
{
  itl_undo_splice(str, slot->change_start, slot->older_chars->length,
                  slot->newer_chars);
}

/* Turns the text of the state after slot into the text of the state in it. */
ITL_DEF void
itl_undo_apply_older(itl_string_t *str, const itl_undo_snapshot *slot)
{
  itl_undo_splice(str, slot->change_start, slot->newer_chars->length,
                  slot->older_chars);
}

ITL_DEF size_t
itl_undo_slot_before(size_t index)
{
  return (index + ITL_UNDO_STACK_DEPTH - 1) % ITL_UNDO_STACK_DEPTH;
}

ITL_DEF void
itl_undo_push(itl_le_t *le)
{
  itl_undo_snapshot *slot = &itl_g_undo_stack[itl_g_undo_head];

  /* every edit pushes a snapshot first. */
  itl_g_row_index_is_current = false;

  if (itl_g_undo_top_text == NULL) {
    itl_g_undo_top_text = itl_string_alloc();
  }

  if (itl_g_undo_count > 0) {
    itl_undo_snapshot *top =
        &itl_g_undo_stack[itl_undo_slot_before(itl_g_undo_head)];

    if (!itl_undo_record_change(top, itl_g_undo_top_text, le->line)) {
      itl_g_redo_count = 0;
      return;
    }

    itl_undo_apply_newer(itl_g_undo_top_text, top);
  } else {
    itl_string_copy(itl_g_undo_top_text, le->line);
  }

  slot->cursor_position = le->cursor_position;
  slot->length          = le->line->length;
  itl_g_undo_head       = (itl_g_undo_head + 1) % ITL_UNDO_STACK_DEPTH;
  if (itl_g_undo_count < ITL_UNDO_STACK_DEPTH) {
    itl_g_undo_count += 1;
  }
  itl_g_redo_count = 0;
}

/* Snapshots the line before a change that ends the current insert run. */
ITL_DEF void
itl_undo_push_closed(itl_le_t *le)
{
  itl_undo_push(le);
  itl_g_undo_insert_run_open = false;
}

ITL_DEF bool
itl_undo_pop(itl_le_t *le)
{
  size_t             top_index;
  itl_undo_snapshot *top;

  if (itl_g_undo_count == 0) {
    return false;
  }

  if (itl_g_undo_count == ITL_UNDO_STACK_DEPTH) {
    itl_g_undo_count -= 1;
  }

  top_index = itl_undo_slot_before(itl_g_undo_head);
  top       = &itl_g_undo_stack[top_index];

  /* the live line becomes the state that redo returns to. */
  itl_g_undo_stack[itl_g_undo_head].cursor_position = le->cursor_position;
  itl_g_undo_stack[itl_g_undo_head].length          = le->line->length;
  if (itl_undo_record_change(top, itl_g_undo_top_text, le->line)) {
    itl_undo_apply_older(le->line, top);
  } else {
    itl_undo_assign_chars(&top->older_chars, NULL, 0);
    itl_undo_assign_chars(&top->newer_chars, NULL, 0);
    top->change_start = 0;
  }

  itl_g_redo_count += 1;
  le->cursor_position = top->cursor_position;
  if (le->cursor_position > le->line->length) {
    le->cursor_position = le->line->length;
  }

  itl_g_undo_head = top_index;
  itl_g_undo_count -= 1;
  if (itl_g_undo_count > 0) {
    itl_undo_apply_older(itl_g_undo_top_text,
                         &itl_g_undo_stack[itl_undo_slot_before(top_index)]);
  }

  return true;
}

ITL_DEF bool
itl_redo(itl_le_t *le)
{
  itl_undo_snapshot *live;
  size_t             redo_index;
  size_t             i;

  if (itl_g_redo_count == 0) {
    return false;
  }

  /* redo applies a recorded change to the live line, which holds the state of
     the head slot unless something changed it without a snapshot. */
  live = &itl_g_undo_stack[itl_g_undo_head];
  if (le->line->length != live->length ||
      live->change_start + live->older_chars->length > le->line->length)
  {
    itl_g_redo_count = 0;
    return false;
  }
  for (i = 0; i < live->older_chars->length; ++i) {
    if (!itl_utf8_equal(le->line->chars[live->change_start + i],
                        live->older_chars->chars[i]))
    {
      itl_g_redo_count = 0;
      return false;
    }
  }

  if (itl_g_undo_count > 0) {
    itl_undo_apply_newer(
        itl_g_undo_top_text,
        &itl_g_undo_stack[itl_undo_slot_before(itl_g_undo_head)]);
  } else {
    itl_string_copy(itl_g_undo_top_text, le->line);
  }

  redo_index = (itl_g_undo_head + 1) % ITL_UNDO_STACK_DEPTH;
  itl_undo_apply_newer(le->line, live);
  le->cursor_position = itl_g_undo_stack[redo_index].cursor_position;
  if (le->cursor_position > le->line->length) {
    le->cursor_position = le->line->length;
  }

  itl_g_undo_head = redo_index;
  itl_g_undo_count += 1;
  itl_g_redo_count -= 1;

  return true;
}

ITL_DEF void
itl_undo_close_insert_run(void)
{
  itl_g_undo_insert_run_open = false;
}

ITL_DEF void
itl_undo_reset(void)
{
  itl_g_undo_count           = 0;
  itl_g_undo_head            = 0;
  itl_g_redo_count           = 0;
  itl_g_undo_insert_run_open = false;
}

ITL_DEF void
itl_vi_reset_pending(void)
{
  itl_g_vi_pending_operator = ITL_VI_OP_NONE;
  itl_g_vi_operator_count   = 0;
  itl_g_vi_pending_count    = 0;
  itl_g_vi_pending_register = 0;
}

ITL_DEF void
itl_vi_free(void)
{
  size_t i;

  for (i = 0; i < ITL_UNDO_STACK_DEPTH; ++i) {
    if (itl_g_undo_stack[i].older_chars != NULL) {
      ITL_STRING_FREE(itl_g_undo_stack[i].older_chars);
      itl_g_undo_stack[i].older_chars = NULL;
    }
    if (itl_g_undo_stack[i].newer_chars != NULL) {
      ITL_STRING_FREE(itl_g_undo_stack[i].newer_chars);
      itl_g_undo_stack[i].newer_chars = NULL;
    }
  }

  if (itl_g_undo_top_text != NULL) {
    ITL_STRING_FREE(itl_g_undo_top_text);
    itl_g_undo_top_text = NULL;
  }

  for (i = 0; i < ITL_VI_REGISTER_COUNT; ++i) {
    if (itl_g_vi_registers[i] != NULL) {
      ITL_STRING_FREE(itl_g_vi_registers[i]);
      itl_g_vi_registers[i] = NULL;
    }
  }

  if (itl_g_vi_last_change.inserted_text != NULL) {
    ITL_STRING_FREE(itl_g_vi_last_change.inserted_text);
    itl_g_vi_last_change.inserted_text = NULL;
  }

  itl_undo_reset();
}

/* Releases the private in-memory history snapshot, its path, draft, and offset
   ring counters. */
ITL_DEF void
itl_g_history_free(void)
{
  itl_history_read_fd_invalidate();
  if (itl_g_history_path != NULL) {
    ITL_FREE(itl_g_history_path);
    itl_g_history_path = NULL;
  }
  if (itl_g_history_draft != NULL) {
    ITL_STRING_FREE(itl_g_history_draft);
    itl_g_history_draft = NULL;
  }

  itl_g_history_head              = 0;
  itl_g_history_count             = 0;
  itl_g_history_total_count       = 0;
  itl_g_last_history_event_number = 0;
  itl_g_history_file_size         = 0;
  itl_g_history_ends_with_newline = true;
}

/* Maps a navigable entry index, where zero is the oldest, onto its byte offset
   in the history file through the ring. */
ITL_DEF size_t
itl_history_index_to_offset(size_t index)
{
  TL_ASSERT(index < itl_g_history_count);
  return itl_g_history_offsets[(itl_g_history_head + index) %
                               (TL_HISTORY_MAX_SIZE)];
}

ITL_DEF void
itl_le_init(itl_le_t     *le,
            itl_string_t *line_buf,
            char         *out_buf,
            size_t        out_size,
            const char   *prompt)
{
  /* clang-format off */
  le->line                   = line_buf;
  le->cursor_position        = line_buf->length;
  le->history_selected_index = ITL_HISTORY_NONE;
  le->out_buf                = out_buf;
  le->out_size               = out_size;
  le->prompt                 = prompt;
  le->prompt_size            = (prompt != NULL) ? strlen(prompt) : 0;
  le->prompt_width =
      itl_prompt_last_row_width(prompt, &le->prompt_rows);
  le->goal_column            = 0;
  /* clang-format on */

  /* A fresh line starts with no sticky ghost target, so the previous line's
     suggestion is not inherited. */
  itl_g_ghost_sticky_target[0]              = '\0';
  itl_g_ghost_completion_miss_prefix[0]     = '\0';
  itl_g_ghost_completion_miss_prefix_length = 0;
  itl_g_ghost_history_miss_prefix[0]        = '\0';
  itl_g_ghost_history_miss_prefix_length    = 0;
  itl_g_serialized_line_ready               = false;

  /* The next refresh starts a fresh block, so it must not reflow a previous
     render that does not exist. */
  itl_g_tty_first_render = true;

  itl_g_edit_mode =
      itl_g_edit_mode_start >= 0 ? itl_g_edit_mode_start : itl_g_edit_mode_base;
  itl_g_edit_mode_start = -1;
  itl_vi_reset_pending();
  itl_g_vi_visual_anchor       = 0;
  itl_g_vi_is_recording_insert = false;
  itl_g_vi_block_insert_active = false;
  itl_undo_reset();
}

ITL_DEF void
itl_le_move_right(itl_le_t *le, size_t steps)
{
  if (le->cursor_position + steps >= le->line->length) {
    le->cursor_position = le->line->length;
  } else {
    le->cursor_position += steps;
  }
}

ITL_DEF void
itl_le_move_left(itl_le_t *le, size_t steps)
{
  if (steps <= le->cursor_position) {
    le->cursor_position -= steps;
  } else {
    le->cursor_position = 0;
  }
}

/* A user edit turns a recalled entry into the current draft. Keep that draft
   available for Down, then make the next history navigation start fresh. */
ITL_DEF void
itl_history_reset_after_edit(itl_le_t *le)
{
  itl_g_row_index_is_current = false;
  if (le->history_selected_index == ITL_HISTORY_NONE) {
    return;
  }

  if (itl_g_history_draft == NULL) {
    itl_g_history_draft = itl_string_alloc();
  }
  itl_string_copy(itl_g_history_draft, le->line);
  le->history_selected_index = ITL_HISTORY_NONE;
}

ITL_DEF void
itl_le_erase(itl_le_t *le, size_t count, bool backwards)
{
  if (count == 0) {
    return;
  }

  /* A no-op erase changes nothing, so it neither pushes an undo snapshot nor
     clears the redo stack. Forward erase at the line end and backward erase at
     the line start both touch zero characters. */
  if (backwards) {
    if (le->cursor_position == 0) {
      return;
    }
  } else if (le->cursor_position >= le->line->length) {
    return;
  }

  itl_history_reset_after_edit(le);
  itl_undo_push_closed(le);

  if (backwards) {
    itl_string_erase(le->line, le->cursor_position, count, true);
    itl_le_move_left(le, count);

    if (itl_g_vi_is_recording_insert &&
        itl_g_vi_last_change.inserted_text != NULL)
    {
      size_t recorded_length = itl_g_vi_last_change.inserted_text->length;
      size_t trim_count = (count < recorded_length) ? count : recorded_length;
      if (trim_count > 0) {
        itl_string_erase(itl_g_vi_last_change.inserted_text, recorded_length,
                         trim_count, true);
      }
    }
  } else {
    itl_string_erase(le->line, le->cursor_position, count, false);
  }

  /* An erase that empties the line drops the sticky ghost target, so a retype
     picks the newest match again rather than re-deriving the old target the
     fresh input still happens to be a prefix of. */
  if (le->line->length == 0) {
    itl_g_ghost_sticky_target[0] = '\0';
  }
}

#define ITL_LE_ERASE_FORWARD(le, count)  itl_le_erase(le, count, false)
#define ITL_LE_ERASE_BACKWARD(le, count) itl_le_erase(le, count, true)

/* Inserts character at cursor position */
ITL_DEF bool
itl_le_insert(itl_le_t *le, itl_utf8_t ch)
{
  ITL_TRY(le->line->size + ch.size < le->out_size, return false);

  itl_history_reset_after_edit(le);
  if (!itl_g_undo_insert_run_open) {
    itl_undo_push(le);
    itl_g_undo_insert_run_open = true;
  }

  itl_string_insert(le->line, le->cursor_position, ch);
  itl_le_move_right(le, 1);

  if (itl_g_vi_is_recording_insert &&
      itl_g_vi_last_change.inserted_text != NULL &&
      itl_g_vi_last_change.inserted_text->length < ITL_STRING_MAX_LEN)
  {
    itl_string_insert(itl_g_vi_last_change.inserted_text,
                      itl_g_vi_last_change.inserted_text->length, ch);
  }

  return true;
}

#define ITL_CHAR_IS_DELIM(c) (ispunct(c))
#define ITL_CHAR_IS_SPACE(c) (isspace(c))

typedef enum
{
  ITL_TOKEN_DELIM = 0,
  ITL_TOKEN_WORD  = 1,
  ITL_TOKEN_SPACE = 2,
} itl_token_kind;

/* Returns amount of steps required to reach next/previos token */
ITL_DEF size_t
itl_string_steps_to_token(const itl_string_t *str,
                          size_t              position,
                          bool                backwards)
{
  uint8_t b;
  bool    should_break = false;
  size_t  i = position, steps = 0;

  itl_token_kind token_kind;

  if (str->length == 0) {
    return 0;
  }
  if (!backwards && i >= str->length) {
    return 0;
  }

  if (backwards && i > 0) {
    steps += 1;
    i -= 1;
  }

  b = str->chars[i].bytes[0];

  if (ITL_CHAR_IS_SPACE(b)) {
    token_kind = ITL_TOKEN_SPACE;
  } else if (ITL_CHAR_IS_DELIM(b)) {
    token_kind = ITL_TOKEN_DELIM;
  } else {
    token_kind = ITL_TOKEN_WORD;
  }

  while (i < str->length) {
    b = str->chars[i].bytes[0];

    switch (token_kind) {
    case ITL_TOKEN_DELIM: should_break = !ITL_CHAR_IS_DELIM(b); break;
    case ITL_TOKEN_WORD:
      should_break = ITL_CHAR_IS_DELIM(b) || ITL_CHAR_IS_SPACE(b);
      break;
    case ITL_TOKEN_SPACE: should_break = !ITL_CHAR_IS_SPACE(b); break;
    default:              ITL_UNREACHABLE();
    }
    if (should_break) {
      break;
    }

    steps += 1;

    if (backwards && i > 0) {
      i -= 1;
    } else if (!backwards && i < str->length - 1) {
      i += 1;
    } else {
      break;
    }
  }

  ITL_TRACELN("mode: %d, steps: %zu\n", token_kind, steps);

  return steps;
}

#define ITL_LE_STEPS_TO_TOKEN_FORWARD(le)                                      \
  itl_string_steps_to_token((le)->line, (le)->cursor_position, false)

#define ITL_LE_STEPS_TO_TOKEN_BACKWARD(le)                                     \
  itl_string_steps_to_token((le)->line, (le)->cursor_position, true)

#define ITL_LE_CURSOR_IS_ON_SPACE(le)                                          \
  ITL_CHAR_IS_SPACE((le)->line->chars[(le)->cursor_position].bytes[0])

ITL_DEF void
itl_le_clear_line(itl_le_t *le)
{
  itl_string_clear(le->line);
  le->cursor_position = 0;
  /* A cleared line has no suggestion, so the sticky ghost target resets and the
     next input picks a fresh one rather than re-deriving the old target. */
  itl_g_ghost_sticky_target[0] = '\0';
}

/* Saves the edited draft line the first time navigation leaves it, so stepping
   back past the newest entry can restore what the user was typing. */
ITL_DEF void
itl_history_save_draft(itl_le_t *le)
{
  if (le->history_selected_index != ITL_HISTORY_NONE) {
    return;
  }
  if (itl_g_history_draft == NULL) {
    itl_g_history_draft = itl_string_alloc();
  }
  itl_string_copy(itl_g_history_draft, le->line);
}

/* Restores the saved draft line and returns the editor to the draft state. */
ITL_DEF void
itl_history_restore_draft(itl_le_t *le)
{
  itl_g_redo_count = 0;
  itl_le_clear_line(le);
  if (itl_g_history_draft != NULL) {
    itl_string_copy(le->line, itl_g_history_draft);
  }
  le->cursor_position        = le->line->length;
  le->history_selected_index = ITL_HISTORY_NONE;
}

ITL_DEF bool
itl_history_ensure_read_buffer(void);
ITL_DEF bool
itl_history_decode_entry_buffered(size_t  offset,
                                  char   *decoded,
                                  size_t  capacity,
                                  size_t *decoded_size_out);
ITL_DEF bool
itl_history_read_entry_buffered(size_t offset, itl_string_t *out);

/* Replaces the editor line with the currently selected entry from the private
   history snapshot. */
ITL_DEF void
itl_history_show_selected(itl_le_t *le)
{
  size_t offset = itl_history_index_to_offset(le->history_selected_index);

  itl_g_redo_count = 0;
  itl_le_clear_line(le);
  if (itl_history_read_entry_buffered(offset, le->line)) {
    le->cursor_position = le->line->length;
  } else {
    /* The entry could not be read, so fall back to the draft instead of leaving
       a blank line selected with the index still advanced. */
    itl_history_restore_draft(le);
  }
}

ITL_DEF void
itl_g_history_get_prev(itl_le_t *le)
{
  if (itl_g_history_count == 0) {
    return;
  }

  if (le->history_selected_index == ITL_HISTORY_NONE) {
    /* Leaving the draft for the first time jumps to the newest entry. */
    itl_history_save_draft(le);
    le->history_selected_index = itl_g_history_count - 1;
  } else if (le->history_selected_index > 0) {
    le->history_selected_index -= 1;
  } else {
    return; /* Already at the oldest navigable entry. */
  }

  itl_history_show_selected(le);
}

ITL_DEF void
itl_g_history_get_next(itl_le_t *le)
{
  if (le->history_selected_index == ITL_HISTORY_NONE) {
    return;
  }

  if (le->history_selected_index + 1 < itl_g_history_count) {
    le->history_selected_index += 1;
    itl_history_show_selected(le);
  } else {
    /* Stepping past the newest entry restores the draft line. */
    itl_history_restore_draft(le);
  }
}

/* Scans the history from the given index toward older or newer entries and
   stores the first entry that begins with the typed prefix and differs from the
   line shown now. A start index outside the history finds nothing. */
ITL_DEF bool
itl_history_find_prefixed(size_t      from,
                          bool        is_backwards,
                          const char *current,
                          size_t     *found_out)
{
  static ITL_EDITOR_BUFFER char entry_cstr[ITL_STRING_MAX_LEN + 1];
  size_t                        index          = from;
  size_t                        current_length = strlen(current);

  if (!itl_history_ensure_read_buffer()) {
    return false;
  }

  while (index < itl_g_history_count) {
    size_t entry_len = 0;

    if (itl_history_decode_entry_buffered(itl_history_index_to_offset(index),
                                          entry_cstr, sizeof(entry_cstr),
                                          &entry_len) &&
        entry_len >= itl_g_history_prefix_length &&
        memcmp(entry_cstr, itl_g_history_prefix, itl_g_history_prefix_length) ==
            0 &&
        !(entry_len == current_length &&
          memcmp(entry_cstr, current, entry_len) == 0))
    {
      *found_out = index;
      return true;
    }

    if (is_backwards) {
      if (index == 0) {
        break;
      }
      index -= 1;
    } else {
      index += 1;
    }
  }

  return false;
}

/* Up on a non-empty line recalls the next older entry that begins with the text
   typed before the first Up. Returns false when the line is not eligible, so
   the caller falls back to plain history navigation. */
ITL_DEF bool
itl_g_history_prefix_get_prev(itl_le_t *le)
{
  char current[ITL_STRING_MAX_LEN + 1];
  bool is_continuing =
      le->history_selected_index != ITL_HISTORY_NONE &&
      le->history_selected_index == itl_g_history_prefix_selected;
  size_t from;
  size_t found;

  if (itl_string_to_cstr(le->line, current, sizeof(current)) != TL_SUCCESS) {
    return false;
  }

  if (is_continuing) {
    from = le->history_selected_index - 1;
  } else {
    if (le->history_selected_index != ITL_HISTORY_NONE || le->line->length == 0)
    {
      return false;
    }
    memcpy(itl_g_history_prefix, current, strlen(current) + 1);
    itl_g_history_prefix_length = strlen(current);
    from                        = itl_g_history_count - 1;
  }

  if (!itl_history_find_prefixed(from, true, current, &found)) {
    return true; /* No older match, so the line stays as it is. */
  }

  if (!is_continuing) {
    itl_history_save_draft(le);
  }
  le->history_selected_index    = found;
  itl_g_history_prefix_selected = found;
  itl_history_show_selected(le);

  return true;
}

/* Down continues a prefix search toward newer entries and restores the typed
   draft once none is left. Returns false when no prefix search is under way. */
ITL_DEF bool
itl_g_history_prefix_get_next(itl_le_t *le)
{
  char   current[ITL_STRING_MAX_LEN + 1];
  size_t found;

  if (le->history_selected_index == ITL_HISTORY_NONE ||
      le->history_selected_index != itl_g_history_prefix_selected ||
      itl_string_to_cstr(le->line, current, sizeof(current)) != TL_SUCCESS)
  {
    return false;
  }

  if (itl_history_find_prefixed(le->history_selected_index + 1, false, current,
                                &found))
  {
    le->history_selected_index    = found;
    itl_g_history_prefix_selected = found;
    itl_history_show_selected(le);
  } else {
    itl_history_restore_draft(le);
  }

  return true;
}

#define ITL_CHAR_BUFFER_INIT_SIZE 256

typedef struct itl_char_buf itl_char_buf_t;

struct itl_char_buf
{
  char  *data;
  size_t size;
  size_t capacity;
};

ITL_DEF void
itl_char_buf_init(itl_char_buf_t *cb)
{
  cb->size     = 0;
  cb->capacity = ITL_CHAR_BUFFER_INIT_SIZE;
  cb->data     = (char *) itl_malloc(sizeof(char) * cb->capacity);
}

ITL_DEF itl_char_buf_t *
itl_char_buf_alloc(void)
{
  itl_char_buf_t *cb = (itl_char_buf_t *) itl_malloc(sizeof(itl_char_buf_t));
  itl_char_buf_init(cb);
  return cb;
}

#define ITL_CHAR_BUF_FREE(cb)                                                  \
  do {                                                                         \
    ITL_FREE(cb->data);                                                        \
    ITL_FREE(cb);                                                              \
  } while (0)

#define ITL_CHAR_BUF_REALLOC_CAPACITY(old_capacity) (old_capacity * 2)

/* Grow the buffer to hold at least needed bytes in one reallocation. A bulk
   load reserves up front rather than doubling through repeated appends. */
ITL_DEF void
itl_char_buf_reserve(itl_char_buf_t *cb, size_t needed)
{
  if (cb->capacity >= needed) {
    return;
  }

  if (cb->capacity == 0) {
    cb->capacity = ITL_CHAR_BUFFER_INIT_SIZE;
  }

  while (cb->capacity < needed) {
    cb->capacity = ITL_CHAR_BUF_REALLOC_CAPACITY(cb->capacity);
  }

  cb->data = (char *) itl_realloc(cb->data, cb->capacity);
}

ITL_DEF void
itl_history_read_fd_invalidate(void)
{
  if (itl_g_history_read_buffer != NULL) {
    ITL_CHAR_BUF_FREE(itl_g_history_read_buffer);
    itl_g_history_read_buffer = NULL;
  }
  itl_g_history_read_buffer_loaded       = false;
  itl_g_history_read_buffer_offset       = 0;
  itl_g_history_read_buffer_start        = 0;
  itl_g_ghost_history_miss_prefix[0]     = '\0';
  itl_g_ghost_history_miss_prefix_length = 0;
}

/* Loads the whole history file into itl_g_history_read_buffer once. The ghost
   and search scans then decode each entry from memory rather than reading the
   file per entry. A failure to open or seek is recorded and not retried until
   the next invalidation. A failure while reading or closing invalidates the
   buffer. The following call loads again. Returns true when the buffer holds
   the file. */
ITL_DEF bool
itl_history_ensure_read_buffer(void)
{
  ITL_FILE file;
  long     file_size;
  size_t   retained_offset;
  size_t   retained_size;
  size_t   total_read = 0;

  if (itl_g_history_read_buffer_loaded) {
    return itl_g_history_read_buffer != NULL;
  }
  itl_g_history_read_buffer_loaded = true;

  if (itl_g_history_path == NULL) {
    return false;
  }

  file = ITL_FILE_OPEN_FOR_READ(itl_g_history_path);
  if (ITL_FILE_IS_BAD(file)) {
    return false;
  }

  file_size = ITL_FILE_SEEK_END(file);
  if (file_size < 0) {
    ITL_FILE_CLOSE(file);
    return false;
  }
  retained_offset =
      itl_g_history_count > 0
          ? itl_history_index_to_offset(0)
          : (itl_g_history_ends_with_newline ? (size_t) file_size : 0);
  if (retained_offset > (size_t) file_size ||
      !ITL_FILE_SEEK(file, retained_offset))
  {
    ITL_FILE_CLOSE(file);
    return false;
  }
  retained_size = (size_t) file_size - retained_offset;

  itl_g_history_read_buffer = itl_char_buf_alloc();

  /* The retained bytes and one spare are the whole load, so the cache is sized
     to them exactly. Doubling would hold up to twice the file. */
  itl_g_history_read_buffer->capacity = retained_size + 1;
  itl_g_history_read_buffer->data     = (char *) itl_realloc(
      itl_g_history_read_buffer->data, itl_g_history_read_buffer->capacity);

  while (total_read < retained_size) {
    int read_amount =
        (int) ITL_READ(file, itl_g_history_read_buffer->data + total_read,
                       retained_size - total_read);
    if (read_amount < 0 && errno == EINTR) {
      continue;
    }
    if (read_amount <= 0) {
      ITL_FILE_CLOSE(file);
      itl_history_read_fd_invalidate();
      return false;
    }
    total_read += (size_t) read_amount;
  }
  if (ITL_FILE_CLOSE(file) != 0) {
    itl_history_read_fd_invalidate();
    return false;
  }

  itl_g_history_read_buffer->size  = total_read;
  itl_g_history_read_buffer_offset = retained_offset;
  itl_g_history_read_buffer_start  = 0;
  return true;
}

ITL_DEF bool
itl_history_decode_entry_bytes(const char *buffer_data,
                               size_t      buffer_size,
                               size_t      offset,
                               char       *decoded,
                               size_t      capacity,
                               size_t     *decoded_size_out);

ITL_DEF bool
itl_history_decode_entry_buffered(size_t  offset,
                                  char   *decoded,
                                  size_t  capacity,
                                  size_t *decoded_size_out)
{
  size_t      buffer_size = itl_g_history_read_buffer->size;
  const char *buffer_data = itl_g_history_read_buffer->data;

  if (offset < itl_g_history_read_buffer_offset) return false;
  offset -= itl_g_history_read_buffer_offset;
  if (offset < itl_g_history_read_buffer_start || offset > buffer_size) {
    return false;
  }

  return itl_history_decode_entry_bytes(buffer_data, buffer_size, offset,
                                        decoded, capacity, decoded_size_out);
}

ITL_DEF bool
itl_history_decode_entry_bytes(const char *buffer_data,
                               size_t      buffer_size,
                               size_t      offset,
                               char       *decoded,
                               size_t      capacity,
                               size_t     *decoded_size_out)
{
  size_t decoded_size      = 0;
  bool   is_escape_pending = false;
  size_t i;

  if (capacity == 0) return false;
  if (offset > buffer_size) return false;

  for (i = offset; i < buffer_size; ++i) {
    uint8_t ch = (uint8_t) buffer_data[i];

    if (is_escape_pending) {
      is_escape_pending = false;
      if (ch == 'n') {
        ch = 0x0A;
      } else if (ch != '\\') {
        if (decoded_size + 1 >= capacity) return false;
        decoded[decoded_size++] = '\\';
      }
    } else if (ch == '\\') {
      is_escape_pending = true;
      continue;
    } else if (ch == '\n') {
      break;
    } else if (ch == '\r' && i + 1 < buffer_size && buffer_data[i + 1] == '\n')
    {
      /* The record was written with CRLF endings. A carriage return anywhere
         else is entry data. */
      continue;
    }

    if (decoded_size + 1 >= capacity) return false;
    decoded[decoded_size++] = (char) ch;
  }

  decoded[decoded_size] = '\0';
  *decoded_size_out     = decoded_size;
  return true;
}

/* Loads the entry that starts at byte offset into out through the read
   buffer, as the history keys do. Returns false when the file cannot be read
   or the entry is not valid UTF-8. */
ITL_DEF bool
itl_history_read_entry_buffered(size_t offset, itl_string_t *out)
{
  char   decoded[ITL_STRING_MAX_LEN + 1];
  size_t decoded_size;

  if (!itl_history_ensure_read_buffer() ||
      !itl_history_decode_entry_buffered(offset, decoded, sizeof(decoded),
                                         &decoded_size))
  {
    return false;
  }

  return itl_string_from_bytes(out, decoded, decoded_size);
}

ITL_DEF void
itl_char_buf_append_bytes(itl_char_buf_t *cb, const char *data, size_t size)
{
  /* An empty buffer may have no storage yet, and memcpy takes no NULL. */
  if (size == 0) {
    return;
  }
  itl_char_buf_reserve(cb, cb->size + size);

  memcpy(cb->data + cb->size, data, size);
  cb->size += size;
}

ITL_DEF void
itl_char_buf_append_cstr(itl_char_buf_t *cb, const char *cstr)
{
  itl_char_buf_append_bytes(cb, cstr, strlen(cstr));
}

ITL_DEF void
itl_char_buf_append_size_t(itl_char_buf_t *cb, size_t n)
{
  size_t new_size, i;
  size_t data_len = 0, data_copy = n;

  do {
    data_len += 1;
    data_copy /= 10;
  } while (data_copy > 0);

  new_size = cb->size + data_len;

  itl_char_buf_reserve(cb, new_size);

  /* Digits are put in reverse order */
  for (i = new_size; i > cb->size; --i) {
    cb->data[i - 1] = (char) (n % 10) + '0';
    n /= 10;
  }

  cb->size = new_size;
}

ITL_DEF tl_status_code
itl_char_buf_append_string(itl_char_buf_t *cb, const itl_string_t *str)
{
  char *data;

  itl_char_buf_reserve(cb, cb->size + str->size + 1);

  data = cb->data + (cb->size * sizeof(char));
  ITL_TRY(itl_string_to_cstr(str, data, str->size + 1) == TL_SUCCESS,
          return TL_ERROR_SIZE);
  cb->size += str->size; /* Ignore null at the end */

  return TL_SUCCESS;
}

ITL_DEF void
itl_char_buf_append_byte(itl_char_buf_t *cb, uint8_t data)
{
  itl_char_buf_reserve(cb, cb->size + 1);

  cb->data[cb->size] = (char) data;
  cb->size += 1;
}

ITL_DEF void
itl_history_append_read_buffer(size_t      previous_file_size,
                               const char *data,
                               size_t      data_size)
{
  size_t retained_offset;
  size_t discarded_size;

  if (!itl_g_history_read_buffer_loaded) return;
  if (itl_g_history_read_buffer == NULL) {
    itl_g_history_read_buffer        = itl_char_buf_alloc();
    itl_g_history_read_buffer_offset = previous_file_size;
    itl_g_history_read_buffer_start  = 0;
  }
  if (itl_g_history_read_buffer_offset + itl_g_history_read_buffer->size !=
      previous_file_size)
  {
    itl_history_read_fd_invalidate();
    return;
  }

  itl_char_buf_reserve(itl_g_history_read_buffer,
                       itl_g_history_read_buffer->size + data_size);
  memcpy(itl_g_history_read_buffer->data + itl_g_history_read_buffer->size,
         data, data_size);
  itl_g_history_read_buffer->size += data_size;

  if (itl_g_history_count == 0) return;
  retained_offset = itl_g_history_offsets[itl_g_history_head];
  if (retained_offset < itl_g_history_read_buffer_offset ||
      retained_offset >
          itl_g_history_read_buffer_offset + itl_g_history_read_buffer->size)
  {
    itl_history_read_fd_invalidate();
    return;
  }

  itl_g_history_read_buffer_start =
      retained_offset - itl_g_history_read_buffer_offset;
  if (itl_g_history_read_buffer_start <= itl_g_history_read_buffer->size / 2) {
    return;
  }

  discarded_size = itl_g_history_read_buffer_start;
  memmove(itl_g_history_read_buffer->data,
          itl_g_history_read_buffer->data + discarded_size,
          itl_g_history_read_buffer->size - discarded_size);
  itl_g_history_read_buffer->size -= discarded_size;
  itl_g_history_read_buffer_offset += discarded_size;
  itl_g_history_read_buffer_start = 0;
}

ITL_DEF void
itl_char_buf_append_spaces(itl_char_buf_t *cb, size_t count)
{
  /* The padding for a wrapped continuation row grows the buffer once and fills
     with one memset rather than a per-space capacity check. */
  itl_char_buf_reserve(cb, cb->size + count);

  memset(cb->data + cb->size, ' ', count);
  cb->size += count;
}

/* The reset that closes every colored span, matching the ghost text's own
   reset. Each span carries its own opening SGR from the host. */
#define ITL_HIGHLIGHT_RESET "\x1b[0m"

/* The grey of every secondary text the editor writes for itself, the ghost
   suggestion, a candidate description, and the menu rows. */
#define ITL_DIM_SGR "\x1b[90m"
/* The shaded background of a tab and of the blanks that end a line in the
   full-screen layout, and the default background that ends the shading. Both
   keep the color and the intensity of the span around them. */
#define ITL_SHADED_BLANK_SGR       "\x1b[48;5;237m"
#define ITL_DEFAULT_BACKGROUND_SGR "\x1b[49m"
/* The text typed into a minibuffer, in light green. */
#define ITL_MINIBUFFER_SGR "\x1b[92m"

/* Whether the colored parts of the editor output are written. The host clears
   it for a session that refuses color. */
ITL_DEF ITL_THREAD_LOCAL int itl_g_colors_enabled = 1;

/* The escape sequence to write, or the empty string once color is refused. */
ITL_DEF const char *
itl_color_sequence(const char *sequence)
{
  return itl_g_colors_enabled ? sequence : "";
}

ITL_DEF tl_highlight_span
itl_minibuffer_input_span(size_t start, size_t end)
{
  tl_highlight_span span = {start, end, itl_color_sequence(ITL_MINIBUFFER_SGR)};

  return span;
}

/* Append the visible notation of a control byte or codepoint: caret notation
   below 0x80 and a hex escape at or above it, which also stands for a byte
   that starts no valid UTF-8 sequence. */
ITL_DEF void
itl_char_buf_append_notation(itl_char_buf_t *cb, uint32_t value)
{
  static const char hex_digits[] = "0123456789abcdef";

  if (value < 0x80) {
    itl_char_buf_append_byte(cb, '^');
    itl_char_buf_append_byte(cb, (uint8_t) (value ^ 0x40));
    return;
  }

  itl_char_buf_append_byte(cb, '\\');
  itl_char_buf_append_byte(cb, 'x');
  itl_char_buf_append_byte(cb, (uint8_t) hex_digits[(value >> 4) & 0x0F]);
  itl_char_buf_append_byte(cb, (uint8_t) hex_digits[value & 0x0F]);
}

/* Shade the cell under the cursor with an erase sequence that writes no
   character. Text copied from the terminal stays empty there. */
ITL_DEF void
itl_char_buf_append_shaded_cell(itl_char_buf_t *cb)
{
  if (!itl_g_colors_enabled) {
    return;
  }

  itl_char_buf_append_cstr(cb, ITL_SHADED_BLANK_SGR "\x1b[1X");
  itl_char_buf_append_cstr(cb, ITL_DEFAULT_BACKGROUND_SGR);
}

/* Append one character of the edited line as itl_char_line_width counts it.
   A tab is drawn as spaces on a shaded background. */
ITL_DEF void
itl_char_buf_append_line_char(itl_char_buf_t *cb, itl_utf8_t ch)
{
  if (ch.size == 1 && ch.bytes[0] == 0x09) {
    itl_char_buf_append_cstr(cb, itl_color_sequence(ITL_SHADED_BLANK_SGR));
    itl_char_buf_append_spaces(cb, ITL_TAB_WIDTH);
    itl_char_buf_append_cstr(cb,
                             itl_color_sequence(ITL_DEFAULT_BACKGROUND_SGR));
    return;
  }
  if (!(ch.size == 1 && ch.bytes[0] == 0x0A) &&
      itl_char_has_visible_notation(ch))
  {
    itl_char_buf_append_notation(cb, itl_utf8_codepoint(ch));
    return;
  }

  itl_char_buf_append_bytes(cb, (const char *) ch.bytes, ch.size);
}

/* Report the byte length and the drawn column width of the codepoint that
   starts the text. A byte that begins no valid sequence is one byte drawn as
   a hex escape, and a control draws in its notation, so every byte belongs to
   exactly one step and none reaches the terminal raw. The host counts its
   spans over the same raw bytes. is_after_joiner carries the joiner state
   from one step to the next, as itl_line_char_width counts it. */
ITL_DEF void
itl_visible_step(const char *text,
                 size_t      byte_length,
                 bool       *is_after_joiner,
                 size_t     *out_bytes,
                 size_t     *out_width)
{
  itl_utf8_t ch;
  bool       was_after_joiner = *is_after_joiner;

  *out_bytes       = 1;
  *out_width       = ITL_HEX_NOTATION_WIDTH;
  *is_after_joiner = false;

  if (!itl_utf8_decode_at(text, byte_length, &ch)) {
    return;
  }

  *out_bytes       = ch.size;
  *is_after_joiner = itl_char_is_zero_width_joiner(ch);
  if (itl_char_has_visible_notation(ch)) {
    *out_width =
        ch.size == 1 ? ITL_CARET_NOTATION_WIDTH : ITL_HEX_NOTATION_WIDTH;
  } else if (was_after_joiner && ch.size > 1) {
    *out_width = 0;
  } else {
    *out_width = itl_char_width(ch);
  }
}

/* Append one step of text that itl_visible_step measured. */
ITL_DEF void
itl_char_buf_append_visible_step(itl_char_buf_t *cb,
                                 const char     *text,
                                 size_t          step_bytes)
{
  uint8_t first = (uint8_t) text[0];

  if (step_bytes == 1 && (first < 0x20 || first >= 0x7F)) {
    itl_char_buf_append_notation(cb, first);
    return;
  }

  if (step_bytes == 2 && first == 0xC2 && (uint8_t) text[1] < 0xA0) {
    itl_char_buf_append_notation(cb, (uint8_t) text[1]);
    return;
  }

  itl_char_buf_append_bytes(cb, text, step_bytes);
}

/* The drawn width of the first length bytes of text. */
ITL_DEF size_t
itl_visible_width(const char *text, size_t length)
{
  size_t offset          = 0;
  size_t width           = 0;
  bool   is_after_joiner = false;

  while (offset < length) {
    size_t step_bytes = 0;
    size_t step_width = 0;

    itl_visible_step(text + offset, length - offset, &is_after_joiner,
                     &step_bytes, &step_width);
    offset += step_bytes;
    width += step_width;
  }

  return width;
}

/* Append the leading part of the first length bytes of text that fits in
   width columns and return the columns drawn. A double-width character that
   starts inside the last column is still drawn when should_allow_overrun is
   set, so the columns drawn can exceed the width by one. */
ITL_DEF size_t
itl_char_buf_append_visible(itl_char_buf_t *cb,
                            const char     *text,
                            size_t          length,
                            size_t          width,
                            bool            should_allow_overrun)
{
  size_t offset          = 0;
  size_t drawn           = 0;
  bool   is_after_joiner = false;

  while (offset < length) {
    size_t step_bytes = 0;
    size_t step_width = 0;

    itl_visible_step(text + offset, length - offset, &is_after_joiner,
                     &step_bytes, &step_width);
    if (step_width > 0 &&
        (should_allow_overrun ? drawn >= width : drawn + step_width > width))
    {
      break;
    }
    itl_char_buf_append_visible_step(cb, text + offset, step_bytes);
    offset += step_bytes;
    drawn += step_width;
  }

  return drawn;
}

/* Appends a string with each newline written as backslash n and each backslash
   doubled, so a multiline entry survives the newline-delimited history file. */
ITL_DEF void
itl_char_buf_append_string_escaped(itl_char_buf_t *cb, const itl_string_t *str)
{
  size_t i;
  size_t position;

  /* Only a single byte rune is ever escaped, so twice the byte count is the
     worst case and one reservation covers the whole append. */
  itl_char_buf_reserve(cb, cb->size + str->size * 2);
  position = cb->size;

  for (i = 0; i < str->length; ++i) {
    itl_utf8_t ch = str->chars[i];

    if (ITL_LE_IS_NEWLINE(ch)) {
      cb->data[position]     = '\\';
      cb->data[position + 1] = 'n';
      position += 2;
    } else if (ITL_LE_IS_BACKSLASH(ch)) {
      cb->data[position]     = '\\';
      cb->data[position + 1] = '\\';
      position += 2;
    } else {
      memcpy(cb->data + position, ch.bytes, ch.size);
      position += ch.size;
    }
  }

  cb->size = position;
}

#define ITL_CHAR_BUF_CLEAR(cb) (cb)->size = 0

/* Writes the whole span, retrying an interrupted call and resuming a partial
   write. The returned count is short only when the write failed. */
ITL_DEF size_t
itl_write_all(ITL_FILE file, const char *data, size_t size)
{
  size_t total_written = 0;

  while (total_written < size) {
    int written =
        (int) ITL_WRITE(file, data + total_written, size - total_written);
    if (written < 0 && errno == EINTR) {
      continue;
    }
    if (written <= 0) break;
    total_written += (size_t) written;
  }

  return total_written;
}

#if !defined NDEBUG
typedef void (*itl_debug_frame_sink_fn)(const char *data, size_t size);
ITL_DEF ITL_THREAD_LOCAL itl_debug_frame_sink_fn itl_g_debug_frame_sink = NULL;
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_debug_output_drain_count          = 0;
#endif

/* Wait until a loading-only frame has left the terminal output queue before
   synchronous result gathering can enqueue the replacement frame. Terminal
   drain failures do not make completion fail. */
ITL_DEF void
itl_terminal_drain_output(void)
{
#if !defined NDEBUG
  itl_g_debug_output_drain_count += 1;
  if (itl_g_debug_frame_sink != NULL) {
    return;
  }
#endif

#if defined ITL_POSIX
  int previous_errno = errno;
  int result;

  do {
    result = tcdrain(STDOUT_FILENO);
  } while (result < 0 && errno == EINTR);
  errno = previous_errno;
#endif
}

ITL_DEF ITL_THREAD_LOCAL itl_char_buf_t itl_g_frame_batch       = ITL_ZERO_INIT;
ITL_DEF ITL_THREAD_LOCAL size_t         itl_g_frame_batch_depth = 0;

#define ITL_SYNC_UPDATE_BEGIN "\x1b[?2026h"
#define ITL_SYNC_UPDATE_END   "\x1b[?2026l"

ITL_DEF bool
itl_frame_batch_is_synchronized(void)
{
#if !defined NDEBUG
  if (itl_g_debug_frame_sink != NULL) {
    return false;
  }
#endif

  return itl_term_supports_decorations() != 0;
}

ITL_DEF bool
itl_frame_batch_write(void)
{
  itl_char_buf_t *batch = &itl_g_frame_batch;
  bool            is_written;

  if (batch->size == 0) {
    return true;
  }

  if (itl_frame_batch_is_synchronized()) {
    itl_char_buf_append_cstr(batch, ITL_SYNC_UPDATE_END);
  }

#if !defined NDEBUG
  if (itl_g_debug_frame_sink != NULL) {
    itl_g_debug_frame_sink(batch->data, batch->size);
    batch->size = 0;
    return true;
  }
#endif

  is_written  = itl_tty_write_all(batch->data, batch->size) == batch->size;
  batch->size = 0;

  return is_written;
}

ITL_DEF void
itl_frame_batch_begin(void)
{
  itl_g_frame_batch_depth += 1;
}

ITL_DEF void
itl_frame_batch_end(void)
{
  TL_ASSERT(itl_g_frame_batch_depth > 0);

  itl_g_frame_batch_depth -= 1;
  if (itl_g_frame_batch_depth == 0) {
    (void) itl_frame_batch_write();
  }
}

/* Frees the bytes of cb and leaves it empty. */
ITL_DEF void
itl_char_buf_release(itl_char_buf_t *cb)
{
  if (cb->data != NULL) {
    ITL_FREE(cb->data);
  }
  cb->data     = NULL;
  cb->size     = 0;
  cb->capacity = 0;
}

/* The number of nonempty flushes, which tells the full-screen layout whether
   anything else reached the terminal since its last frame. */
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_flush_count = 0;

/* Sends one finished frame to the terminal. An empty frame writes nothing,
   because a zero-length write carries no meaning here. */
ITL_DEF bool
itl_char_buf_flush(itl_char_buf_t *cb)
{
  if (cb->size == 0) {
    return true;
  }

  itl_g_flush_count += 1;

  /* A terminal that supports it paints each frame, or each open batch, in one
     update. */
  if (itl_g_frame_batch_depth > 0 || itl_frame_batch_is_synchronized()) {
    if (itl_g_frame_batch.size == 0 && itl_frame_batch_is_synchronized()) {
      itl_char_buf_append_cstr(&itl_g_frame_batch, ITL_SYNC_UPDATE_BEGIN);
    }
    itl_char_buf_append_bytes(&itl_g_frame_batch, cb->data, cb->size);

    return itl_g_frame_batch_depth > 0 || itl_frame_batch_write();
  }

#if !defined NDEBUG
  if (itl_g_debug_frame_sink != NULL) {
    itl_g_debug_frame_sink(cb->data, cb->size);
    return true;
  }
#endif

  return itl_tty_write_all(cb->data, cb->size) == cb->size;
}

#define ITL_CHAR_BUF_DUMP(cb) (void) itl_char_buf_flush(cb)

#define ITL_TTY_HIDE_CURSOR(buffer)                                            \
  itl_char_buf_append_cstr(buffer, "\x1b[?25l")

#define ITL_TTY_SHOW_CURSOR(buffer)                                            \
  itl_char_buf_append_cstr(buffer, "\x1b[?25h")

ITL_DEF void
itl_char_buf_append_csi(itl_char_buf_t *cb, size_t parameter, char final_byte)
{
  char   sequence[24];
  size_t begin = sizeof(sequence) - 1;

  sequence[begin] = final_byte;

  do {
    begin -= 1;
    sequence[begin] = (char) ('0' + parameter % 10);
    parameter /= 10;
  } while (parameter > 0);

  begin -= 2;
  sequence[begin]     = '\x1b';
  sequence[begin + 1] = '[';

  itl_char_buf_append_bytes(cb, sequence + begin, sizeof(sequence) - begin);
}

#define ITL_TTY_MOVE_TO_COLUMN(buffer, col)                                    \
  itl_char_buf_append_csi(buffer, (size_t) (col), 'G')

#define ITL_TTY_MOVE_FORWARD(buffer, steps)                                    \
  itl_char_buf_append_csi(buffer, (size_t) (steps), 'C')

#define ITL_TTY_MOVE_UP(buffer, rows)                                          \
  itl_char_buf_append_csi(buffer, (size_t) (rows), 'A')

#define ITL_TTY_MOVE_DOWN(buffer, rows)                                        \
  itl_char_buf_append_csi(buffer, (size_t) (rows), 'B')

#define ITL_TTY_CLEAR_WHOLE_LINE(buffer)                                       \
  itl_char_buf_append_cstr(buffer, "\r\x1b[0K")

#define ITL_TTY_CLEAR_TO_END(buffer) itl_char_buf_append_cstr(buffer, "\x1b[K")

/* Erases from the cursor to the end of the display, used on resize where the
   reflowed row counts can no longer be trusted. */
#define ITL_TTY_CLEAR_BELOW(buffer) itl_char_buf_append_cstr(buffer, "\x1b[0J")

#define ITL_TTY_GOTO_HOME(buffer) itl_char_buf_append_cstr(buffer, "\x1b[H")

#define ITL_TTY_ERASE_SCREEN(buffer) itl_char_buf_append_cstr(buffer, "\033[2J")

/* Toggling autowrap lets the renderer place its own line breaks without the
   terminal also wrapping at the right edge, which would double the break. */
#define ITL_TTY_AUTOWRAP_OFF(buffer)                                           \
  itl_char_buf_append_cstr(buffer, "\x1b[?7l")
#define ITL_TTY_AUTOWRAP_ON(buffer) itl_char_buf_append_cstr(buffer, "\x1b[?7h")

/* If this is true, do not overwrite file on `history_dump_to_file()` */
ITL_DEF ITL_THREAD_LOCAL bool itl_g_history_file_is_bad = false;
/* The errno of the I/O failure that made the history file bad, or 0 when its
   contents are not valid history. */
ITL_DEF ITL_THREAD_LOCAL int itl_g_history_file_errno = 0;

/* Records the byte offset of one entry in the ring, evicting the oldest when
   the configured limit is full. */
ITL_DEF void
itl_history_push_offset(size_t offset, size_t durable_offset)
{
  size_t slot;

  if (itl_g_history_limit == 0) return;

  slot = (itl_g_history_head + itl_g_history_count) % (TL_HISTORY_MAX_SIZE);
  itl_g_history_offsets[slot]         = offset;
  itl_g_history_durable_offsets[slot] = durable_offset;

  if (itl_g_history_count < itl_g_history_limit) {
    itl_g_history_count += 1;
  } else {
    itl_g_history_head = (itl_g_history_head + 1) % (TL_HISTORY_MAX_SIZE);
  }
}

/* Drops the offset ring and the cached read descriptor. A scan calls this to
   start over, and an aborting scan calls it to abandon what it read. */
ITL_DEF void
itl_history_offsets_reset(void)
{
  itl_g_history_head        = 0;
  itl_g_history_count       = 0;
  itl_g_history_total_count = 0;
  itl_history_read_fd_invalidate();
}

/* Reports a byte that a text history file does not hold. The bytes are
   classified without ctype, because a locale decides which of them are control
   bytes and a history file has to read the same way everywhere. */
ITL_DEF bool
itl_history_is_binary_byte(uint8_t ch)
{
  return (ch < 0x20 && ch != '\t' && ch != '\v' && ch != '\f') || ch == 0x7f;
}

/* Tracks the decoded length of one history record as its bytes are scanned,
   counting the way itl_history_decode_entry_bytes() decodes them. */
typedef struct
{
  size_t decoded_size;
  bool   was_carriage_return;
} itl_history_record_meter_t;

ITL_DEF void
itl_history_record_meter_add(itl_history_record_meter_t *meter,
                             uint8_t                     ch,
                             bool                        was_escaped)
{
  if (was_escaped) {
    meter->decoded_size += ch == 'n' || ch == '\\' ? 1 : 2;
    meter->was_carriage_return = false;
    return;
  }
  meter->decoded_size += 1;
  meter->was_carriage_return = ch == '\r';
}

/* Reports whether the record that a newline ends fits the line buffer, and
   resets the meter for the next record. The decoder drops a carriage return
   before the newline, so it is not counted. */
ITL_DEF bool
itl_history_record_meter_end(itl_history_record_meter_t *meter)
{
  size_t decoded_size = meter->decoded_size;

  if (meter->was_carriage_return) decoded_size -= 1;
  meter->decoded_size        = 0;
  meter->was_carriage_return = false;

  return decoded_size <= ITL_STRING_MAX_LEN;
}

/* Scans the open file from the start, rebuilding the offset ring, the recorded
   file size, and the trailing-newline flag. A record longer than the line
   buffer is skipped and does not count as an event. Returns false on a read
   error or a non-text byte. Touches neither the path nor the draft. */
ITL_DEF bool
itl_history_scan_fd(ITL_FILE file)
{
  char                       file_buffer[ITL_HISTORY_FILE_BUFFER_SIZE];
  bool                       is_escape_pending = false;
  size_t                     entry_start       = 0;
  size_t                     file_pos          = 0;
  size_t                     retained_limit    = itl_g_history_limit;
  itl_history_record_meter_t meter             = {0, false};

  if (!ITL_FILE_SEEK(file, 0)) {
    return false;
  }

  itl_g_history_limit = TL_HISTORY_MAX_SIZE;
  itl_history_offsets_reset();

  for (;;) {
    int read_amount =
        (int) ITL_READ(file, file_buffer, ITL_HISTORY_FILE_BUFFER_SIZE);
    size_t i;

    if (read_amount < 0 && errno == EINTR) {
      continue;
    }
    if (read_amount < 0) {
      itl_history_offsets_reset();
      itl_g_history_limit = retained_limit;
      return false; /* Read error. */
    }
    if (read_amount == 0) {
      break; /* End of file. */
    }

    /* Walk the bytes counting entries, where one entry is one physical line.
       The escape state carries across chunk boundaries so only an unescaped
       newline ends an entry. */
    for (i = 0; i < (size_t) read_amount; ++i, ++file_pos) {
      uint8_t ch = (uint8_t) file_buffer[i];

      if (is_escape_pending) {
        is_escape_pending = false;
        itl_history_record_meter_add(&meter, ch, true);
        continue;
      }

      if (ch == '\\') {
        is_escape_pending = true;
        continue;
      }

      if (ch == '\n') {
        if (itl_history_record_meter_end(&meter)) {
          itl_history_push_offset(entry_start, entry_start);
          itl_g_history_total_count += 1;
        } else {
          ITL_TRACELN("skipping a history record longer than %d bytes at "
                      "offset %zu\n",
                      (int) ITL_STRING_MAX_LEN, entry_start);
        }
        entry_start = file_pos + 1;
        continue;
      }

      itl_history_record_meter_add(&meter, ch, false);
      if (ch == '\r') {
        continue;
      }

      if (itl_history_is_binary_byte(ch)) {
        ITL_TRACELN("non-text byte '%X' detected in history file at offset "
                    "%zu\n",
                    (uint8_t) ch, file_pos);
        errno = EINVAL;
        itl_history_offsets_reset();
        itl_g_history_limit = retained_limit;
        return false;
      }
    }
  }

  /* A trailing line without a final newline is ignored, since every written
     entry ends with a newline. Remember when the file did not end on a newline
     so the next append separates itself from that line. */
  itl_g_history_file_size = file_pos;
  itl_g_history_ends_with_newline = entry_start == file_pos;
  if (itl_g_history_count > retained_limit) {
    size_t removed_count = itl_g_history_count - retained_limit;
    itl_g_history_head =
        (itl_g_history_head + removed_count) % (TL_HISTORY_MAX_SIZE);
    itl_g_history_count = retained_limit;
    itl_history_read_fd_invalidate();
  }
  itl_g_history_limit = retained_limit;

  return true;
}

ITL_DEF bool
itl_history_search_snapshot_scan(const char *contents, size_t size)
{
  bool                       is_escape_pending = false;
  size_t                     entry_start       = 0;
  size_t                     position;
  itl_history_record_meter_t meter = {0, false};

  itl_g_history_search_snapshot.contents = contents;
  itl_g_history_search_snapshot.size     = size;
  itl_g_history_search_snapshot.count    = 0;

  for (position = 0; position < size; ++position) {
    uint8_t ch = (uint8_t) contents[position];

    if (is_escape_pending) {
      is_escape_pending = false;
      itl_history_record_meter_add(&meter, ch, true);
      continue;
    }
    if (ch == '\\') {
      is_escape_pending = true;
      continue;
    }
    if (ch == '\n') {
      if (!itl_history_record_meter_end(&meter)) {
        entry_start = position + 1;
        continue;
      }
      if (itl_g_history_search_snapshot.count ==
          itl_g_history_search_snapshot.capacity)
      {
        size_t capacity = itl_g_history_search_snapshot.capacity;

        if (capacity > SIZE_MAX / 2 / sizeof(size_t)) return false;
        capacity = capacity == 0 ? 256 : capacity * 2;
        itl_g_history_search_snapshot.offsets = (size_t *) itl_realloc(
            itl_g_history_search_snapshot.offsets, capacity * sizeof(size_t));
        itl_g_history_search_snapshot.capacity = capacity;
      }
      itl_g_history_search_snapshot
          .offsets[itl_g_history_search_snapshot.count++] = entry_start;
      entry_start                                         = position + 1;
      continue;
    }
    itl_history_record_meter_add(&meter, ch, false);
    if (ch == '\r') continue;
    if (itl_history_is_binary_byte(ch)) return false;
  }

  return true;
}

ITL_DEF void
itl_history_search_snapshot_begin(void)
{
  const char *contents = NULL;
  size_t      size     = 0;

  itl_history_search_snapshot_end();
  if (itl_g_history_search_snapshot_callback == NULL) return;
  if (!itl_g_history_search_snapshot_callback(&contents, &size)) return;
  if (contents == NULL && size != 0) {
    return;
  }
  if (!itl_history_search_snapshot_scan(contents, size)) {
    itl_history_search_snapshot_end();

    return;
  }

  itl_g_history_search_snapshot.is_active = true;
}

ITL_DEF void
itl_history_search_snapshot_end(void)
{
  if (itl_g_history_search_snapshot.offsets != NULL)
    ITL_FREE(itl_g_history_search_snapshot.offsets);
  if (itl_g_history_corpus.bytes != NULL) ITL_FREE(itl_g_history_corpus.bytes);
  if (itl_g_history_corpus.entries != NULL)
    ITL_FREE(itl_g_history_corpus.entries);
  if (itl_g_history_corpus.ordered != NULL)
    ITL_FREE(itl_g_history_corpus.ordered);

  memset(&itl_g_history_search_snapshot, 0,
         sizeof(itl_g_history_search_snapshot));
  memset(&itl_g_history_corpus, 0, sizeof(itl_g_history_corpus));
}

ITL_DEF size_t
itl_history_search_count(void)
{
  return itl_g_history_search_snapshot.is_active
             ? itl_g_history_search_snapshot.count
             : itl_g_history_count;
}

ITL_DEF size_t
itl_history_search_index_to_offset(size_t index)
{
  if (!itl_g_history_search_snapshot.is_active)
    return itl_history_index_to_offset(index);

  TL_ASSERT(index < itl_g_history_search_snapshot.count);
  return itl_g_history_search_snapshot.offsets[index];
}

ITL_DEF bool
itl_history_search_prepare(void)
{
  return itl_g_history_search_snapshot.is_active
             ? true
             : itl_history_ensure_read_buffer();
}

ITL_DEF bool
itl_history_search_decode_entry(size_t  offset,
                                char   *decoded,
                                size_t  capacity,
                                size_t *decoded_size_out)
{
  if (!itl_g_history_search_snapshot.is_active)
    return itl_history_decode_entry_buffered(offset, decoded, capacity,
                                             decoded_size_out);

  return itl_history_decode_entry_bytes(itl_g_history_search_snapshot.contents,
                                        itl_g_history_search_snapshot.size,
                                        offset, decoded, capacity,
                                        decoded_size_out);
}

/* Returns TL_SUCCESS or TL_ERROR, sets errno on failure. The loader scans the
   file once, keeps the most recent entry offsets, and freezes the encoded bytes
   into the shell's private snapshot. */
ITL_DEF tl_status_code
itl_history_load_from_file(const char *path)
{
  ITL_FILE file;
  size_t   path_len;

  itl_g_history_free();
  itl_g_history_file_is_bad = false;
  itl_g_history_file_errno  = 0;

  /* Keep the path so entries can be read, appended, and searched on the file
     directly. */
  path_len           = strlen(path);
  itl_g_history_path = (char *) itl_malloc(path_len + 1);
  memcpy(itl_g_history_path, path, path_len + 1);

  file = ITL_FILE_OPEN_FOR_READ(path);
  if (ITL_FILE_IS_BAD(file)) {
    ITL_TRACELN("could not open history file for load (%s): %s\n", path,
                strerror(errno));
    /* A missing file is not bad, the first append creates it. */
    if (errno != ENOENT) {
      itl_g_history_file_is_bad = true;
      itl_g_history_file_errno  = errno;
    }
    return TL_ERROR;
  }

  if (!itl_history_scan_fd(file)) {
    int scan_errno = errno;
    ITL_FILE_CLOSE(file);
    itl_g_history_free();
    itl_g_history_file_is_bad = true;
    errno = itl_g_history_file_errno = scan_errno;
    return TL_ERROR;
  }

  ITL_FILE_CLOSE(file);
  ITL_TRACELN("loaded %zu history entries, file size %zu\n",
              itl_g_history_count, itl_g_history_file_size);

  return TL_SUCCESS;
}

/* Appends an accepted command to the history file and records its offset.
   Entries of length one or zero are skipped. Consecutive duplicates are
   skipped unless the caller requests them. Returns true on a successful write
   or duplicate skip. Returns false when another entry is skipped or the write
   fails. */
ITL_DEF bool
itl_history_append_to_file(const itl_string_t *str,
                           bool                should_require_terminal,
                           bool                should_allow_duplicate)
{
  ITL_FILE       append_file;
  itl_char_buf_t buffer;
  const char    *durable_data;
  size_t         durable_size;
  long           real_end;
  long           actual_end;
  size_t         private_end;
  size_t         unterminated_offset;
  size_t         new_offset;
  bool           is_duplicate = false;
  bool           had_private_unterminated_tail;
  size_t         private_separator_size = 0;
  size_t         durable_separator_size = (size_t) -1;

  itl_g_last_history_event_number = 0;
  if (itl_g_history_path == NULL || itl_g_history_file_is_bad ||
      itl_g_history_limit == 0)
  {
    return false;
  }
  /* A non-interactive run reading from a pipe or a file leaves the history
     file untouched, so only a real terminal session records its commands. */
  if (should_require_terminal && !ITL_TTY_IS_TTY()) {
    return false;
  }
  if (str->length <= 1) {
    return false;
  }
  /* An oversized line is dropped from history, so a pasted blob does not bloat
     the file or slow the ghost scan that visits each entry. The line itself
     still runs, only its recall is skipped. */
  if (str->size > ITL_HISTORY_ENTRY_MAX_BYTES) {
    ITL_TRACELN("skipping oversized history entry, %zu bytes\n", str->size);
    return false;
  }

  /* The private snapshot, not the durable file tail, owns duplicate
     suppression and event numbering for this shell. */
  if (itl_g_history_count > 0) {
    char   newest[ITL_STRING_MAX_LEN];
    size_t newest_size;

    if (!itl_history_ensure_read_buffer()) return false;
    if (itl_history_decode_entry_buffered(
            itl_history_index_to_offset(itl_g_history_count - 1), newest,
            sizeof(newest), &newest_size))
    {
      is_duplicate = itl_string_equal_bytes(str, newest, newest_size);
    }
  }
  if (is_duplicate && !should_allow_duplicate) {
    itl_g_last_history_event_number = itl_g_history_total_count;
    return true;
  }

  /* An unterminated tail is scanned in the read buffer, which an empty
     history has not loaded yet. */
  if (!itl_g_history_ends_with_newline && !itl_history_ensure_read_buffer()) {
    return false;
  }

  private_end =
      itl_g_history_read_buffer == NULL
          ? 0
          : itl_g_history_read_buffer_offset + itl_g_history_read_buffer->size;
  unterminated_offset = private_end;

  /* The escaped entry and its two separators are the whole record, so the
     encode grows the buffer at most once. */
  itl_char_buf_init(&buffer);
  itl_char_buf_reserve(&buffer, str->size * 2 + 3);
  itl_char_buf_append_bytes(&buffer, "\\\n", 2);

  /* When the file does not end on a newline, write a separator first so the new
     entry starts its own physical line instead of gluing onto the previous one.
   */
  had_private_unterminated_tail = !itl_g_history_ends_with_newline;
  if (had_private_unterminated_tail) {
    size_t position;
    bool   is_escape_pending = false;

    unterminated_offset = itl_g_history_read_buffer_offset;
    for (position = 0; position < itl_g_history_read_buffer->size; ++position) {
      uint8_t ch = (uint8_t) itl_g_history_read_buffer->data[position];

      if (is_escape_pending) {
        is_escape_pending = false;
      } else if (ch == '\\') {
        is_escape_pending = true;
      } else if (ch == '\n') {
        unterminated_offset = itl_g_history_read_buffer_offset + position + 1;
      }
    }
    private_separator_size = is_escape_pending ? 2 : 1;
  }

  itl_char_buf_append_string_escaped(&buffer, str);
  itl_char_buf_append_byte(&buffer, '\n');

  append_file = ITL_FILE_OPEN_FOR_APPEND(itl_g_history_path);
  if (ITL_FILE_IS_BAD(append_file)) {
    ITL_TRACELN("could not open history file for append (%s): %s\n",
                itl_g_history_path, strerror(errno));
    itl_g_history_file_is_bad = true;
    itl_g_history_file_errno  = errno != 0 ? errno : EIO;
    ITL_FREE(buffer.data);
    return false;
  }

  /* Persist at the real shared-file end, while the navigable offset belongs to
     this shell's private encoded snapshot. */
  real_end = ITL_FILE_SEEK_END(append_file);
  if (real_end < 0) {
    ITL_FILE_CLOSE(append_file);
    ITL_FREE(buffer.data);
    itl_g_history_file_is_bad = true;
    itl_g_history_file_errno  = errno != 0 ? errno : EIO;
    return false;
  }
  if (real_end > 0) {
    /* An escaped final newline is data. An unmatched final backslash needs
       a second backslash before the record delimiter. */
    char   tail[64];
    size_t end = (size_t) real_end;
    bool   has_final_newline = false;
    bool   odd = false;
    while (end > 0) {
      size_t n = ITL_MIN(end, sizeof(tail));
      end -= n;
      if (!ITL_FILE_SEEK(append_file, end) ||
          (int) ITL_READ(append_file, tail, n) != (int) n) break;
      if (end + n == (size_t) real_end && tail[n - 1] == '\n') {
        --n;
        has_final_newline = true;
      }
      while (n > 0 && tail[n - 1] == '\\') { odd = !odd; --n; }
      if (n != 0 || end == 0) {
        durable_separator_size = has_final_newline ? (size_t) odd : 1 + (size_t) odd;
        break;
      }
    }
    if (durable_separator_size == (size_t) -1 ||
        ITL_FILE_SEEK_END(append_file) != real_end) {
      int saved_errno = errno != 0 ? errno : EIO;
      ITL_FILE_CLOSE(append_file);
      ITL_FREE(buffer.data);
      itl_g_history_file_is_bad = true;
      errno = itl_g_history_file_errno = saved_errno;
      return false;
    }
  } else {
    durable_separator_size = 0;
  }
  new_offset = private_end + private_separator_size;

  /* Two spare prefix bytes let the durable record use its own separator
     without copying the escaped payload when the two snapshots differ. */
  durable_data = buffer.data + 2 - durable_separator_size;
  durable_size = buffer.size - 2 + durable_separator_size;

  if (itl_write_all(append_file, durable_data, durable_size) < durable_size) {
    ITL_TRACELN("could not append to history file (%s): %s\n",
                itl_g_history_path, strerror(errno));
    ITL_FILE_CLOSE(append_file);
    ITL_FREE(buffer.data);
    itl_g_history_file_is_bad = true;
    itl_g_history_file_errno  = errno != 0 ? errno : EIO;
    return false;
  }

  actual_end = ITL_FILE_TELL(append_file);
  if (actual_end < 0) actual_end = real_end + (long) durable_size;
  if (ITL_FILE_CLOSE(append_file) != 0) {
    ITL_FREE(buffer.data);
    itl_g_history_file_is_bad = true;
    itl_g_history_file_errno  = errno != 0 ? errno : EIO;
    return false;
  }

  itl_g_history_file_size         = (size_t) actual_end;
  itl_g_history_ends_with_newline = true;
  if (had_private_unterminated_tail && private_end > unterminated_offset) {
    itl_history_push_offset(unterminated_offset, unterminated_offset);
    itl_g_history_total_count += 1;
  }
  itl_history_push_offset(new_offset, (size_t) real_end + durable_separator_size);
  itl_g_history_total_count += 1;
  itl_g_last_history_event_number = itl_g_history_total_count;
  itl_history_append_read_buffer(private_end, buffer.data + 2 - private_separator_size,
                                 buffer.size - 2 + private_separator_size);
  ITL_TRACELN("appended history entry at offset %zu, %zu entries now\n",
              new_offset, itl_g_history_count);

  ITL_FREE(buffer.data);

  return true;
}

/* Returns true when both paths lead to one existing file. */
ITL_DEF bool
itl_paths_are_same_file(const char *first, const char *second)
{
#if defined ITL_WIN32
  BY_HANDLE_FILE_INFORMATION first_info;
  BY_HANDLE_FILE_INFORMATION second_info;
  HANDLE                     first_handle;
  HANDLE                     second_handle;
  bool                       is_same = false;

  first_handle = CreateFileA(
      first, 0, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL,
      OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, NULL);
  if (first_handle == INVALID_HANDLE_VALUE) {
    return false;
  }
  second_handle = CreateFileA(
      second, 0, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL,
      OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, NULL);
  if (second_handle != INVALID_HANDLE_VALUE) {
    if (GetFileInformationByHandle(first_handle, &first_info) &&
        GetFileInformationByHandle(second_handle, &second_info))
    {
      is_same =
          first_info.dwVolumeSerialNumber == second_info.dwVolumeSerialNumber &&
          first_info.nFileIndexHigh == second_info.nFileIndexHigh &&
          first_info.nFileIndexLow == second_info.nFileIndexLow;
    }
    CloseHandle(second_handle);
  }
  CloseHandle(first_handle);

  return is_same;
#else
  struct stat first_status;
  struct stat second_status;

  return stat(first, &first_status) == 0 && stat(second, &second_status) == 0 &&
         first_status.st_dev == second_status.st_dev &&
         first_status.st_ino == second_status.st_ino;
#endif
}

/* History persists on append, so dump only flushes. When the target is the
   active store there is nothing to do. A different path receives a byte copy of
   the store so the public contract still writes the history somewhere. Returns
   TL_SUCCESS or TL_ERROR, sets errno on failure. */
ITL_DEF tl_status_code
itl_history_dump_to_file(const char *path)
{
  char           file_buffer[ITL_HISTORY_FILE_BUFFER_SIZE];
  ITL_FILE       in_file;
  ITL_FILE       out_file;
  tl_status_code ret = TL_SUCCESS;

  TL_ASSERT(itl_g_is_active && "Dump history before calling tl_exit()!");

  if (itl_g_history_file_is_bad) {
    errno = itl_g_history_file_errno != 0 ? itl_g_history_file_errno : EINVAL;
    return TL_ERROR;
  }

  /* Nothing was loaded or appended, so there is nothing to flush. */
  if (itl_g_history_path == NULL) {
    return TL_SUCCESS;
  }
  /* The active store already holds every entry, also under another spelling
     of its path, which a write would truncate. */
  if (strcmp(itl_g_history_path, path) == 0 ||
      itl_paths_are_same_file(itl_g_history_path, path))
  {
    return TL_SUCCESS;
  }

  out_file = ITL_FILE_OPEN_FOR_WRITE(path);
  if (ITL_FILE_IS_BAD(out_file)) {
    ITL_TRACELN("could not open history file for dump (%s): %s\n", path,
                strerror(errno));
    return TL_ERROR;
  }

  in_file = ITL_FILE_OPEN_FOR_READ(itl_g_history_path);
  if (ITL_FILE_IS_BAD(in_file)) {
    int const open_error = errno;
    ITL_FILE_CLOSE(out_file);
    return (open_error == ENOENT) ? TL_SUCCESS : TL_ERROR;
  }

  for (;;) {
    int read_amount =
        (int) ITL_READ(in_file, file_buffer, ITL_HISTORY_FILE_BUFFER_SIZE);
    size_t total_written = 0;
    if (read_amount < 0 && errno == EINTR) {
      continue;
    }
    if (read_amount < 0) {
      ret = TL_ERROR;
      break;
    }
    if (read_amount == 0) break;

    total_written = itl_write_all(out_file, file_buffer, (size_t) read_amount);
    if (total_written < (size_t) read_amount) {
      ret = TL_ERROR;
      break;
    }
  }

  if (ITL_FILE_CLOSE(in_file) != 0) ret = TL_ERROR;
  if (ITL_FILE_CLOSE(out_file) != 0) ret = TL_ERROR;

  return ret;
}

ITL_DEF size_t
itl_parse_size(const char *cstr, size_t *result)
{
  size_t i, number;

  for (i = 0, number = 0; cstr[i] != '\0'; ++i) {
    if (!isdigit((unsigned char) cstr[i])) {
      break;
    }
    number *= 10;
    number += (size_t) (cstr[i] - '0');
  }

  ITL_PTR_ASSIGN(result, number);

  return i;
}

/* The key Ctrl-Z reports. A host that keeps job control to itself, such as a
   shell, can make it undo at the prompt instead. */
ITL_DEF int
itl_ctrl_z_key(void)
{
#if defined TL_CTRL_Z_UNDO
  return TL_KEY_UNDO;
#else
  return TL_KEY_SUSPEND;
#endif /* TL_CTRL_Z_UNDO */
}

#if defined ITL_POSIX || defined ITL_WIN32
/* The modifier parameter of a CSI key is one plus a bit set of shift 1, alt 2,
   and ctrl 4. The editor reads shift, alt, ctrl, and shift with either of the
   other two. */
ITL_DEF int
itl_csi_modifier(unsigned value)
{
  switch (value) {
  case 2: return TL_MOD_SHIFT;
  case 3: return TL_MOD_ALT;
  case 4: return TL_MOD_ALT | TL_MOD_SHIFT;
  case 5: return TL_MOD_CTRL;
  case 6: return TL_MOD_CTRL | TL_MOD_SHIFT;
  }

  return 0;
}

/* The key that Alt and byte make together, from an ESC prefix or from a
   kitty report. */
ITL_DEF int
itl_alt_key(uint8_t byte)
{
  switch (byte) {
  case 'b': return TL_KEY_LEFT | TL_MOD_CTRL;
  case 'f': return TL_KEY_RIGHT | TL_MOD_CTRL;

  case 'd': return TL_KEY_DELETE | TL_MOD_CTRL;
  case 'h':
  case 8:
  case 127: return TL_KEY_BACKSPACE | TL_MOD_CTRL;

  case 'y': return TL_KEY_YANK_POP;
  case 'w': return TL_KEY_COPY_REGION;
  case 'q': return TL_KEY_FILL;
  case 't': return TL_KEY_TRANSPOSE | TL_MOD_ALT;
  case 'x': return TL_KEY_EXECUTE_COMMAND;

  case 'u':  return TL_KEY_UPCASE_WORD;
  case 'l':  return TL_KEY_DOWNCASE_WORD;
  case 'c':  return TL_KEY_CAPITALIZE_WORD;
  case '\\': return TL_KEY_DELETE_SPACES;

  case '.':
  case '_': return TL_KEY_LAST_ARGUMENT;

  case '>': return TL_KEY_HISTORY_END;
  case ',':
  case '<': return TL_KEY_HISTORY_BEGINNING;

  case 13:
  case 10: return TL_KEY_ENTER | TL_MOD_ALT;

  default: return TL_KEY_CHAR | TL_MOD_ALT;
  }
}

/* A character key with modifiers, reported by the kitty keyboard protocol as
   CSI code ; modifier u or by xterm's modifyOtherKeys as CSI 27 ; modifier ;
   code ~. The read path already turned every such key with a legacy form into
   its legacy bytes. Ctrl-Shift-Z and, in the TAB menu, Ctrl-Enter keep a
   distinct binding. A direct parse also maps Ctrl-Z. The lock bits 64 and
   128 are ignored. */
ITL_DEF int
itl_esc_parse_modified_key(unsigned code, unsigned modifier)
{
  unsigned bits     = (modifier > 0) ? modifier - 1 : 0;
  bool     is_ctrl  = (bits & 4) != 0;
  bool     is_shift = (bits & 1) != 0 || code == 'Z';
  bool     is_alt   = (bits & 2) != 0;

  /* Kitty reports the unshifted key, so Alt with Shift maps to the symbol the
     chord types, and Alt-Shift-F and Alt-Shift-B select by word. */
  if (is_alt && !is_ctrl && (bits & ~(1u | 2u | 64u | 128u)) == 0 && code < 128)
  {
    int key;

    if (is_shift) {
      switch (code) {
      case '.': code = '>'; break;
      case ',': code = '<'; break;
      case '-': code = '_'; break;
      default:  break;
      }
    }
    key = itl_alt_key((uint8_t) code);
    if (is_shift && (code == 'f' || code == 'b')) {
      key |= TL_MOD_SHIFT;
    }
    return key;
  }
  if ((bits & ~(1u | 4u | 64u | 128u)) != 0 || !is_ctrl) {
    return TL_KEY_UNKN;
  }
  /* Ctrl-Shift with an emacs motion letter is that motion with Shift, so it
     selects. */
  if (is_shift) {
    switch (code >= 'A' && code <= 'Z' ? code + ('a' - 'A') : code) {
    case 'a': return TL_KEY_HOME | TL_MOD_SHIFT;
    case 'e': return TL_KEY_END | TL_MOD_SHIFT;
    case 'f': return TL_KEY_RIGHT | TL_MOD_SHIFT;
    case 'b': return TL_KEY_LEFT | TL_MOD_SHIFT;
    case 'n': return TL_KEY_DOWN | TL_MOD_SHIFT;
    case 'p': return TL_KEY_UP | TL_MOD_SHIFT;
    case 'v': return TL_KEY_PAGE_DOWN | TL_MOD_SHIFT;
    default:  break;
    }
  }
  if (code == 'z' || code == 'Z') {
    return is_shift ? TL_KEY_REDO : itl_ctrl_z_key();
  }
  if ((code == 13 || code == 57414) && !is_shift) {
    return TL_KEY_ENTER | TL_MOD_CTRL;
  }
  if (code == 9 && !is_shift) return TL_KEY_TAB | TL_MOD_CTRL;
  if (code == 'i' && !is_shift) {
    return TL_KEY_HOVER;
  }
  if (code == 127) return TL_KEY_BACKSPACE | TL_MOD_CTRL;

  return TL_KEY_UNKN;
}

ITL_DEF int
itl_cursor_final_key(uint8_t byte)
{
  switch (byte) {
  case 'A': return TL_KEY_UP;
  case 'B': return TL_KEY_DOWN;
  case 'C': return TL_KEY_RIGHT;
  case 'D': return TL_KEY_LEFT;
  case 'F': return TL_KEY_END;
  case 'H': return TL_KEY_HOME;
  }

  return TL_KEY_UNKN;
}

#define ITL_CSI_PARAMETER_MAX 4

/* The last SGR mouse report: its button code, its 1-based row and column, and
   whether it was a press. */
ITL_DEF ITL_THREAD_LOCAL unsigned itl_g_mouse_button   = 0;
ITL_DEF ITL_THREAD_LOCAL size_t   itl_g_mouse_row      = 0;
ITL_DEF ITL_THREAD_LOCAL size_t   itl_g_mouse_column   = 0;
ITL_DEF ITL_THREAD_LOCAL bool     itl_g_mouse_is_press = false;
/* Where the last press of the first button put the caret, or (size_t) -1
   after a press outside the input. A drag away from it selects the text
   between. */
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_mouse_anchor = (size_t) -1;

/* A CSI or SS3 sequence whose first byte after the introducer is a parameter
   byte. Every parameter and intermediate byte is consumed up to the final
   byte, so an unbound sequence never leaks its tail as typed text. A private
   marker such as '<' or '?' makes the whole sequence unbound, and a ':'
   sub-parameter is skipped up to the next ';'. */
ITL_DEF int
itl_esc_parse_csi_parameters(uint8_t byte)
{
  unsigned parameters[ITL_CSI_PARAMETER_MAX] = {0};
  size_t   index                             = 0;
  bool     is_private                        = false;
  bool     is_subparameter                   = false;
  bool     is_mouse                          = byte == '<';
  int      modifier;
  int      cursor_key;

  while (byte >= 0x20 && byte < 0x40) {
    if (byte >= '0' && byte <= '9') {
      if (!is_subparameter && index < ITL_CSI_PARAMETER_MAX &&
          parameters[index] < 100000)
      {
        parameters[index] = parameters[index] * 10 + (unsigned) (byte - '0');
      }
    } else if (byte == ';') {
      index += 1;
      is_subparameter = false;
    } else if (byte == ':') {
      is_subparameter = true;
    } else {
      is_private = true;
    }
    ITL_TRY_READ_BYTE(&byte, return TL_KEY_UNKN);
  }

  /* An SGR mouse report is ESC [ < button ; column ; row, then M for a press
     and m for a release. */
  if (is_mouse && index == 2 && parameters[1] && parameters[2] &&
      (byte == 'M' || byte == 'm')) {
    itl_g_mouse_button   = parameters[0];
    itl_g_mouse_column   = parameters[1];
    itl_g_mouse_row      = parameters[2];
    itl_g_mouse_is_press = byte == 'M';
    return TL_KEY_MOUSE;
  }
  if (is_private) {
    return TL_KEY_UNKN;
  }

  modifier = itl_csi_modifier(parameters[1]);

  cursor_key = itl_cursor_final_key(byte);
  if (cursor_key != TL_KEY_UNKN) {
    return modifier | cursor_key;
  }

  switch (byte) {
  case '~':
    switch (parameters[0]) {
    case 1:
    case 7: return modifier | TL_KEY_HOME;
    case 4:
    case 8: return modifier | TL_KEY_END;
    case 3: return modifier | TL_KEY_DELETE;
    case 5: return modifier | TL_KEY_PAGE_UP;
    case 6: return modifier | TL_KEY_PAGE_DOWN;
    /* Bracketed paste opens with ESC [ 200 ~. Its closing ESC [ 201 ~ outside
       a paste, Insert, and the other keys are unbound. */
    case 200: return TL_KEY_PASTE_BEGIN;
    case 27:  return itl_esc_parse_modified_key(parameters[2], parameters[1]);
    }
    return TL_KEY_UNKN;

  case 'u': return itl_esc_parse_modified_key(parameters[0], parameters[1]);

  case 'Z': return TL_MOD_SHIFT | TL_KEY_TAB;
  }

  return TL_KEY_UNKN;
}

ITL_DEF int
itl_esc_parse_vt(uint8_t byte)
{
  if (byte == 27) { /* esc */
    /* A lone ESC has no byte after it, so reading one here would block until
       the next keystroke and a search or a command mode would never see the
       cancel. An escape sequence arrives as one burst, so its next byte is
       already pending. A bare ESC is reported at once when nothing follows. */
    if (!itl_input_is_pending()) return TL_KEY_UNKN;

    ITL_TRY_READ_BYTE(&byte, return TL_KEY_UNKN);

    if (byte != '[' && byte != 'O') {
      return itl_alt_key(byte);
    }

    ITL_TRY_READ_BYTE(&byte, return TL_KEY_UNKN);

    if (byte >= 0x20 && byte < 0x40) {
      return itl_esc_parse_csi_parameters(byte);
    }

    if (byte == 'Z') {
      return TL_MOD_SHIFT | TL_KEY_TAB;
    }

    return itl_cursor_final_key(byte);
  }

  ITL_TRY(!iscntrl(byte), return TL_KEY_UNKN);
  return TL_KEY_CHAR;
}
#endif /* ITL_POSIX || ITL_WIN32 */

#ifdef ITL_WIN32
ITL_DEF int
itl_esc_parse_win32(uint8_t byte)
{
  int event = 0;

  /* ENABLE_VIRTUAL_TERMINAL_INPUT reports arrows and navigation keys as the
     same CSI sequences as a POSIX terminal. Keep accepting the legacy _getch
     scan-code pairs for consoles that do not provide VT input. */
  if (byte == 27) return itl_esc_parse_vt(byte);

  /* https://learn.microsoft.com/en-us/previous-versions/visualstudio/visual-studio-6.0/aa299374(v=vs.60)
   */
  if (byte == 224 || byte == 0) { /* scan code lead */
    ITL_TRY_READ_BYTE(&byte, return TL_KEY_UNKN);

    switch (byte) {
    case 'H': event = TL_KEY_UP; break;
    case 'P': event = TL_KEY_DOWN; break;
    case 'K': event = TL_KEY_LEFT; break;
    case 'M': event = TL_KEY_RIGHT; break;

    case 's': event = TL_KEY_LEFT | TL_MOD_CTRL; break;
    case 't': event = TL_KEY_RIGHT | TL_MOD_CTRL; break;

    case 'G': event = TL_KEY_HOME; break;
    case 'O': event = TL_KEY_END; break;
    case 15:  event = TL_KEY_TAB | TL_MOD_SHIFT; break;
    case 148: event = TL_KEY_TAB | TL_MOD_CTRL; break;

    case 147: event = TL_KEY_DELETE | TL_MOD_CTRL; break;
    case 'S': event = TL_KEY_DELETE; break;

    default: event = TL_KEY_UNKN;
    }
  } else {
    ITL_TRY(!iscntrl(byte), return TL_KEY_UNKN);
    return TL_KEY_CHAR;
  }

  return event;
}
#endif /* ITL_WIN32 */

/* Ctrl-X is a prefix, so the key is the byte that follows it. Ctrl-X Ctrl-E
   edits the line in the host's editor and Ctrl-X Ctrl-U undoes. */
ITL_DEF int
itl_esc_parse_ctrl_x(void)
{
  uint8_t byte;

  ITL_TRY_READ_BYTE(&byte, return TL_KEY_UNKN);

  switch (byte) {
  case 5:   return TL_KEY_EDIT_EXTERNAL; /* ctrl e */
  case 6:   return TL_KEY_FIND_FILE;     /* ctrl f */
  case 21:  return TL_KEY_UNDO;          /* ctrl u */
  case 'z': return TL_KEY_REPEAT;
  case 3:   return TL_KEY_QUIT; /* ctrl c */
  case 's':
  case 19:  return TL_KEY_SAVE; /* ctrl s */
  case 'i':
    if (itl_g_full_screen) {
      return TL_KEY_HOVER;
    }
    break;
  }

  /* The chord is not bound, so the byte starts the next key and an arrow after
     ctrl x still moves rather than inserting the tail of its sequence. */
  itl_g_pushback_byte = byte;

  return TL_KEY_UNKN;
}

ITL_DEF int
itl_esc_parse(uint8_t byte)
{
  /* plain bytes */
  switch (byte) {
  case 1: return TL_KEY_HOME; /* ctrl a */
  case 5: return TL_KEY_END;  /* ctrl e */

  case 2: return TL_KEY_LEFT;  /* ctrl b */
  case 6: return TL_KEY_RIGHT; /* ctrl f */

  case 3:  return TL_KEY_INTERRUPT; /* ctrl c */
  case 4:  return TL_KEY_EOF;       /* ctrl d */
  case 26: return itl_ctrl_z_key(); /* ctrl z */

  case 9: return TL_KEY_TAB;
#if !defined ITL_WIN32
  /* A terminal sends a null byte for ctrl space. The Windows console gives the
     same byte as the lead of a legacy scan code pair. */
  case 0: return TL_KEY_TAB;
#endif
  case 12: return TL_KEY_CLEAR; /* ctrl l */

  case 18: return TL_KEY_HISTORY_SEARCH; /* ctrl r */
  case 19: return TL_KEY_FIND;           /* ctrl s */

  case 14: return TL_KEY_DOWN; /* ctrl n */
  case 16: return TL_KEY_UP;   /* ctrl p */

  case 13: /* cr */
  case 10: return TL_KEY_ENTER;

  case 11: return TL_KEY_KILL_LINE;        /* ctrl k */
  case 21: return TL_KEY_KILL_LINE_BEFORE; /* ctrl u */
  case 23: return TL_KEY_BACKSPACE | TL_MOD_CTRL;

  case 8:   /* old backspace */
  case 127: return TL_KEY_BACKSPACE;

  case 31: return TL_KEY_UNDO;
  case 30: return TL_KEY_REDO;

  case 20: return TL_KEY_TRANSPOSE; /* ctrl t */
  case 25: return TL_KEY_YANK;      /* ctrl y */
  case 24: return itl_esc_parse_ctrl_x();
  }

#if defined ITL_WIN32
  return itl_esc_parse_win32(byte);
#elif defined ITL_POSIX
  return itl_esc_parse_vt(byte);
#endif /* ITL_POSIX */
}

ITL_DEF ITL_THREAD_LOCAL itl_char_buf_t itl_g_char_buffer = ITL_ZERO_INIT;
/* Receives the bytes of rows outside the window of a block taller than the
   terminal, so the render loop keeps its column accounting without drawing
   them. */
ITL_DEF ITL_THREAD_LOCAL itl_char_buf_t itl_g_view_discard = ITL_ZERO_INIT;
/* The block row at the top of the window while the block is taller than the
   terminal, and whether the last frame drew such a window. */
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_view_top_row   = 0;
ITL_DEF ITL_THREAD_LOCAL bool   itl_g_view_is_active = false;
ITL_DEF ITL_THREAD_LOCAL bool   itl_g_tty_is_dumb    = true;

/* *rows, *cols can be NULL. */
ITL_DEF bool
itl_tty_get_size(size_t *rows, size_t *cols)
{
  size_t temp_rows, temp_cols;
  char  *emacs_buf = NULL;
#if defined ITL_WIN32
  CONSOLE_SCREEN_BUFFER_INFO buffer_info;
#else /* ITL_WIN32 */
  struct winsize window;
#endif

  if (itl_g_tty_is_dumb && !itl_term_supports_decorations()) {
    if ((emacs_buf = getenv("COLUMNS")) == NULL) {
      itl_g_tty_is_dumb = false;
      goto next;
    }
    itl_parse_size(emacs_buf, &temp_cols);
    if ((emacs_buf = getenv("LINES")) == NULL) {
      itl_g_tty_is_dumb = false;
      goto next;
    }
    itl_parse_size(emacs_buf, &temp_rows);
    if (temp_cols > 0 && temp_rows > 0) {
      ITL_PTR_ASSIGN(rows, temp_rows);
      ITL_PTR_ASSIGN(cols, temp_cols);
      return true;
    }
  }

next:
#if defined ITL_WIN32
  ITL_TRY(
      GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &buffer_info),
      return false);

  ITL_PTR_ASSIGN(cols, (size_t) (buffer_info.srWindow.Right -
                                 buffer_info.srWindow.Left + 1));
  ITL_PTR_ASSIGN(rows, (size_t) (buffer_info.srWindow.Bottom -
                                 buffer_info.srWindow.Top + 1));

  return true;
#else
  ITL_TRY(ioctl(STDOUT_FILENO, TIOCGWINSZ, &window) == 0, return false);
  if (window.ws_row == 0 || window.ws_col == 0) return false;

  ITL_PTR_ASSIGN(rows, (size_t) window.ws_row);
  ITL_PTR_ASSIGN(cols, (size_t) window.ws_col);

  return true;
#endif
}

ITL_DEF ITL_THREAD_LOCAL bool itl_g_tty_should_refresh_text = true;

/* Set while the empty-completion flash repaints. The full redraw then wraps the
   line in the flash SGR and skips the highlight spans. */
ITL_DEF ITL_THREAD_LOCAL bool itl_g_tty_flash_active = false;

/* Line editor's visual extent during the previous refresh() call. */
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_le_prev_total_rows = 1;
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_le_prev_cursor_row = 1;
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_le_prev_cursor_col = 0;
/* The bytes the previous text refresh drew, the base a plain append writes its
   tail onto. The length is zero before the first text refresh. */
ITL_DEF ITL_THREAD_LOCAL char  *itl_g_le_prev_render          = NULL;
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_le_prev_render_capacity = 0;
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_le_prev_render_len      = 0;
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_le_prev_length          = 0;
/* Whether the previous refresh left the cursor at the line end. The append fast
   path fires only then, otherwise a mid-line caret forces the full redraw. */
ITL_DEF ITL_THREAD_LOCAL bool   itl_g_le_prev_cursor_at_end = false;
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_le_prev_ghost_len     = 0;
/* Whether the previous frame drew the right prompt on the first input row, so
   a resize knows that row reached the right edge less one column. */
ITL_DEF ITL_THREAD_LOCAL bool itl_g_le_prev_right_prompt_is_shown = false;

/* The host right prompt and its display width, zero when nothing is drawn. A
   hold keeps it away while a history search is open. */
ITL_DEF ITL_THREAD_LOCAL const char *itl_g_right_prompt         = NULL;
ITL_DEF ITL_THREAD_LOCAL size_t      itl_g_right_prompt_width   = 0;
ITL_DEF ITL_THREAD_LOCAL bool        itl_g_right_prompt_is_held = false;

/* The right prompt a finished line is redrawn with and its display width, or
   NULL to leave the right prompt on that line. */
ITL_DEF ITL_THREAD_LOCAL const char *itl_g_transient_right_prompt       = NULL;
ITL_DEF ITL_THREAD_LOCAL size_t      itl_g_transient_right_prompt_width = 0;

/* The prompt a submitted line is redrawn with, or NULL to keep the line. */
ITL_DEF ITL_THREAD_LOCAL const char *itl_g_transient_prompt = NULL;

/* The host hint callback, or NULL when the hint rows are off. */
ITL_DEF ITL_THREAD_LOCAL tl_hint_fn itl_g_hint_callback = NULL;

/* The most text bytes and style bytes of one hint the editor keeps. */
#define ITL_HINT_TEXT_MAX 4096
#define ITL_HINT_SGR_MAX  32
/* The most rows one hint takes, the header and as many body rows as the
   completion menu has candidate rows. */
#define ITL_HINT_ROWS_MAX 17
/* The most rows of a body without line breaks. */
#define ITL_HINT_WRAPPED_ROWS_MAX 3

/* Help and a count or loading row do not consume candidate slots. */
#define ITL_PICKER_MAX_CANDIDATES 16
#define ITL_PICKER_MAX_ROWS       (ITL_PICKER_MAX_CANDIDATES + 2)

/* The rows under the buffer of the full-screen layout. The status takes the
   fewest, and a message, a hint, or a command line grows them up to the
   most while it shows. */
#define ITL_FOOTER_ROWS_MIN 2
#define ITL_FOOTER_ROWS_MAX 8

ITL_DEF ITL_THREAD_LOCAL size_t itl_g_footer_rows = ITL_FOOTER_ROWS_MIN;
/* Whether the full-screen footer shows the status rather than a message, a
   hint, or a command line. */
ITL_DEF ITL_THREAD_LOCAL bool itl_g_footer_shows_status = true;
/* Every hint row starts with this indent. */
#define ITL_HINT_INDENT       "  "
#define ITL_HINT_INDENT_WIDTH 2

/* The indent of the hint rows, ITL_HINT_INDENT_WIDTH or 0. */
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_hint_indent_width = ITL_HINT_INDENT_WIDTH;
/* The bytes of one laid-out hint, every row with its style, indent, text,
   ellipsis, reset, and line feed. */
#define ITL_HINT_LAYOUT_MAX                                                    \
  (ITL_PICKER_MAX_ROWS * (ITL_HINT_SGR_MAX + 16) + ITL_HINT_TEXT_MAX)

/* The host text of the hint with control bytes blanked. The header is its
   first header_len bytes and the body follows without the line break. The
   style is copied, since the host pointer dies with the call. The layout of
   the next frame was cut for these columns and this row budget. */
ITL_DEF ITL_EDITOR_BUFFER char  itl_g_hint_source[ITL_HINT_TEXT_MAX + 1] = {0};
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_hint_source_len                    = 0;
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_hint_header_len                    = 0;
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_hint_input_start                  = (size_t) -1;
ITL_DEF ITL_THREAD_LOCAL char   itl_g_hint_sgr[ITL_HINT_SGR_MAX]         = {0};
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_hint_layout_cols                   = 0;
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_hint_layout_rows                   = 0;

/* The rows the next frame wants and the rows the screen holds, each row its
   style, indent, text, and reset, with a line feed between rows. The shown
   length and row count are zero when nothing sits under the input. The two
   compare byte for byte, so an unchanged hint costs no output. */
ITL_DEF ITL_EDITOR_BUFFER char  itl_g_hint_next[ITL_HINT_LAYOUT_MAX]  = {0};
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_hint_next_len                   = 0;
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_hint_next_rows                  = 0;
ITL_DEF ITL_EDITOR_BUFFER char  itl_g_hint_shown[ITL_HINT_LAYOUT_MAX] = {0};
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_hint_shown_len                  = 0;
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_hint_shown_rows                 = 0;

/* Record that no hint row sits under the input, after the rows were erased or
   the screen under the block was cleared. */
ITL_DEF void
itl_hint_forget_shown(void)
{
  itl_g_hint_shown_len  = 0;
  itl_g_hint_shown_rows = 0;
}

/* A menu or a history search holds the row away while it is open. A finished
   line keeps it away until the next line starts. */
ITL_DEF ITL_THREAD_LOCAL int  itl_g_hint_hold_count = 0;
ITL_DEF ITL_THREAD_LOCAL bool itl_g_hint_is_closed  = false;

/* A key that waits for the next one before it acts. While one is open the hint
   rows show it and the keys that complete it, in place of the host's hint. */
typedef enum
{
  ITL_PREFIX_NONE = 0,
  ITL_PREFIX_CTRL_X,
  ITL_PREFIX_VI_REGISTER,
  ITL_PREFIX_VI_FIND,
  ITL_PREFIX_VI_REPLACE,
  ITL_PREFIX_VI_G,
  ITL_PREFIX_VI_EX,
  /* The M-x minibuffer, whose hint lists the commands that match the text. */
  ITL_PREFIX_EMACS_X,
  /* A minibuffer that asks for text, whose hint is itl_g_minibuffer_hint. */
  ITL_PREFIX_MINIBUFFER
} itl_prefix_kind;

/* The text typed into the open minibuffer, and the hint of a minibuffer that
   asks for text. */
ITL_DEF ITL_THREAD_LOCAL const char *itl_g_minibuffer_text = "";
ITL_DEF ITL_THREAD_LOCAL const char *itl_g_minibuffer_hint = "";
/* Whether Tab in the open minibuffer completes an option name. */
ITL_DEF ITL_THREAD_LOCAL bool itl_g_minibuffer_completes_options     = false;
ITL_DEF ITL_THREAD_LOCAL bool itl_g_minibuffer_completes_paths       = false;
ITL_DEF ITL_THREAD_LOCAL const tl_completion *itl_g_minibuffer_paths = NULL;
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_minibuffer_path_selected       = 0;
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_picker_window_start            = 0;
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_picker_anchor                  = 0;
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_picker_header_rows             = 0;
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_picker_candidate_rows          = 0;
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_picker_query_start             = 0;
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_picker_color_start             = 0;
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_picker_color_end               = 0;
ITL_DEF ITL_THREAD_LOCAL const itl_string_t *itl_g_picker_footer_query = NULL;
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_picker_footer_caret = 0;
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_picker_footer_row = 0;
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_picker_footer_column = 0;
ITL_DEF ITL_THREAD_LOCAL bool (*itl_g_file_picker_seed)(const char *line,
                                                        size_t      cursor,
                                                        char       *text,
                                                        size_t      capacity,
                                                        size_t     *root,
                                                        size_t     *start,
                                                        size_t     *end) = NULL;
ITL_DEF ITL_THREAD_LOCAL int (*itl_g_file_picker_gather)(
    const char *text, size_t root_length, tl_completion *out) = NULL;
ITL_DEF ITL_THREAD_LOCAL const char *(*itl_g_file_picker_quote)(
    const char *path)                                          = NULL;
ITL_DEF ITL_THREAD_LOCAL void (*itl_g_file_picker_close)(void) = NULL;
/* The host callback that opens a picked path. With NULL and a path completion
   callback set, the picker inserts the path into the line instead. */
ITL_DEF ITL_THREAD_LOCAL tl_open_file_fn itl_g_open_file_callback = NULL;
ITL_DEF ITL_THREAD_LOCAL char           *itl_g_emacs_last_path    = NULL;
ITL_DEF ITL_THREAD_LOCAL int             itl_g_emacs_last_command = -1;

/* The host option callback, or NULL. */
ITL_DEF ITL_THREAD_LOCAL tl_option_fn itl_g_option_callback = NULL;

/* The host format callback, or NULL. */
ITL_DEF ITL_THREAD_LOCAL tl_format_fn itl_g_format_callback = NULL;

/* The host save callback, or NULL. */
ITL_DEF ITL_THREAD_LOCAL tl_save_fn itl_g_save_callback = NULL;

/* The saved contents of the edited file, set by tl_set_saved_text, or NULL,
   and a count of the calls that set it. */
ITL_DEF ITL_THREAD_LOCAL const char *itl_g_saved_text        = NULL;
ITL_DEF ITL_THREAD_LOCAL size_t      itl_g_saved_text_serial = 0;

/* True while a frame draws the line of the previous frame. */
ITL_DEF ITL_THREAD_LOCAL bool itl_g_is_frame_text_unchanged = false;

/* The caret position and file state that the full-screen rows last showed,
   kept while frames draw the same line. */
typedef struct itl_full_screen_rows_cache
{
  bool   is_valid;
  bool   is_saved_different;
  size_t saved_serial;
  size_t line_size;
  size_t line_count;
  size_t cursor_byte;
  size_t line_number;
  size_t line_start;
} itl_full_screen_rows_cache;

ITL_DEF ITL_THREAD_LOCAL itl_full_screen_rows_cache itl_g_rows_cache =
    ITL_ZERO_INIT;

/* The title and the status of the full-screen layout, set by tl_set_title and
   tl_set_status, or NULL. */
ITL_DEF ITL_THREAD_LOCAL const char *itl_g_title  = NULL;
ITL_DEF ITL_THREAD_LOCAL const char *itl_g_status = NULL;

/* The label of a command line that the full-screen layout shows on the first
   row under the input, or NULL while none is open. */
ITL_DEF ITL_THREAD_LOCAL const char *itl_g_minibuffer_label = NULL;

/* Whether the last full-screen menu sits above the caret. */
ITL_DEF ITL_THREAD_LOCAL bool itl_g_menu_is_above = false;

/* The rows the title takes on top of the full-screen layout. */
ITL_DEF size_t
itl_full_screen_title_rows(void)
{
  return itl_g_full_screen && itl_g_title != NULL ? 1 : 0;
}

/* The result of the last option command, shown in place of the hint rows
   until the next key. */
ITL_DEF ITL_THREAD_LOCAL char itl_g_editor_message[2048] = {0};

/* A one-line report of the last save, drawn on the empty status row of the
   full-screen layout until the next key. */
ITL_DEF ITL_THREAD_LOCAL char itl_g_save_message[256] = {0};

/* The count of keys the editor has read, and the key that waits for a second
   press with the count it arrived at. */
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_key_serial     = 0;
ITL_DEF ITL_THREAD_LOCAL int    itl_g_confirm_key    = 0;
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_confirm_serial = 0;

/* The M-x commands that are not a key of the editor. */
typedef enum
{
  ITL_EMACS_KILL_KOSH      = -1,
  ITL_EMACS_REPEAT         = -2,
  ITL_EMACS_REPLACE_STRING = -3,
  ITL_EMACS_REPLACE_REGEXP = -4,
  ITL_EMACS_SET_OPTION     = -5,
  ITL_EMACS_GET_OPTION     = -6,
  ITL_EMACS_SAVE_OPTION    = -7,
  ITL_EMACS_FORMAT         = -8,
  ITL_EMACS_FORMAT_BUFFER  = -9,
  ITL_EMACS_FILL_PARAGRAPH = -10,
  ITL_EMACS_HELP           = -11,
  ITL_EMACS_FILL_REGION    = -12,
  ITL_EMACS_GOTO_LINE      = -13,
  ITL_EMACS_FIND_FILE      = -14,
  ITL_EMACS_SAVE_AND_QUIT  = -15
} itl_emacs_action;

/* An M-x command, the key it runs or an itl_emacs_action, and what it does.
   The table is sorted, so the hint and completion list the commands in
   order. */
typedef struct
{
  const char *name;
  int         key;
  const char *summary;
} itl_emacs_command;

static const itl_emacs_command itl_emacs_commands[] = {
    {"backward-delete-char",    TL_KEY_BACKSPACE,
     "delete the character before the caret"                                                          },
    {"backward-kill-word",      TL_KEY_BACKSPACE | TL_MOD_CTRL,
     "kill the word before the caret"                                                                 },
    {"backward-word",           TL_KEY_LEFT | TL_MOD_CTRL,      "move back one word"                  },
    {"beginning-of-history",    TL_KEY_HISTORY_BEGINNING,
     "go to the first history entry"                                                                  },
    {"beginning-of-line",       TL_KEY_HOME,                    "move to the start of the row"        },
    {"capitalize-word",         TL_KEY_CAPITALIZE_WORD,         "capitalize the next word"            },
    {"clear-screen",            TL_KEY_CLEAR,                   "clear the screen"                    },
    {"delete-char",             TL_KEY_DELETE,                  "delete the character under the caret"},
    {"delete-horizontal-space", TL_KEY_DELETE_SPACES,
     "delete the blanks around the caret"                                                             },
    {"downcase-word",           TL_KEY_DOWNCASE_WORD,           "lowercase the next word"             },
    {"edit",                    ITL_EMACS_FIND_FILE,            "open a file"                         },
    {"end-of-history",          TL_KEY_HISTORY_END,             "go to the last history entry"        },
    {"end-of-line",             TL_KEY_END,                     "move to the end of the row"          },
    {"fill-paragraph",          ITL_EMACS_FILL_PARAGRAPH,
     "wrap the paragraph at the wrap width"                                                           },
    {"fill-region",             ITL_EMACS_FILL_REGION,
     "wrap the selected lines, or the paragraph, at the wrap width"                                   },
    {"find-file",               ITL_EMACS_FIND_FILE,            "open a file"                         },
    {"format",                  ITL_EMACS_FORMAT,               "format the row"                      },
    {"format-buffer",           ITL_EMACS_FORMAT_BUFFER,        "format the buffer"                   },
    {"forward-word",            TL_KEY_RIGHT | TL_MOD_CTRL,     "move forward one word"               },
    {"get-option",              ITL_EMACS_GET_OPTION,           "show an option"                      },
    {"goto-line",               ITL_EMACS_GOTO_LINE,            "go to a line"                        },
    {"help",                    ITL_EMACS_HELP,                 "list the commands"                   },
    {"isearch-backward",        TL_KEY_FIND_BACKWARD,           "search backward as you type"         },
    {"isearch-forward",         TL_KEY_FIND,                    "search forward as you type"          },
    {"kill-kosh",               ITL_EMACS_KILL_KOSH,            "leave the shell"                     },
    {"kill-line",               TL_KEY_KILL_LINE,               "kill to the end of the row"          },
    {"kill-word",               TL_KEY_DELETE | TL_MOD_CTRL,    "kill the next word"                  },
    {"repeat",                  ITL_EMACS_REPEAT,               "repeat the last M-x command"         },
    {"replace-regexp",          ITL_EMACS_REPLACE_REGEXP,
     "replace the matches of a regular expression"                                                    },
    {"replace-string",          ITL_EMACS_REPLACE_STRING,       "replace a string"                    },
    {"save-and-quit",           ITL_EMACS_SAVE_AND_QUIT,        "save the buffer and leave"           },
    {"save-option",             ITL_EMACS_SAVE_OPTION,          "store the options"                   },
    {"scroll-down-command",     TL_KEY_PAGE_UP,                 "show the previous page"              },
    {"scroll-up-command",       TL_KEY_PAGE_DOWN,               "show the next page"                  },
    {"set-option",              ITL_EMACS_SET_OPTION,           "set an option"                       },
    {"transpose-chars",         TL_KEY_TRANSPOSE,
     "swap the two characters around the caret"                                                       },
    {"transpose-words",         TL_KEY_TRANSPOSE | TL_MOD_ALT,
     "swap the two words around the caret"                                                            },
    {"undo",                    TL_KEY_UNDO,                    "undo the last change"                },
    {"undo-redo",               TL_KEY_REDO,                    "redo the last undone change"         },
    {"unix-line-discard",       TL_KEY_KILL_LINE_BEFORE,
     "kill from the start of the row to the caret"                                                    },
    {"upcase-word",             TL_KEY_UPCASE_WORD,             "uppercase the next word"             },
    {"yank",                    TL_KEY_YANK,                    "paste the last kill"                 },
    {"yank-last-arg",           TL_KEY_LAST_ARGUMENT,
     "insert the last word of the previous command"                                                   },
};

ITL_DEF ITL_THREAD_LOCAL itl_prefix_kind itl_g_prefix_kind = ITL_PREFIX_NONE;
/* The byte that opened a find chord, one of f, F, t, and T. */
ITL_DEF ITL_THREAD_LOCAL uint8_t itl_g_prefix_key = 0;

ITL_DEF ITL_THREAD_LOCAL bool   itl_g_tty_plain_append_pending = false;
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_tty_plain_append_width   = 0;
ITL_DEF ITL_THREAD_LOCAL bool   itl_g_tty_did_skip_frame       = false;

ITL_DEF void
itl_le_prepare_full_frame(void)
{
  itl_g_tty_did_skip_frame       = false;
  itl_g_tty_plain_append_pending = false;
  itl_g_tty_should_refresh_text  = true;
}

#if !defined NDEBUG
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_debug_append_refresh_count    = 0;
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_debug_full_refresh_count      = 0;
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_debug_metrics_scan_count      = 0;
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_debug_history_candidate_count = 0;
#endif

/* The ghost suggestion drawn dimmed after the cursor, and its byte length.
   Right or End accepts it. */
ITL_DEF ITL_EDITOR_BUFFER char  itl_g_ghost[ITL_STRING_MAX_LEN] = {0};
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_ghost_len                 = 0;
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_ghost_width               = 0;

/* True when the sticky target corrects the case of what is typed, so accepting
   the ghost rewrites the whole line instead of appending the suffix. */
ITL_DEF ITL_THREAD_LOCAL bool itl_g_ghost_should_replace_line = false;

ITL_DEF int
itl_ascii_prefix_matches_casefold(const char *entry,
                                  const char *typed,
                                  size_t      length)
{
  size_t i;
  for (i = 0; i < length; i++) {
    unsigned char a = (unsigned char) entry[i];
    unsigned char b = (unsigned char) typed[i];
    if (itl_ascii_fold_byte(a) != itl_ascii_fold_byte(b)) return 0;
  }
  return 1;
}

/* The history autosuggestion scans at most this many recent entries per
   keystroke to bound the per-keystroke cost on a long history. */
#define ITL_GHOST_HISTORY_SCAN_MAX 1000

/* The host highlight callback, or NULL when highlighting is disabled. Only the
   interactive host registers one. The refresh uses it, so it is declared
   before the refresh. */
ITL_DEF ITL_THREAD_LOCAL tl_highlight_fn itl_g_highlight_callback       = NULL;
ITL_DEF ITL_THREAD_LOCAL bool            itl_g_highlight_follows_cursor = false;
ITL_DEF ITL_THREAD_LOCAL tl_wake_fn      itl_g_wake_callback            = NULL;

/* The host idle hook, its delay and repeat interval, and the moment the next
   call is due, zero while no call is due. */
ITL_DEF ITL_THREAD_LOCAL tl_idle_fn itl_g_idle_callback  = NULL;
ITL_DEF ITL_THREAD_LOCAL int        itl_g_idle_delay_ms  = 0;
ITL_DEF ITL_THREAD_LOCAL int        itl_g_idle_repeat_ms = 0;
ITL_DEF ITL_THREAD_LOCAL uint64_t   itl_g_idle_due_ms    = 0;

/* Set while a pending completion gather waits on the idle hook. The wait then
   returns after each hook call instead of redrawing, and the answer of the
   last call stays in itl_g_idle_outcome. */
ITL_DEF ITL_THREAD_LOCAL bool itl_g_idle_is_load_poll = false;
ITL_DEF ITL_THREAD_LOCAL int  itl_g_idle_outcome      = 0;

/* The moment an open menu gathers again for a line that left its list, zero
   while no gather waits. A menu wait ends at this moment instead of blocking on
   a key, and a key moves it. */
ITL_DEF ITL_THREAD_LOCAL uint64_t itl_g_menu_due_ms = 0;

ITL_DEF bool
itl_should_run_highlight(void)
{
  return itl_g_colors_enabled != 0 && itl_g_highlight_callback != NULL;
}

/* The empty-completion flash, bright grey over a grey tint. */
#define ITL_FLASH_TINT_ON  "\x1b[38;5;250;48;5;238m"
#define ITL_FLASH_TINT_OFF "\x1b[39;49m"

/* The fallback flash for a terminal without the 256-color set. */
#define ITL_FLASH_REVERSE_ON  "\x1b[7m"
#define ITL_FLASH_REVERSE_OFF "\x1b[27m"

/* The terminal color and decoration capabilities, probed once from the
   environment and cached. A negative value marks the capability unprobed. */
ITL_DEF ITL_THREAD_LOCAL int itl_g_supports_256_color   = -1;
ITL_DEF ITL_THREAD_LOCAL int itl_g_supports_decorations = -1;

/* Whether the terminal supports the 256-color set, when COLORTERM is truecolor
   or 24bit, or TERM holds 256color or direct. The check is the
   environment heuristic modern tools rely on, since reading the terminfo
   database would pull in a curses dependency. */
ITL_DEF int
itl_term_supports_256_color(void)
{
  if (itl_g_supports_256_color < 0) {
    const char *colorterm = getenv("COLORTERM");
    const char *term      = getenv("TERM");
    itl_g_supports_256_color =
        (colorterm != NULL && (strstr(colorterm, "truecolor") != NULL ||
                               strstr(colorterm, "24bit") != NULL)) ||
        (term != NULL &&
         (strstr(term, "256color") != NULL || strstr(term, "direct") != NULL));
  }
  return itl_g_supports_256_color;
}

ITL_DEF ITL_THREAD_LOCAL int itl_g_supports_true_color = -1;

/* Whether the terminal draws 24-bit color, when COLORTERM is truecolor or
   24bit. */
ITL_DEF int
itl_term_supports_true_color(void)
{
  if (itl_g_supports_true_color < 0) {
    const char *colorterm = getenv("COLORTERM");
    itl_g_supports_true_color =
        colorterm != NULL && (strstr(colorterm, "truecolor") != NULL ||
                              strstr(colorterm, "24bit") != NULL);
  }
  return itl_g_supports_true_color;
}

/* Whether the terminal renders the colors and cursor moves the editor draws, so
   it is a real terminal rather than a dumb or an absent one. A dumb terminal
   turns off the ghost suggestion and the flash. */
ITL_DEF int
itl_term_supports_decorations(void)
{
  if (itl_g_supports_decorations < 0) {
#if defined ITL_WIN32
    const char *term = getenv("TERM");
    /* Raw initialization enables VT output before the editor renders, while
       native Windows sessions commonly leave TERM unset. Keep dumb as an
       explicit opt-out. */
    itl_g_supports_decorations =
        term == NULL || term[0] == '\0' || strcmp(term, "dumb") != 0;
#else
    const char *term = getenv("TERM");
    itl_g_supports_decorations =
        term != NULL && term[0] != '\0' && strcmp(term, "dumb") != 0;
#endif
  }
  return itl_g_supports_decorations;
}

/* The flash on and off SGR for the current terminal, the bright white on black
   where the bright set is supported and the normal white on black otherwise. */
ITL_DEF const char *
itl_flash_sgr_on(void)
{
  return itl_g_colors_enabled && itl_term_supports_256_color()
             ? ITL_FLASH_TINT_ON
             : ITL_FLASH_REVERSE_ON;
}
ITL_DEF const char *
itl_flash_sgr_off(void)
{
  return itl_g_colors_enabled && itl_term_supports_256_color()
             ? ITL_FLASH_TINT_OFF
             : ITL_FLASH_REVERSE_OFF;
}

/* The flash hold is 100ms, long enough to perceive and short enough not to
   feel like a stall on a deliberate TAB. */
#define ITL_FLASH_HOLD_MS 100

/* Sleep the flash hold without busy-waiting. A signal that cuts it short just
   ends the flash early, which is harmless. */
ITL_DEF void
itl_flash_sleep(void)
{
#if defined ITL_POSIX
  struct pollfd unused_fd;
  unused_fd.fd      = -1;
  unused_fd.events  = 0;
  unused_fd.revents = 0;
  poll(&unused_fd, 0, ITL_FLASH_HOLD_MS);
#elif defined ITL_WIN32
  Sleep(ITL_FLASH_HOLD_MS);
#endif
}

/* The most spans one frame draws. A span per token over a full screen of dense
   code stays under this, since spans above a window of rows take no slot, and
   the host stops filling at capacity. */
#define ITL_HIGHLIGHT_MAX_SPANS 2048

/* The longest SGR escape a saved span keeps, including the terminator. A span
   whose escape exceeds this cannot be compared across frames, so the append
   fast path stays off until a full redraw saves a comparable set. */
#define ITL_PREV_SPAN_SGR_MAX 24

/* One highlight span of the previously rendered frame. The sgr bytes are an
   owned copy, since the host's pointer is only stable for one render. */
typedef struct itl_prev_span_t
{
  uint32_t start;
  uint32_t end;
  char     sgr[ITL_PREV_SPAN_SGR_MAX];
} itl_prev_span_t;

/* The highlight spans the previous frame drew. The append fast path compares
   the new frame's spans against these, since identical spans mean the colored
   regions did not move and the appended tail is uncolored, so the earlier
   bytes need no repaint. */
ITL_DEF ITL_EDITOR_BUFFER itl_prev_span_t
                                itl_g_le_prev_spans[ITL_HIGHLIGHT_MAX_SPANS];
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_le_prev_span_count   = 0;
ITL_DEF ITL_THREAD_LOCAL bool   itl_g_le_prev_spans_usable = false;

/* Modal editor views supply their own spans instead of highlighting the whole
   display buffer as a command. */
ITL_DEF ITL_THREAD_LOCAL bool itl_g_search_spans_active = false;
/* The native search menus color the editable input, not the prompt or ghost. */
ITL_DEF ITL_THREAD_LOCAL bool   itl_g_menu_search_input = false;
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_menu_search_start = 0;
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_menu_search_end   = 0;
/* Whether a find minibuffer is open. Its match span is drawn over the syntax
   highlighting of the buffer. */
ITL_DEF ITL_THREAD_LOCAL bool itl_g_is_finding = false;
/* The index in the line where an open minibuffer row starts, or 0 when none
   is open. The buffer before it keeps its syntax highlighting. */
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_minibuffer_row_start = 0;
ITL_DEF ITL_EDITOR_BUFFER tl_highlight_span
                                itl_g_search_spans[ITL_HIGHLIGHT_MAX_SPANS];
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_search_span_count  = 0;
ITL_DEF ITL_THREAD_LOCAL bool   itl_g_multicursor_active = false;
/* Set while the emacs selection of the full-screen layout is open. */
ITL_DEF ITL_THREAD_LOCAL bool itl_g_emacs_selection_active = false;
/* The selection that an M-x opened from the emacs selection acts on, valid
   while has_region is set. */
ITL_DEF ITL_THREAD_LOCAL bool   itl_g_emacs_has_region   = false;
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_emacs_region_start = 0;
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_emacs_region_end   = 0;

ITL_DEF void
itl_search_spans_clear(void)
{
  itl_g_search_spans_active = false;
  itl_g_search_span_count   = 0;
}

ITL_DEF void
itl_search_span_add(size_t start, size_t end, const char *sgr)
{
  itl_g_search_spans[itl_g_search_span_count].start = start;
  itl_g_search_spans[itl_g_search_span_count].end   = end;
  itl_g_search_spans[itl_g_search_span_count].sgr   = sgr;
  itl_g_search_span_count += 1;
}

ITL_DEF void
itl_le_save_prev_spans(const tl_highlight_span *spans, size_t count)
{
  size_t s;
  itl_g_le_prev_span_count   = count;
  itl_g_le_prev_spans_usable = true;
  for (s = 0; s < count; ++s) {
    size_t sgr_len = strlen(spans[s].sgr);
    if (sgr_len >= ITL_PREV_SPAN_SGR_MAX) {
      itl_g_le_prev_spans_usable = false;
      return;
    }
    itl_g_le_prev_spans[s].start = (uint32_t) spans[s].start;
    itl_g_le_prev_spans[s].end   = (uint32_t) spans[s].end;
    memcpy(itl_g_le_prev_spans[s].sgr, spans[s].sgr, sgr_len + 1);
  }
}

ITL_DEF bool
itl_le_prev_spans_append_compatible(const tl_highlight_span *spans,
                                    size_t                   count,
                                    size_t                   current_length,
                                    const char             **tail_sgr)
{
  size_t s;
  *tail_sgr = NULL;
  if (!itl_g_le_prev_spans_usable || count != itl_g_le_prev_span_count) {
    return false;
  }
  for (s = 0; s < count; ++s) {
    if (spans[s].start != itl_g_le_prev_spans[s].start ||
        strcmp(spans[s].sgr, itl_g_le_prev_spans[s].sgr) != 0)
    {
      return false;
    }

    if (spans[s].end == itl_g_le_prev_spans[s].end) {
      continue;
    }

    if (s + 1 != count || itl_g_le_prev_spans[s].end != itl_g_le_prev_length ||
        spans[s].end != current_length)
    {
      return false;
    }
    *tail_sgr = spans[s].sgr;
  }
  return true;
}

/* Whether the spans are the ones the previous frame drew. A caret move that
   keeps them leaves the drawn line valid. */
ITL_DEF bool
itl_le_prev_spans_equal(const tl_highlight_span *spans, size_t count)
{
  size_t s;
  if (!itl_g_le_prev_spans_usable || count != itl_g_le_prev_span_count) {
    return false;
  }
  for (s = 0; s < count; ++s) {
    if (spans[s].start != itl_g_le_prev_spans[s].start ||
        spans[s].end != itl_g_le_prev_spans[s].end ||
        strcmp(spans[s].sgr, itl_g_le_prev_spans[s].sgr) != 0)
    {
      return false;
    }
  }
  return true;
}

ITL_DEF size_t
itl_spans_keep_valid(const tl_highlight_span *source,
                     size_t                   source_count,
                     tl_highlight_span       *destination,
                     size_t                   line_length)
{
  size_t kept_count = 0;
  size_t s;

  for (s = 0; s < source_count; ++s) {
    if (source[s].start < source[s].end && source[s].end <= line_length &&
        source[s].sgr != NULL)
    {
      destination[kept_count++] = source[s];
    }
  }

  return kept_count;
}

ITL_DEF ITL_THREAD_LOCAL bool itl_g_le_is_submitting = false;
/* The codepoint at the top of a window of rows, or 0 when the whole input is
   drawn, and the codepoint under its last row, or SIZE_MAX. */
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_highlight_visible_start = 0;
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_highlight_visible_end   = (size_t) -1;

ITL_DEF size_t
itl_le_collect_highlight(const char        *render,
                         tl_highlight_span *destination,
                         size_t             line_length,
                         size_t             cursor)
{
  tl_highlight hl;

  hl.spans         = destination;
  hl.count         = 0;
  hl.capacity      = ITL_HIGHLIGHT_MAX_SPANS;
  hl.cursor        = itl_g_le_is_submitting ? TL_HIGHLIGHT_NO_CURSOR : cursor;
  hl.visible_start = itl_g_highlight_visible_start;
  hl.visible_end   = itl_g_highlight_visible_end;

  if (!itl_g_highlight_callback(render, &hl)) {
    return 0;
  }

  return itl_spans_keep_valid(destination,
                              ITL_MIN(hl.count, ITL_HIGHLIGHT_MAX_SPANS),
                              destination, line_length);
}

ITL_DEF size_t
itl_merge_visual_spans(const tl_highlight_span *syntax,
                       size_t                   syntax_count,
                       const tl_highlight_span *selection,
                       size_t                   selection_count,
                       size_t                   line_length,
                       tl_highlight_span       *out,
                       size_t                   out_capacity)
{
  size_t count          = 0;
  size_t position       = 0;
  size_t next_syntax    = 0;
  size_t next_selection = 0;

  while (position < line_length && count < out_capacity) {
    const char *color         = NULL;
    size_t      color_end     = line_length;
    const char *selection_sgr = NULL;
    size_t      selection_end = line_length;
    size_t      run_end;
    const char *sgr;

    while (next_syntax < syntax_count && syntax[next_syntax].end <= position) {
      next_syntax += 1;
    }

    if (next_syntax < syntax_count) {
      if (syntax[next_syntax].start <= position) {
        color     = syntax[next_syntax].sgr;
        color_end = syntax[next_syntax].end;
      } else {
        color_end = syntax[next_syntax].start;
      }
    }

    while (next_selection < selection_count &&
           selection[next_selection].end <= position)
    {
      next_selection += 1;
    }

    if (next_selection < selection_count) {
      if (selection[next_selection].start <= position) {
        selection_sgr = selection[next_selection].sgr;
        selection_end = selection[next_selection].end;
      } else {
        selection_end = selection[next_selection].start;
      }
    }

    run_end = color_end < selection_end ? color_end : selection_end;
    if (run_end <= position) run_end = position + 1;

    sgr = selection_sgr != NULL ? selection_sgr : color;
    if (sgr != NULL) {
      if (count > 0 && out[count - 1].end == position &&
          out[count - 1].sgr == sgr)
      {
        out[count - 1].end = run_end;
      } else {
        out[count].start = position;
        out[count].end   = run_end;
        out[count].sgr   = sgr;
        count++;
      }
    }

    position = run_end;
  }

  return count;
}

/* The terminal size the previous refresh drew for. */
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_tty_prev_rows = 1;
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_tty_prev_cols = 1;

/* The terminal knows the screen row after painting scrolls it. Keep a
   confirmed origin across same-height repaints, not growth, resize or wake. */
ITL_DEF ITL_THREAD_LOCAL ptrdiff_t itl_g_mouse_row_offset = 0;
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_mouse_first = 0;
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_mouse_left = 0;
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_mouse_width = 0;
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_mouse_bottom_extent = 0;
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_mouse_relative_caret = 0;

ITL_DEF void
itl_mouse_query_caret(void)
{
  if (itl_g_mouse_context == ITL_MOUSE_CONTEXT_OFF || !itl_g_mouse_frame_rows)
    return;
  itl_g_mouse_cpr_is_pending = true;
  itl_g_mouse_cpr_is_stale = false;
  /* Order DSR after the bytes that park the caret, even inside a batch. */
  if (itl_g_frame_batch.size != 0)
    itl_char_buf_append_cstr(&itl_g_frame_batch, "\x1b[6n");
  else
    (void) itl_tty_write_all("\x1b[6n", 4);
}

ITL_DEF void
itl_mouse_frame(ptrdiff_t offset, size_t first, size_t count, size_t left,
                size_t width, size_t bottom_extent)
{
  if (itl_g_mouse_context == ITL_MOUSE_CONTEXT_OFF) return;
  if (itl_g_mouse_frame_rows == 0 ||
      itl_g_mouse_relative_caret != itl_g_le_prev_cursor_row ||
      itl_g_mouse_bottom_extent < bottom_extent)
    itl_mouse_forget_frame();
  itl_g_mouse_row_offset = offset;
  itl_g_mouse_first = first;
  itl_g_mouse_frame_rows = count;
  itl_g_mouse_left = left;
  itl_g_mouse_width = width;
  itl_g_mouse_relative_caret = itl_g_le_prev_cursor_row;
  itl_g_mouse_bottom_extent = bottom_extent;
  if (!itl_g_mouse_caret_row && !itl_g_mouse_cpr_is_pending)
    itl_mouse_query_caret();
}

#if defined ITL_POSIX
ITL_DEF void
itl_mouse_receive_cpr(size_t row, size_t column)
{
  itl_g_mouse_cpr_is_pending = false;
  if (itl_g_mouse_cpr_is_stale) {
    itl_mouse_query_caret();
  } else if (row <= itl_g_tty_prev_rows && column <= itl_g_tty_prev_cols) {
    itl_g_mouse_caret_row = row;
  }
}
#endif

ITL_DEF size_t
itl_mouse_target(void)
{
  if (!itl_g_mouse_caret_row || itl_g_tty_changed_size ||
      itl_g_mouse_row == 0 || itl_g_mouse_row > itl_g_tty_prev_rows ||
      itl_g_mouse_column <= itl_g_mouse_left ||
      itl_g_mouse_column > itl_g_tty_prev_cols ||
      itl_g_mouse_column - itl_g_mouse_left > itl_g_mouse_width)
    return SIZE_MAX;
  ptrdiff_t delta = (ptrdiff_t) itl_g_mouse_row - (ptrdiff_t) itl_g_mouse_caret_row
                    - itl_g_mouse_row_offset;
  if (delta < 0 || (size_t) delta >= itl_g_mouse_frame_rows) return SIZE_MAX;
  return itl_g_mouse_first + (size_t) delta;
}

/* Only a press on the row already armed by the pointer becomes Tab. The
   keyboard's initial selection, release, and wheel never accept a row. */
ITL_DEF int
itl_mouse_menu_key(size_t count, size_t *selected, size_t *armed)
{
  if (!itl_g_menu_mouse_is_active || !itl_g_mouse_is_press) return TL_KEY_MOUSE;
  if (itl_g_mouse_button == 64 || itl_g_mouse_button == 65) {
    *armed = SIZE_MAX;
    if (itl_g_mouse_button == 64 && *selected > 0) --*selected;
    if (itl_g_mouse_button == 65 && *selected + 1 < count) ++*selected;
    return TL_KEY_MOUSE;
  }
  if (itl_g_mouse_button == 0 || itl_g_mouse_button == 35) {
    size_t target = itl_mouse_target();
    if (target >= count) {
      *armed = SIZE_MAX;
    } else if (itl_g_mouse_button == 0 && *selected == target && *armed == target) {
      *armed = SIZE_MAX;
      return TL_KEY_TAB;
    } else {
      *selected = *armed = target;
    }
  }
  return TL_KEY_MOUSE;
}


#if defined ITL_WIN32
/* The console has no SIGWINCH, so a resize is found by polling the size and
   comparing it to the previous render. Best effort, used to redraw the line
   live as the window changes. */
ITL_DEF bool
itl_win_console_resized(void)
{
  size_t rows = 0, cols = 0;
  if (!itl_tty_get_size(&rows, &cols)) {
    return false;
  }
  return (cols != itl_g_tty_prev_cols) || (rows != itl_g_tty_prev_rows);
}

/* Blocks on the console input handle until a keystroke or resize is queued,
   the Windows counterpart to the POSIX poll. The handle wakes the moment any
   record arrives. A keypress is served without the latency of a fixed sleep.
   The twenty millisecond timeout keeps polling the console size since a resize
   raises no signal on Windows. A non-character record, a key release, a lone
   modifier, or a mouse move would keep the handle signaled and spin the wait.
   Such a record is consumed here. A resize record marks the line for a redraw
   and returns to the caller. A real keystroke is left in the buffer for the
   _getch reader, told apart by _kbhit. A timeout_ms that is not negative also
   ends the wait, and 0 is returned when it passed with nothing to read. */
ITL_DEF int
itl_wait_for_input_until(int timeout_ms)
{
  HANDLE   handle     = GetStdHandle(STD_INPUT_HANDLE);
  uint64_t started_ms = itl_monotonic_ms();
  for (;;) {
    DWORD slice_ms = 20;
    if (itl_g_pushback_byte != -1 || _kbhit() != 0) {
      return 1;
    }
    if (timeout_ms >= 0) {
      uint64_t waited_ms = itl_monotonic_ms() - started_ms;
      if (waited_ms >= (uint64_t) timeout_ms) {
        return 0;
      }
      if ((uint64_t) timeout_ms - waited_ms < slice_ms) {
        slice_ms = (DWORD) ((uint64_t) timeout_ms - waited_ms);
      }
    }
    if (WaitForSingleObject(handle, slice_ms) != WAIT_OBJECT_0) {
      if (itl_win_console_resized()) {
        itl_g_tty_changed_size = 1;
        return 1;
      }
      continue;
    }
    INPUT_RECORD record;
    DWORD        count = 0;
    if (!PeekConsoleInput(handle, &record, 1, &count) || count == 0) {
      continue;
    }
    if (record.EventType == KEY_EVENT && record.Event.KeyEvent.bKeyDown &&
        _kbhit() != 0)
    {
      return 1;
    }
    if (ReadConsoleInput(handle, &record, 1, &count) && count > 0 &&
        record.EventType == WINDOW_BUFFER_SIZE_EVENT)
    {
      itl_g_tty_changed_size = 1;
      return 1;
    }
  }
}
#endif /* ITL_WIN32 */

typedef struct itl_le_metrics itl_le_metrics_t;

struct itl_le_metrics
{
  size_t total_rows; /* visual rows the whole buffer occupies, >= 1 */
  size_t cursor_row; /* 0-based visual row of the cursor */
  size_t cursor_col; /* 0-based visual column of the cursor */
};

/* Record whether this frame, text or cursor-only, parked the caret at the line
   end, so the append fast path on the next keystroke knows the physical cursor
   sits at the append point. */
ITL_DEF void
itl_le_commit_geometry(itl_le_metrics_t m, bool is_cursor_at_end)
{
  itl_g_le_prev_total_rows    = m.total_rows;
  itl_g_le_prev_cursor_row    = m.cursor_row + 1;
  itl_g_le_prev_cursor_col    = m.cursor_col;
  itl_g_le_prev_cursor_at_end = is_cursor_at_end;
}

/* Remember the line and the spans this text refresh drew, so the next
   keystroke can take the append fast path. */
ITL_DEF void
itl_le_commit_render(const char              *render,
                     size_t                   render_len,
                     size_t                   line_length,
                     const tl_highlight_span *spans,
                     size_t                   span_count)
{
  if (render_len > 0) {
    itl_line_buffer_reserve(&itl_g_le_prev_render,
                            &itl_g_le_prev_render_capacity, render_len);
    memcpy(itl_g_le_prev_render, render, render_len);
  }
  itl_g_le_prev_render_len = render_len;
  itl_g_le_prev_length     = line_length;
  itl_le_save_prev_spans(spans, span_count);
}

/* Fills the serialized line from the render of the last text frame, for a
   frame that starts without a text change and so shows the same line. */
ITL_DEF void
itl_le_reuse_prev_render(const itl_le_t *le)
{
  if (itl_g_serialized_line_ready ||
      itl_g_le_prev_render_len != le->line->size ||
      itl_g_le_prev_length != le->line->length)
  {
    return;
  }

  itl_line_buffer_reserve(&itl_g_serialized_line,
                          &itl_g_serialized_line_capacity, le->line->size);
  if (le->line->size > 0) {
    memcpy(itl_g_serialized_line, itl_g_le_prev_render, le->line->size);
  }
  itl_g_serialized_line[le->line->size] = '\0';
  itl_g_serialized_line_ready           = true;
}

ITL_DEF bool
itl_le_serialize_line(itl_le_t *le)
{
  if (itl_g_serialized_line_ready) {
    return true;
  }

  if (itl_g_tty_plain_append_pending && itl_g_le_prev_cursor_at_end &&
      le->cursor_position == le->line->length && le->line->length > 0)
  {
    const itl_utf8_t *appended = &le->line->chars[le->line->length - 1];

    if (itl_g_le_prev_render_len + appended->size == le->line->size) {
      itl_line_buffer_reserve(&itl_g_serialized_line,
                              &itl_g_serialized_line_capacity, le->line->size);
      if (itl_g_le_prev_render_len > 0) {
        memcpy(itl_g_serialized_line, itl_g_le_prev_render,
               itl_g_le_prev_render_len);
      }
      memcpy(itl_g_serialized_line + itl_g_le_prev_render_len, appended->bytes,
             appended->size);
      itl_g_serialized_line[le->line->size] = '\0';
      itl_g_serialized_line_ready           = true;

      return true;
    }
  }

  itl_line_buffer_reserve(&itl_g_serialized_line,
                          &itl_g_serialized_line_capacity, le->line->size);
  if (itl_string_to_cstr(le->line, itl_g_serialized_line,
                         itl_g_serialized_line_capacity) != TL_SUCCESS)
  {
    return false;
  }

  itl_g_serialized_line_ready = true;

  return true;
}

/* The rows the full-screen layout last drew, from the top of the screen down
   to the last window row. Each row is kept with the colors in effect where it
   starts, and a frame redraws only the rows that differ. The rows hold while
   the terminal size is the same and nothing else flushed since that frame. */
#define ITL_ROW_CACHE_MAX_ROWS 512
ITL_DEF ITL_THREAD_LOCAL itl_char_buf_t itl_g_row_cache = ITL_ZERO_INIT;
ITL_DEF ITL_EDITOR_BUFFER size_t itl_g_row_cache_ends[ITL_ROW_CACHE_MAX_ROWS];
ITL_DEF ITL_THREAD_LOCAL size_t  itl_g_row_cache_count       = 0;
ITL_DEF ITL_THREAD_LOCAL size_t  itl_g_row_cache_tty_rows    = 0;
ITL_DEF ITL_THREAD_LOCAL size_t  itl_g_row_cache_tty_cols    = 0;
ITL_DEF ITL_THREAD_LOCAL size_t  itl_g_row_cache_flush_count = 0;

ITL_DEF void
itl_le_invalidate_prev_frame(void)
{
  itl_mouse_forget_frame();
  itl_g_row_cache_count               = 0;
  itl_g_row_cache_flush_count         = itl_g_flush_count - 1;
  itl_g_le_prev_total_rows            = 1;
  itl_g_le_prev_cursor_row            = 1;
  itl_g_le_prev_cursor_col            = 0;
  itl_g_le_prev_cursor_at_end         = false;
  itl_g_le_prev_render_len            = 0;
  itl_g_le_prev_length                = 0;
  itl_g_le_prev_ghost_len             = 0;
  itl_g_le_prev_spans_usable          = false;
  itl_g_le_prev_right_prompt_is_shown = false;
  itl_hint_forget_shown();
}

ITL_DEF void
itl_le_tty_move_to_block_top(itl_char_buf_t *b)
{
  /* The full-screen layout starts the block under the title at the top of the
     screen, so the block top is a fixed row. */
  if (itl_g_full_screen) {
    itl_char_buf_append_cstr(b, "\x1b[");
    itl_char_buf_append_size_t(b, 1 + itl_full_screen_title_rows());
    itl_char_buf_append_cstr(b, ";1H");
    return;
  }
  if (itl_g_le_prev_cursor_row > 1) {
    ITL_TTY_MOVE_UP(b, itl_g_le_prev_cursor_row - 1);
  }
}

/* The cells the rendered prompt occupies at this width, the clamped width
   once the prompt is at or past the terminal width, so the metrics, the
   reflow, and the refresh all wrap the same way the render does. */
ITL_DEF size_t
itl_le_prompt_indent(const itl_le_t *le, size_t cols)
{
  size_t effective_width;
  itl_prompt_render_cut(le->prompt, le->prompt_width, cols, &effective_width);
  return effective_width;
}

/* The fewest columns a continuation row keeps for text under the prompt. A
   prompt that leaves fewer would wrap the input into a narrow strip, so its
   continuation rows start near the left edge instead. */
#define ITL_LE_MIN_CONTINUATION_COLUMNS 20
#define ITL_LE_NARROW_CONTINUATION      2

/* Columns each wrapped or continuation row is padded by. The text lines up
   under the first row when the prompt leaves enough room beside it. */
ITL_DEF size_t
itl_le_continuation_indent(const itl_le_t *le, size_t cols)
{
  size_t prompt_indent = itl_le_prompt_indent(le, cols);

  if (prompt_indent > ITL_LE_NARROW_CONTINUATION &&
      prompt_indent + ITL_LE_MIN_CONTINUATION_COLUMNS > cols)
  {
    return ITL_LE_NARROW_CONTINUATION;
  }

  return prompt_indent;
}

#define ITL_LE_INDENT(le, cols) itl_le_continuation_indent((le), (cols))

/* A double-width glyph or a tab is never split across the right edge. */
ITL_DEF bool
itl_wrap_is_early_break(size_t col, size_t char_width, size_t cols)
{
  return char_width > 1 && col + char_width > cols;
}

ITL_DEF bool
itl_wrap_is_break_after(size_t col, size_t cols)
{
  return col >= cols;
}

ITL_DEF size_t
itl_wrap_advance_plain_run(
    size_t col, size_t run_length, size_t cols, size_t indent, size_t *row)
{
  size_t first_row_fit = col < cols ? cols - col : 0;
  size_t per_row       = indent < cols ? cols - indent : 1;
  size_t remaining;

  if (run_length < first_row_fit) {
    return col + run_length;
  }

  remaining = run_length - first_row_fit;
  *row += 1 + remaining / per_row;

  return indent + remaining % per_row;
}

ITL_DEF void
itl_wrap_walk_range(const itl_string_t *line,
                    size_t              from,
                    size_t              to,
                    size_t              cols,
                    size_t              indent,
                    size_t             *row,
                    size_t             *col)
{
  size_t i = from;

  while (i < to) {
    size_t run_start = i;
    size_t char_width;

    while (i < to && itl_utf8_is_plain_ascii(line->chars[i])) {
      i += 1;
    }

    if (i > run_start) {
      *col = itl_wrap_advance_plain_run(*col, i - run_start, cols, indent, row);
      continue;
    }

    if (ITL_LE_IS_NEWLINE(line->chars[i])) {
      *row += 1;
      *col = indent;
      i += 1;
      continue;
    }

    char_width = itl_line_char_width(line->chars, i);

    if (itl_wrap_is_early_break(*col, char_width, cols)) {
      *row += 1;
      *col = indent;
    }

    *col += char_width;

    if (itl_wrap_is_break_after(*col, cols)) {
      *row += 1;
      *col = indent;
    }

    i += 1;
  }
}

ITL_DEF size_t
itl_le_line_end_of(const itl_le_t *le, size_t position);

/* The row each logical line of the buffer starts on, as pairs of the line
   start and its row, for the walk the metrics make from first_row and
   first_col at cols with indent. The index is kept with a copy of the
   characters it was built from and holds while they and the geometry are the
   same, so a frame that only moves the caret walks no line above it. */
ITL_DEF ITL_THREAD_LOCAL itl_char_buf_t itl_g_row_index_text  = ITL_ZERO_INIT;
ITL_DEF ITL_THREAD_LOCAL itl_char_buf_t itl_g_row_index_lines = ITL_ZERO_INIT;
ITL_DEF ITL_THREAD_LOCAL size_t         itl_g_row_index_line_count = 0;
ITL_DEF ITL_THREAD_LOCAL size_t         itl_g_row_index_geometry[4];
ITL_DEF ITL_THREAD_LOCAL size_t         itl_g_row_index_end_row  = 0;
ITL_DEF ITL_THREAD_LOCAL bool           itl_g_row_index_is_valid = false;
/* True while a frame is drawn or a vertical motion reads the line, which
   leaves the line as the last frame drew it. */
ITL_DEF ITL_THREAD_LOCAL bool itl_g_is_line_still = false;

/* The last line of the row index whose entry at offset, 0 for the start and
   1 for the row, is at or below value. */
ITL_DEF size_t
itl_row_index_find(const size_t *lines, size_t offset, size_t value)
{
  size_t low = 0, high = itl_g_row_index_line_count;

  while (high - low > 1) {
    size_t middle = low + (high - low) / 2;

    if (lines[2 * middle + offset] <= value) {
      low = middle;
    } else {
      high = middle;
    }
  }

  return low;
}

/* Returns the row index of the buffer, built again when the characters or
   the geometry changed. Entry 2k is the start of line k and entry 2k + 1 its
   row. After an edit, the lines that start at or before the first changed
   character keep their entries, since a row depends only on the characters
   before its line, and the walk starts again at the last of them. */
ITL_DEF const size_t *
itl_le_row_index(const itl_le_t *le,
                 size_t          cols,
                 size_t          indent,
                 size_t          first_row,
                 size_t          first_col)
{
  size_t      text_size = le->line->length * sizeof(itl_utf8_t);
  size_t      row = first_row, col = first_col, i = 0;
  size_t      same_size = 0;
  const char *old_text  = itl_g_row_index_text.data;

  if (itl_g_row_index_is_valid && itl_g_row_index_geometry[0] == cols &&
      itl_g_row_index_geometry[1] == indent &&
      itl_g_row_index_geometry[2] == first_row &&
      itl_g_row_index_geometry[3] == first_col)
  {
    size_t common;

    if (itl_g_row_index_is_current &&
        (itl_g_is_line_still || !itl_g_tty_should_refresh_text) &&
        itl_g_row_index_text.size == text_size)
    {
      return (const size_t *) (const void *) itl_g_row_index_lines.data;
    }

    common = ITL_MIN(itl_g_row_index_text.size, text_size);

    /* Whole blocks first, then the bytes of the block that differs. */
    while (same_size + 4096 <= common &&
           memcmp(old_text + same_size,
                  (const char *) le->line->chars + same_size, 4096) == 0)
    {
      same_size += 4096;
    }
    while (same_size < common &&
           old_text[same_size] == ((const char *) le->line->chars)[same_size])
    {
      same_size += 1;
    }
    if (same_size == common && itl_g_row_index_text.size == text_size) {
      itl_g_row_index_is_current = true;
      return (const size_t *) (const void *) itl_g_row_index_lines.data;
    }
  } else {
    itl_g_row_index_line_count = 0;
  }

  if (itl_g_row_index_line_count > 0) {
    const size_t *lines =
        (const size_t *) (const void *) itl_g_row_index_lines.data;
    size_t kept = itl_row_index_find(lines, 0, same_size / sizeof(itl_utf8_t));

    i                          = lines[2 * kept];
    row                        = lines[2 * kept + 1];
    col                        = kept == 0 ? first_col : indent;
    itl_g_row_index_line_count = kept;
  }

  itl_g_row_index_text.size  = i * sizeof(itl_utf8_t);
  itl_g_row_index_lines.size = itl_g_row_index_line_count * 2 * sizeof(size_t);
  itl_char_buf_append_bytes(&itl_g_row_index_text,
                            (const char *) (le->line->chars + i),
                            text_size - i * sizeof(itl_utf8_t));

  for (;;) {
    size_t line_end = itl_le_line_end_of(le, i);
    size_t entry[2];

    entry[0] = i;
    entry[1] = row;
    itl_char_buf_append_bytes(&itl_g_row_index_lines, (const char *) entry,
                              sizeof(entry));
    itl_g_row_index_line_count += 1;

    itl_wrap_walk_range(le->line, i, line_end, cols, indent, &row, &col);
    if (line_end >= le->line->length) {
      break;
    }

    row += 1;
    col = indent;
    i   = line_end + 1;
  }

  itl_g_row_index_end_row     = row;
  itl_g_row_index_geometry[0] = cols;
  itl_g_row_index_geometry[1] = indent;
  itl_g_row_index_geometry[2] = first_row;
  itl_g_row_index_geometry[3] = first_col;
  itl_g_row_index_is_valid    = true;
  itl_g_row_index_is_current  = true;

  return (const size_t *) (const void *) itl_g_row_index_lines.data;
}

/* Walks the buffer once and computes the cursor's visual row and column plus
   the total number of visual rows. It accounts for the prompt width on the
   first row, per-character display width, soft wrapping at tty_cols, a wide
   glyph that would straddle the right edge wrapping early, and embedded
   newlines. Both the renderer and the cursor metrics share this one pass. */
ITL_DEF itl_le_metrics_t
itl_le_compute_metrics(const itl_le_t *le, size_t tty_cols)
{
  itl_le_metrics_t m      = ITL_ZERO_INIT;
  size_t           cols   = ITL_MAX(tty_cols, 1);
  size_t           indent = ITL_LE_INDENT(le, cols);
  /* A multi-row prompt places its trailing row, where the input begins, this
     many rows below the block's first row, so the cursor and the row total
     count from there. A single-row prompt keeps prompt_rows zero, so this is
     the unchanged starting row. */
  size_t row    = le->prompt_rows;
  size_t col    = itl_le_prompt_indent(le, cols);
  size_t length = le->line->length;

  /* The full-screen layout takes the rows of the lines above the caret from
     the row index and walks only the caret's line. */
  if (itl_g_full_screen) {
    const size_t *lines = itl_le_row_index(le, cols, indent, row, col);

    if (le->cursor_position <= length) {
      size_t line = itl_row_index_find(lines, 0, le->cursor_position);

      m.cursor_row = lines[2 * line + 1];
      m.cursor_col = line == 0 ? col : indent;
      itl_wrap_walk_range(le->line, lines[2 * line], le->cursor_position, cols,
                          indent, &m.cursor_row, &m.cursor_col);
    }

    m.total_rows = itl_g_row_index_end_row + 1;
    return m;
  }

  /* The caret sits to the left of chars[cursor_position], so the walk stops
     there and records before consuming it. */
  if (le->cursor_position <= length) {
    itl_wrap_walk_range(le->line, 0, le->cursor_position, cols, indent, &row,
                        &col);
    m.cursor_row = row;
    m.cursor_col = col;
    itl_wrap_walk_range(le->line, le->cursor_position, length, cols, indent,
                        &row, &col);
  } else {
    itl_wrap_walk_range(le->line, 0, length, cols, indent, &row, &col);
  }

  m.total_rows = row + 1;
  return m;
}

ITL_DEF size_t
itl_reflow_row_count(size_t col, size_t ncols)
{
  return ITL_MAX((size_t) 1, (col + ncols - 1) / ncols);
}

/* On a resize the terminal reflows each row the previous render emitted to the
   new width independently, since each was terminated by our own newline. This
   returns how many reflowed rows sit above the caret, so the renderer can step
   the cursor, which the terminal left on the caret's reflowed row, up to the
   true top of the block before clearing. */
ITL_DEF size_t
itl_le_reflow_rows_above_caret(const itl_le_t *le,
                               size_t          old_cols,
                               size_t          new_cols)
{
  size_t ocols  = ITL_MAX(old_cols, 1);
  size_t ncols  = ITL_MAX(new_cols, 1);
  size_t indent = ITL_LE_INDENT(le, ocols);
  size_t col    = itl_le_prompt_indent(le, ocols);
  /* The rows count from prompt_rows the way itl_le_compute_metrics counts them,
     so the caret is stepped past a multi-row prompt to the true top of the
     block. */
  size_t rows_above = le->prompt_rows;
  size_t stop       = ITL_MIN(le->cursor_position, le->line->length);
  size_t i          = 0;

  while (i < stop) {
    size_t run_start = i;
    size_t char_width;

    while (i < stop && itl_utf8_is_plain_ascii(le->line->chars[i])) {
      i += 1;
    }

    if (i > run_start) {
      size_t wrapped_rows = 0;

      col = itl_wrap_advance_plain_run(col, i - run_start, ocols, indent,
                                       &wrapped_rows);
      rows_above += wrapped_rows * itl_reflow_row_count(ocols, ncols);
      continue;
    }

    if (ITL_LE_IS_NEWLINE(le->line->chars[i])) {
      /* A right prompt drawn on the first row reached the old right edge, and
         the terminal reflowed it with that row. */
      size_t row_extent = col;
      if (rows_above == le->prompt_rows && itl_g_le_prev_right_prompt_is_shown)
      {
        row_extent = ITL_MAX(col, ocols);
      }
      rows_above += itl_reflow_row_count(row_extent, ncols);
      col = indent;
      i += 1;
      continue;
    }

    char_width = itl_line_char_width(le->line->chars, i);

    if (itl_wrap_is_early_break(col, char_width, ocols)) {
      rows_above += itl_reflow_row_count(col, ncols);
      col = indent;
    }

    col += char_width;

    if (itl_wrap_is_break_after(col, ocols)) {
      rows_above += itl_reflow_row_count(col, ncols);
      col = indent;
    }

    i += 1;
  }

  /* The caret sits on sub-row col / ncols of its own emitted row. */
  return rows_above + col / ncols;
}

/* Passes the lines that end above target_row with the run walk of the
   metrics, from the row and column the caller starts at, and returns the start
   of the first line that reaches target_row or ends the buffer. row and col
   are left at that line start. */
ITL_DEF size_t
itl_le_skip_lines_above(const itl_le_t *le,
                        size_t          cols,
                        size_t          indent,
                        size_t          target_row,
                        size_t         *row,
                        size_t         *col)
{
  size_t i = 0;

  /* The full-screen layout finds the line in the row index. */
  if (itl_g_full_screen) {
    const size_t *lines = itl_le_row_index(le, cols, indent, *row, *col);
    size_t        line  = itl_row_index_find(lines, 1, target_row);

    if (line == 0) {
      return 0;
    }

    *row = lines[2 * line + 1];
    *col = indent;
    return lines[2 * line];
  }

  while (*row < target_row && i < le->line->length) {
    size_t line_end = itl_le_line_end_of(le, i);
    size_t end_row = *row, end_col = *col;

    itl_wrap_walk_range(le->line, i, line_end, cols, indent, &end_row,
                        &end_col);
    if (end_row >= target_row || line_end >= le->line->length) {
      break;
    }

    *row = end_row + 1;
    *col = indent;
    i    = line_end + 1;
  }

  return i;
}

/* Returns the character index whose caret lands on target_row at or before
   goal_column. Used by visual up and down movement. */
ITL_DEF size_t
itl_le_index_at_visual(const itl_le_t *le,
                       size_t          tty_cols,
                       size_t          target_row,
                       size_t          goal_column)
{
  size_t cols   = ITL_MAX(tty_cols, 1);
  size_t indent = ITL_LE_INDENT(le, cols);
  /* The rows count from prompt_rows the way itl_le_compute_metrics counts them,
     so a target row from those metrics lands on the same input row under a
     multi-row prompt. */
  size_t row        = le->prompt_rows;
  size_t col        = itl_le_prompt_indent(le, cols);
  size_t best_index = 0;
  bool   has_best   = false;
  /* Only the line that reaches target_row is walked by character. */
  size_t i = itl_le_skip_lines_above(le, cols, indent, target_row, &row, &col);

  for (; i <= le->line->length; ++i) {
    if (row == target_row) {
      if (col <= goal_column) {
        best_index = i;
        has_best   = true;
      } else {
        return has_best ? best_index : i;
      }
    } else if (has_best && row > target_row) {
      return best_index;
    }

    if (i == le->line->length) {
      break;
    }

    if (ITL_LE_IS_NEWLINE(le->line->chars[i])) {
      row += 1;
      col = indent;
    } else {
      size_t char_width = itl_line_char_width(le->line->chars, i);

      if (itl_wrap_is_early_break(col, char_width, cols)) {
        row += 1;
        col = indent;
      }

      col += char_width;

      if (itl_wrap_is_break_after(col, cols)) {
        row += 1;
        col = indent;
      }
    }
  }

  return has_best ? best_index : le->line->length;
}

/* Returns the index of the first character of the logical line the position is
   on, where logical lines are split by newline characters. */
ITL_DEF size_t
itl_le_line_start_of(const itl_le_t *le, size_t position)
{
  size_t p = position;
  while (p > 0 && !ITL_LE_IS_NEWLINE(le->line->chars[p - 1])) {
    p -= 1;
  }
  return p;
}

/* Returns the index one past the last character of the position's logical line.
 */
ITL_DEF size_t
itl_le_line_end_of(const itl_le_t *le, size_t position)
{
  size_t q = position;
  while (q < le->line->length && !ITL_LE_IS_NEWLINE(le->line->chars[q])) {
    q += 1;
  }
  return q;
}

ITL_DEF size_t
itl_le_line_index_of(const itl_le_t *le, size_t position)
{
  size_t p          = 0;
  size_t line_count = 0;
  while (p < position && p < le->line->length) {
    if (ITL_LE_IS_NEWLINE(le->line->chars[p])) {
      line_count += 1;
    }
    p += 1;
  }
  return line_count;
}

ITL_DEF size_t
itl_le_line_start_at_index(const itl_le_t *le, size_t line_index)
{
  size_t p          = 0;
  size_t line_count = 0;
  while (p < le->line->length && line_count < line_index) {
    if (ITL_LE_IS_NEWLINE(le->line->chars[p])) {
      line_count += 1;
    }
    p += 1;
  }
  return p;
}

/* The start of a line counted from 1, or of the last line when the input has
   fewer lines. */
ITL_DEF size_t
itl_le_line_start_clamped(const itl_le_t *le, size_t line_number)
{
  size_t p =
      itl_le_line_start_at_index(le, line_number > 0 ? line_number - 1 : 0);

  while (p > 0 && !ITL_LE_IS_NEWLINE(le->line->chars[p - 1])) {
    p -= 1;
  }

  return p;
}

ITL_DEF void
itl_vi_sync_cursor_shape(itl_char_buf_t *b)
{
  int desired;

  switch (itl_g_edit_mode) {
  case TL_EDIT_MODE_VI_INSERT: desired = ITL_VI_CURSOR_BAR_SHAPE; break;
  case TL_EDIT_MODE_VI_VISUAL: desired = ITL_VI_CURSOR_UNDERLINE_SHAPE; break;
  case TL_EDIT_MODE_VI_COMMAND:
    desired = (itl_g_vi_pending_operator != ITL_VI_OP_NONE)
                  ? ITL_VI_CURSOR_UNDERLINE_SHAPE
                  : ITL_VI_CURSOR_BLOCK_SHAPE;
    break;
  default: desired = ITL_VI_CURSOR_DEFAULT_SHAPE; break;
  }

  if (desired == itl_g_vi_cursor_shape) {
    return;
  }

  itl_g_vi_cursor_shape = desired;

  itl_char_buf_append_byte(b, 0x1b);
  itl_char_buf_append_byte(b, '[');
  itl_char_buf_append_byte(b, (uint8_t) ('0' + desired));
  itl_char_buf_append_byte(b, ' ');
  itl_char_buf_append_byte(b, 'q');
}

ITL_DEF size_t
itl_le_tty_break_row(itl_char_buf_t *b,
                     bool            is_span_open,
                     bool            should_suppress_pad,
                     const char     *open_sgr,
                     size_t          indent,
                     size_t         *row)
{
  if (is_span_open && should_suppress_pad) {
    itl_char_buf_append_cstr(b, ITL_HIGHLIGHT_RESET);
  }

  itl_char_buf_append_cstr(b, ITL_LF);
  itl_char_buf_append_spaces(b, indent);

  if (is_span_open && should_suppress_pad) {
    itl_char_buf_append_cstr(b, open_sgr);
  }

  *row += 1;

  return indent;
}

/* The rows a block taller than the terminal shows at once. Two rows stay free
   for the hint rows under it, or the footer rows of the full-screen layout. */
ITL_DEF size_t
itl_le_view_rows(size_t tty_rows)
{
  size_t title_rows = itl_full_screen_title_rows();

  if (itl_g_full_screen) {
    return tty_rows > itl_g_footer_rows + 1 + title_rows
               ? tty_rows - itl_g_footer_rows - title_rows
               : 1;
  }

  if (itl_g_minibuffer_paths != NULL && tty_rows > 3) {
    return tty_rows - ITL_MIN((size_t) ITL_PICKER_MAX_ROWS, tty_rows - 2);
  }
  return tty_rows > 3 ? tty_rows - 2 : 1;
}

/* A glyph can break before and after itself. On wider rows, an early wrap
   leaves at most three cells unused before a four-cell tab. */
ITL_DEF bool
itl_le_may_exceed_view(const itl_le_t *le, size_t cols, size_t indent,
                       size_t view_rows)
{
  if (itl_g_view_is_active || itl_g_full_screen || le->prompt_rows >= view_rows)
    return true;
  size_t extra_rows = view_rows - le->prompt_rows - 1;
  if (le->line->length <= extra_rows / 2) return false;
  if (cols <= indent + 3 || extra_rows == 0) return true;

  size_t capacity = cols - indent - 3;
  size_t wraps = 1 + (4 * le->line->length) / capacity;
  if (wraps > extra_rows) return true;
  for (size_t i = 0; i < le->line->length; ++i) {
    if (ITL_LE_IS_NEWLINE(le->line->chars[i]) && ++wraps > extra_rows)
      return true;
  }
  return false;
}

/* Breaks the row like itl_le_tty_break_row, while only the rows from view_top
   up to view_end reach b.
   The first row of the window starts without a line feed at the top of the
   block, and a span still open there is opened again. */
ITL_DEF size_t
itl_le_tty_view_break(itl_char_buf_t *b,
                      bool            is_span_open,
                      bool            should_suppress_pad,
                      const char     *open_sgr,
                      size_t          indent,
                      size_t         *row,
                      size_t          view_top,
                      size_t          view_end)
{
  size_t next = *row + 1;

  if (next > view_top && next < view_end) {
    return itl_le_tty_break_row(b, is_span_open, should_suppress_pad, open_sgr,
                                indent, row);
  }

  /* The first row of the window draws the break without its line feed: the
     reset of a selection span, the indent, and the open span again. */
  if (next == view_top) {
    *row = next;
    if (is_span_open && should_suppress_pad) {
      itl_char_buf_append_cstr(b, ITL_HIGHLIGHT_RESET);
    }
    itl_char_buf_append_spaces(b, indent);
    if (is_span_open) {
      itl_char_buf_append_cstr(b, open_sgr);
    }
    return indent;
  }

  /* A break outside the window draws nothing. */
  *row = next;

  return indent;
}

/* Draw the ghost suggestion dimmed after the line. It is shown only when the
   cursor sits at the very end of the buffer and the suggestion fits on the
   current row without wrapping, so it never pushes a line break and the
   caller's cursor restore lands on the real caret. A second clear erases a
   longer ghost left from a previous frame. */
ITL_DEF bool
itl_le_tty_draw_ghost(itl_char_buf_t *b,
                      bool            is_cursor_at_end,
                      size_t          cursor_col,
                      size_t          cols)
{
  itl_g_le_prev_ghost_len = 0;

  if (!is_cursor_at_end || itl_g_ghost_len == 0 ||
      cursor_col + itl_g_ghost_width >= cols)
  {
    return false;
  }

  itl_char_buf_append_cstr(b, itl_color_sequence(ITL_DIM_SGR));
  itl_char_buf_append_visible(b, itl_g_ghost, itl_g_ghost_len,
                              itl_g_ghost_width, false);
  itl_char_buf_append_cstr(b, itl_color_sequence(ITL_HIGHLIGHT_RESET));
  ITL_TTY_CLEAR_TO_END(b);
  itl_g_le_prev_ghost_len = itl_g_ghost_len;

  return true;
}

/* Append text to the hint being built in out, cut to fit out_size. */
ITL_DEF void
itl_prefix_append(char *out, size_t out_size, size_t *length, const char *text)
{
  size_t text_length = strlen(text);

  if (*length + text_length >= out_size) {
    text_length = out_size - 1 - *length;
  }
  memcpy(out + *length, text, text_length);
  *length += text_length;
  out[*length] = '\0';
}

/* The option word of a colon command such as set editor.b or save mood, or
   NULL when the command takes no option there or the word already holds a
   value. A set word may carry a no prefix. */
ITL_DEF const char *
itl_vi_ex_option_word(const char *command)
{
  const char *word;

  if (strncmp(command, "set ", 4) == 0) {
    word = command + 4;
  } else if (strncmp(command, "se ", 3) == 0) {
    word = command + 3;
  } else if (strncmp(command, "save ", 5) == 0) {
    word = command + 5;
  } else {
    return NULL;
  }
  while (*word == ' ') {
    word += 1;
  }
  if (strpbrk(word, "=? ") != NULL) {
    return NULL;
  }

  return word;
}

/* Appends the options that start with prefix, as the host lists them, on rows
   of at most 72 columns. Returns false when the host lists none. */
ITL_DEF bool
itl_option_list_rows(char       *out,
                     size_t      out_size,
                     size_t     *out_length,
                     const char *prefix)
{
  const char *list;
  const char *line;
  size_t      row_columns = 0;

  if (itl_g_option_callback == NULL) {
    return false;
  }
  list = itl_g_option_callback(TL_OPTION_LIST, prefix, NULL);
  if (list == NULL || list[0] == '\0') {
    return false;
  }
  for (line = list; *line != '\0';) {
    const char *line_end = strchr(line, '\n');
    size_t      length =
        line_end != NULL ? (size_t) (line_end - line) : strlen(line);
    char name[128];

    if (length > 0 && length < sizeof(name)) {
      memcpy(name, line, length);
      name[length] = '\0';
      if (row_columns == 0 || row_columns + 2 + length > 72) {
        itl_prefix_append(out, out_size, out_length,
                          row_columns == 0 ? "\n" : ",\n");
        row_columns = 0;
      } else {
        itl_prefix_append(out, out_size, out_length, ", ");
        row_columns += 2;
      }
      itl_prefix_append(out, out_size, out_length, name);
      row_columns += length;
    }
    if (line_end == NULL) {
      break;
    }
    line = line_end + 1;
  }

  return true;
}

/* Completes the option word of a colon set or save command in text, keeping a
   no prefix of a set word. Returns the length of text. */
ITL_DEF size_t
itl_vi_ex_complete_option(char *text, size_t text_size)
{
  const char *word = itl_vi_ex_option_word(text);
  const char *completed;
  size_t      word_start;

  if (word == NULL || itl_g_option_callback == NULL) {
    return strlen(text);
  }
  word_start = (size_t) (word - text);
  completed  = itl_g_option_callback(TL_OPTION_COMPLETE, word, NULL);
  if (completed == NULL && text[0] == 's' && text[1] == 'e' &&
      strncmp(word, "no", 2) == 0)
  {
    word_start += 2;
    completed = itl_g_option_callback(TL_OPTION_COMPLETE, word + 2, NULL);
  }
  if (completed != NULL && word_start + strlen(completed) < text_size) {
    strcpy(text + word_start, completed);
  }

  return strlen(text);
}

/* Appends name to the list in out, which shares rows between names, at most
   72 columns wide or as wide as the hint rows of a wider terminal.
   row_columns holds the width of the last row. */
ITL_DEF void
itl_list_append_name(char       *out,
                     size_t      out_size,
                     size_t     *out_length,
                     const char *name,
                     size_t     *row_columns)
{
  size_t name_length = strlen(name);
  size_t row_width   = 72;

  if (itl_g_tty_prev_cols > row_width + itl_g_hint_indent_width + 1) {
    row_width = itl_g_tty_prev_cols - itl_g_hint_indent_width - 1;
  }
  if (*row_columns == 0 || *row_columns + 2 + name_length > row_width) {
    itl_prefix_append(out, out_size, out_length,
                      *row_columns == 0 ? "\n" : ",\n");
    *row_columns = 0;
  } else {
    itl_prefix_append(out, out_size, out_length, ", ");
    *row_columns += 2;
  }
  itl_prefix_append(out, out_size, out_length, name);
  *row_columns += name_length;
}

/* Writes the M-x hint, which lists every command that starts with the text
   typed so far. A few matches take one row each with what they do, and more
   matches share rows. */
ITL_DEF void
itl_emacs_command_hint(char *out, size_t out_size, size_t *out_length)
{
  size_t text_length = strlen(itl_g_minibuffer_text);
  size_t match_count = 0;
  size_t row_columns = 0;
  size_t i;
  bool   is_described;

  for (i = 0; i < ITL_COUNTOF(itl_emacs_commands); ++i) {
    if (strncmp(itl_emacs_commands[i].name, itl_g_minibuffer_text,
                text_length) == 0)
    {
      match_count += 1;
    }
  }
  itl_prefix_append(out, out_size, out_length,
                    match_count == 0
                        ? "pressed M-x\nno command starts with this text"
                        : "pressed M-x\nenter to run the command, tab to "
                          "complete it");
  /* the header and the keys row leave the rest of the footer rows. */
  is_described = match_count <= ITL_FOOTER_ROWS_MAX - 2;
  for (i = 0; i < ITL_COUNTOF(itl_emacs_commands); ++i) {
    const char *name = itl_emacs_commands[i].name;

    if (strncmp(name, itl_g_minibuffer_text, text_length) != 0) continue;
    if (is_described) {
      itl_prefix_append(out, out_size, out_length, "\n");
      itl_prefix_append(out, out_size, out_length, name);
      itl_prefix_append(out, out_size, out_length, "  ");
      itl_prefix_append(out, out_size, out_length,
                        itl_emacs_commands[i].summary);
    } else {
      itl_list_append_name(out, out_size, out_length, name, &row_columns);
    }
  }
}

/* The colon commands as :help lists them. */
static const char *const itl_vi_ex_command_names[] = {
    "w",    "write", "q", "q!",   "quit", "wq",   "wq!",    "wqa",
    "wqa!", "x",     "s", "%s",   "&",    "&&",   "u",      "undo",
    "red",  "redo",  "e", "edit", "set",  "save", "format", "%format",
    "N",    "$",     "h", "help", "fzf",
};

/* A streamed name is borrowed until the next row lookup. */
ITL_DEF const char *
itl_picker_row_name(const tl_completion *paths, size_t row)
{
  return paths->path_row_name != NULL ? paths->path_row_name(row)
                                      : paths->candidates[row];
}

/* Write the hint of the open prefix into out, or return false when no key
   waits. A vi count, register, or operator held between keys in normal mode
   counts as a prefix too. The keys typed so far are the header, and the keys
   that complete them are the body. */
ITL_DEF bool
itl_prefix_hint(char *out, size_t out_size)
{
  char        keys[48];
  char        digits[24];
  size_t      keys_length = 0;
  size_t      out_length  = 0;
  const char *waiting_for;
  bool        is_vi_held =
      itl_g_edit_mode == TL_EDIT_MODE_VI_COMMAND &&
      (itl_g_vi_pending_operator != ITL_VI_OP_NONE ||
       itl_g_vi_pending_count > 0 || itl_g_vi_pending_register != 0);

  out[0] = '\0';
  if (itl_g_prefix_kind == ITL_PREFIX_CTRL_X) {
    itl_prefix_append(out, out_size, &out_length,
                      "pressed ctrl-x\nctrl-e to edit in $VISUAL, "
                      "ctrl-u to undo, z to repeat the last M-x command, ");
    if (itl_g_file_picker_quote != NULL || itl_g_open_file_callback != NULL) {
      itl_prefix_append(out, out_size, &out_length,
                        "ctrl-f to fuzzy file search, ");
    }
    itl_prefix_append(out, out_size, &out_length,
                      itl_g_save_callback != NULL
                          ? "s or ctrl-s to save, ctrl-c to leave"
                          : "ctrl-c to leave the shell");
    return true;
  }
  if (itl_g_prefix_kind == ITL_PREFIX_VI_EX &&
      itl_vi_ex_option_word(itl_g_minibuffer_text) != NULL)
  {
    const char *word = itl_vi_ex_option_word(itl_g_minibuffer_text);

    itl_prefix_append(out, out_size, &out_length,
                      "pressed :\ntab to complete the option, enter to "
                      "apply it");
    if (!itl_option_list_rows(out, out_size, &out_length, word) &&
        strncmp(word, "no", 2) == 0)
    {
      (void) itl_option_list_rows(out, out_size, &out_length, word + 2);
    }
    return true;
  }
  if (itl_g_prefix_kind == ITL_PREFIX_VI_EX) {
    itl_prefix_append(out, out_size, &out_length,
                      "pressed :\nenter to run the command\n");
    if (itl_g_save_callback != NULL) {
      itl_prefix_append(out, out_size, &out_length, "w or write to save, ");
    }
    itl_prefix_append(out, out_size, &out_length,
                      "q, q!, or quit to quit, wq, wq!, wqa, wqa!, or x "
                      "to save and quit\n"
                      "s/old/new/ or %s/old/new/ with an optional g "
                      "to substitute\n"
                      "u or undo to undo, red or redo to redo\n"
                      "e or edit to edit in $VISUAL\n"
                      "fzf to open the file picker\n"
                      "&, &&, or s to repeat the substitution\n"
                      "set option=value, set option, set nooption, or set "
                      "option? to set or show an option\n"
                      "save or save option to store the options\n"
                      "format or %format to format the row or the buffer");
    return true;
  }
  if (itl_g_prefix_kind == ITL_PREFIX_EMACS_X) {
    itl_emacs_command_hint(out, out_size, &out_length);
    return true;
  }
  if (itl_g_prefix_kind == ITL_PREFIX_MINIBUFFER) {
    itl_prefix_append(out, out_size, &out_length, itl_g_minibuffer_hint);
    if (itl_g_minibuffer_completes_options) {
      (void) itl_option_list_rows(out, out_size, &out_length,
                                  itl_g_minibuffer_text);
    }
    return true;
  }
  if (itl_g_prefix_kind == ITL_PREFIX_NONE && !is_vi_held) {
    if (itl_g_editor_message[0] != '\0') {
      itl_prefix_append(out, out_size, &out_length, itl_g_editor_message);
      return true;
    }
    return false;
  }

  if (is_vi_held && itl_g_vi_pending_register != 0) {
    keys[keys_length++] = '"';
    keys[keys_length++] = itl_g_vi_pending_register;
  }
  if (is_vi_held) {
    size_t part;
    for (part = 0; part < 2; ++part) {
      size_t count = part == 0 ? itl_g_vi_operator_count : itl_g_vi_pending_count;
      size_t digit_count = 0;
      while (count > 0 && digit_count < sizeof(digits)) {
        digits[digit_count++] = (char) ('0' + count % 10);
        count /= 10;
      }
      while (digit_count > 0) keys[keys_length++] = digits[--digit_count];
      if (part == 0 && itl_g_vi_pending_operator == ITL_VI_OP_WRAP) {
        keys[keys_length++] = 'g';
        keys[keys_length++] = 'q';
      } else if (part == 0 && itl_g_vi_pending_operator != ITL_VI_OP_NONE) {
        keys[keys_length++] = itl_g_vi_pending_operator == ITL_VI_OP_DELETE ? 'd'
                            : itl_g_vi_pending_operator == ITL_VI_OP_CHANGE ? 'c' : 'y';
      }
    }
  }

  switch (itl_g_prefix_kind) {
  case ITL_PREFIX_VI_REGISTER:
    keys[keys_length++] = '"';
    waiting_for         = "a register from a to z";
    break;
  case ITL_PREFIX_VI_FIND:
    keys[keys_length++] = (char) itl_g_prefix_key;
    if (itl_g_prefix_key == 'f') {
      waiting_for = "a character to find";
    } else if (itl_g_prefix_key == 'F') {
      waiting_for = "a character to find backward";
    } else if (itl_g_prefix_key == 't') {
      waiting_for = "a character to stop before";
    } else {
      waiting_for = "a character to stop after";
    }
    break;
  case ITL_PREFIX_VI_REPLACE:
    keys[keys_length++] = 'r';
    waiting_for         = "a replacement character";
    break;
  case ITL_PREFIX_VI_G:
    keys[keys_length++] = 'g';
    waiting_for         = "g to go to the first row, or q and a motion to wrap "
                          "the lines it covers";
    break;
  default:
    if (itl_g_vi_pending_operator == ITL_VI_OP_DELETE) {
      waiting_for = "a motion such as w, b, e, $, 0, ^, f, t, F, T, h, l, j, "
                    "k, W, B, E, d again to delete the line, or ; and , to "
                    "repeat a find";
    } else if (itl_g_vi_pending_operator == ITL_VI_OP_CHANGE) {
      waiting_for = "a motion such as w, b, e, $, 0, ^, f, t, F, T, h, l, j, "
                    "k, W, B, E, c again to change the line, or ; and , to "
                    "repeat a find";
    } else if (itl_g_vi_pending_operator == ITL_VI_OP_YANK) {
      waiting_for = "a motion such as w, b, e, $, 0, ^, f, t, F, T, h, l, j, "
                    "k, W, B, E, y again to yank the line, or ; and , to "
                    "repeat a find";
    } else if (itl_g_vi_pending_operator == ITL_VI_OP_WRAP) {
      waiting_for = "a motion such as j, k, {, or } to wrap the lines it "
                    "covers, or q again to wrap the current line";
    } else if (itl_g_vi_pending_count > 0) {
      waiting_for = "a command or a motion";
    } else {
      waiting_for = "a command such as d, c, y, p, P, x, X, D, C, s, or S";
    }
    break;
  }

  keys[keys_length] = '\0';
  itl_prefix_append(out, out_size, &out_length, "pressed ");
  itl_prefix_append(out, out_size, &out_length, keys);
  itl_prefix_append(out, out_size, &out_length, "\nwaiting for ");
  itl_prefix_append(out, out_size, &out_length, waiting_for);

  return true;
}

/* The rows free under an input block of block_rows rows on a terminal of
   tty_rows rows. The whole block is held back, as the menu holds it back,
   since the terminal scrolls the prompt away once the rows below it are
   overrun. */
ITL_DEF size_t
itl_hint_row_budget(size_t tty_rows, size_t block_rows)
{
  block_rows += itl_full_screen_title_rows();

  return tty_rows > block_rows ? tty_rows - block_rows : 0;
}

/* The byte length of the longest start of text whose display width fits
   limit. A wide character that would cross the limit is left out. */
ITL_DEF size_t
itl_hint_fit(const char *text, size_t length, size_t limit)
{
  size_t offset = 0;

  if (itl_strn_width_walk(text, length, limit, &offset) > limit && limit > 0) {
    itl_strn_width_walk(text, length, limit - 1, &offset);
  }

  return offset;
}

/* Append one row to the next layout: the style, the indent, length bytes of
   text, an ellipsis when is_cut, and the reset, after a line feed when a row
   came before it. */
ITL_DEF void
itl_hint_append_row(const char *text, size_t length, bool is_cut)
{
  bool        is_input_row =
      itl_g_hint_next_rows == 0 && itl_g_minibuffer_label != NULL;
  size_t      input_start = is_input_row ? itl_g_hint_input_start : length;
  const char *open        = is_input_row ? "" : itl_color_sequence(itl_g_hint_sgr);
  const char *reset       = itl_color_sequence(ITL_HIGHLIGHT_RESET);
  size_t      open_len    = strlen(open);
  size_t      reset_len   = strlen(reset);
  char       *out         = itl_g_hint_next + itl_g_hint_next_len;

  while (length > 0 && text[length - 1] == ' ') {
    length -= 1;
  }

  if (itl_g_hint_next_rows > 0) {
    *out++ = '\n';
  }
  memcpy(out, open, open_len);
  out += open_len;
  memcpy(out, ITL_HINT_INDENT, itl_g_hint_indent_width);
  out += itl_g_hint_indent_width;
  if (input_start < length) {
    tl_highlight_span span = itl_minibuffer_input_span(input_start, length);
    size_t sgr_len         = strlen(span.sgr);

    memcpy(out, text, span.start);
    out += span.start;
    memcpy(out, span.sgr, sgr_len);
    out += sgr_len;
    text += span.start;
    length = span.end - span.start;
  }
  memcpy(out, text, length);
  out += length;
  if (is_cut) {
    memcpy(out, ITL_PROMPT_ELLIPSIS, ITL_PROMPT_ELLIPSIS_WIDTH);
    out += ITL_PROMPT_ELLIPSIS_WIDTH;
  }
  memcpy(out, reset, reset_len);
  out += reset_len;
  *out = '\0';

  itl_g_hint_next_len = (size_t) (out - itl_g_hint_next);
  itl_g_hint_next_rows += 1;
}

/* Append text as one row of at most room columns, cut with an ellipsis when
   it is wider. */
ITL_DEF void
itl_hint_append_cut_row(const char *text, size_t length, size_t room)
{
  if (itl_strn_width_walk(text, length, (size_t) -1, NULL) <= room) {
    itl_hint_append_row(text, length, false);
    return;
  }

  itl_hint_append_row(
      text, itl_hint_fit(text, length, room - ITL_PROMPT_ELLIPSIS_WIDTH), true);
}

/* Lay the hint source out for a terminal of cols columns with row_budget rows
   free under the input. Every row keeps the last column free. The header takes
   its own row while a body row still fits under it, and otherwise the body is
   shown alone. The body wraps at spaces, a word wider than a row is split, and
   the last row it may take is cut with an ellipsis when text remains. */
ITL_DEF void
itl_picker_layout(size_t cols, size_t row_budget);

ITL_DEF void
itl_hint_layout(size_t cols, size_t row_budget)
{
  size_t      room     = cols > 1 ? cols - 1 : 0;
  const char *body     = itl_g_hint_source + itl_g_hint_header_len;
  size_t      body_len = itl_g_hint_source_len - itl_g_hint_header_len;
  size_t      text_room, body_rows;
  bool        is_split;

  itl_g_hint_layout_cols = cols;
  itl_g_hint_layout_rows = row_budget;
  itl_g_hint_next_len    = 0;
  itl_g_hint_next_rows   = 0;
  itl_g_hint_next[0]     = '\0';

  if (itl_g_minibuffer_paths != NULL) {
    itl_picker_layout(cols, row_budget);
    return;
  }

  if (itl_g_hint_source_len == 0 || row_budget == 0 ||
      room <= itl_g_hint_indent_width + ITL_PROMPT_ELLIPSIS_WIDTH + 1)
  {
    return;
  }

  text_room = room - itl_g_hint_indent_width;
  if (row_budget > ITL_HINT_ROWS_MAX) {
    row_budget = ITL_HINT_ROWS_MAX;
  }

  is_split = memchr(body, '\n', body_len) != NULL;
  while (!is_split && body_len > 0 && body[0] == ' ') {
    body += 1;
    body_len -= 1;
  }

  if (itl_g_hint_header_len > 0 && (body_len == 0 || row_budget >= 2)) {
    itl_hint_append_cut_row(itl_g_hint_source, itl_g_hint_header_len,
                            text_room);
    row_budget -= 1;
  }
  body_rows = ITL_MIN(row_budget, is_split ? ITL_HINT_ROWS_MAX - 1
                                           : ITL_HINT_WRAPPED_ROWS_MAX);

  /* A body with more lines than rows starts so that its first line marked
     with '>' sits in the middle of the rows, or as near as the lines allow. */
  if (is_split && body_rows > 0) {
    size_t line_count  = 1;
    size_t marked_line = 0;
    bool   has_mark    = body_len > 0 && body[0] == '>';
    size_t i;

    for (i = 0; i + 1 < body_len; ++i) {
      if (body[i] != '\n') {
        continue;
      }
      if (!has_mark && body[i + 1] == '>') {
        has_mark    = true;
        marked_line = line_count;
      }
      line_count += 1;
    }

    if (line_count > body_rows && marked_line > body_rows / 2) {
      size_t skip =
          ITL_MIN(marked_line - body_rows / 2, line_count - body_rows);

      for (i = 0; i < body_len && skip > 0; ++i) {
        if (body[i] == '\n') {
          skip -= 1;
        }
      }
      body += i;
      body_len -= i;
    }
  }

  /* A body with line breaks keeps one row per line, each cut to the width
     with its leading blanks kept, so the host can align columns. */
  while (is_split && body_len > 0 && body_rows > 0) {
    const char *line_end = (const char *) memchr(body, '\n', body_len);
    size_t line_len = line_end != NULL ? (size_t) (line_end - body) : body_len;

    itl_hint_append_cut_row(body, line_len, text_room);
    body_rows -= 1;
    if (line_end == NULL) {
      break;
    }
    body += line_len + 1;
    body_len -= line_len + 1;
  }

  while (!is_split && body_len > 0 && body_rows > 0) {
    size_t fit, end;

    if (body_rows == 1) {
      itl_hint_append_cut_row(body, body_len, text_room);
      break;
    }

    fit = itl_hint_fit(body, body_len, text_room);
    if (fit >= body_len) {
      itl_hint_append_row(body, body_len, false);
      break;
    }
    if (fit == 0) {
      break;
    }

    end = fit;
    if (body[fit] != ' ') {
      while (end > 0 && body[end - 1] != ' ') {
        end -= 1;
      }
      if (end == 0) {
        end = fit;
      }
    }

    itl_hint_append_row(body, end, false);
    body += end;
    body_len -= end;
    while (body_len > 0 && body[0] == ' ') {
      body += 1;
      body_len -= 1;
    }
    body_rows -= 1;
  }
}

/* Drop the hint the next frame wants, so it draws none. */
ITL_DEF void
itl_hint_drop_next(void)
{
  itl_g_hint_source_len = 0;
  itl_g_hint_header_len = 0;
  itl_g_hint_next_len   = 0;
  itl_g_hint_next_rows  = 0;
  itl_g_hint_next[0]    = '\0';
}

/* Append n in decimal to out. */
ITL_DEF void
itl_prefix_append_size(char *out, size_t out_size, size_t *length, size_t n)
{
  char   digits[24];
  size_t digit_count = sizeof(digits) - 1;

  digits[digit_count] = '\0';
  do {
    digits[--digit_count] = (char) ('0' + n % 10);
    n /= 10;
  } while (n > 0 && digit_count > 0);
  itl_prefix_append(out, out_size, length, digits + digit_count);
}

/* An open command line takes the first row, with its keys underneath.
   A held prefix or a message comes next, otherwise show the file status
   and caret position, then the edit mode and its keys or save message. */
ITL_DEF const char *
itl_full_screen_rows(char        *out,
                     size_t       out_size,
                     const char  *line,
                     size_t       cursor_byte)
{
  char        keys_text[1024];
  const char *mode;
  const char *keys;
  size_t      out_length  = 0;
  size_t      line_number = 1;
  size_t      line_count  = 1;
  size_t      column      = 1;
  size_t      i;

  out[0]                    = '\0';
  itl_g_footer_shows_status = false;

  if (itl_g_minibuffer_label != NULL) {
    itl_prefix_append(out, out_size, &out_length, itl_g_minibuffer_label);
    itl_prefix_append(out, out_size, &out_length, itl_g_minibuffer_text);
    if (itl_prefix_hint(keys_text, sizeof(keys_text)) &&
        strchr(keys_text, '\n') != NULL)
    {
      itl_prefix_append(out, out_size, &out_length, strchr(keys_text, '\n'));
    }
    return out;
  }
  if (itl_prefix_hint(out, out_size)) {
    return out;
  }
  itl_g_footer_shows_status = true;

  /* The line breaks are found with memchr, and only the caret's line is
     walked by codepoint for the column. A frame that draws the same line
     keeps the line count and the file state and counts only the breaks
     between the last caret and this one. */
  {
    itl_full_screen_rows_cache *cache      = &itl_g_rows_cache;
    size_t                      line_size  = 0;
    size_t                      line_start = 0;
    const char                 *found      = line;

    if (itl_g_is_frame_text_unchanged && cache->is_valid &&
        cache->saved_serial == itl_g_saved_text_serial)
    {
      line_size   = cache->line_size;
      line_count  = cache->line_count;
      line_number = cache->line_number;
      line_start  = cache->line_start;
      if (cursor_byte > line_size) {
        cursor_byte = line_size;
      }
      for (i = cache->cursor_byte; i < cursor_byte; ++i) {
        if (line[i] == '\n') {
          line_number += 1;
          line_start = i + 1;
        }
      }
      if (cursor_byte < cache->cursor_byte) {
        for (i = cursor_byte; i < cache->cursor_byte; ++i) {
          if (line[i] == '\n') {
            line_number -= 1;
          }
        }
        line_start = cursor_byte;
        while (line_start > 0 && line[line_start - 1] != '\n') {
          line_start -= 1;
        }
      }
    } else {
      line_size = strlen(line);
      while ((found = (const char *) memchr(
                  found, '\n', line_size - (size_t) (found - line))) != NULL)
      {
        size_t position = (size_t) (found - line);

        line_count += 1;
        if (position < cursor_byte) {
          line_number += 1;
          line_start = position + 1;
        }
        found += 1;
      }
      cache->is_saved_different =
          itl_g_saved_text != NULL && strcmp(line, itl_g_saved_text) != 0;
      cache->saved_serial = itl_g_saved_text_serial;
      cache->line_size    = line_size;
      cache->line_count   = line_count;
      cache->is_valid     = true;
    }
    cache->cursor_byte = cursor_byte;
    cache->line_number = line_number;
    cache->line_start  = line_start;

    for (i = line_start; i < cursor_byte && i < line_size; ++i) {
      if (((uint8_t) line[i] & 0xC0) != 0x80) {
        column += 1;
      }
    }
  }

  switch (itl_g_edit_mode) {
  case TL_EDIT_MODE_EMACS:      mode = "emacs"; break;
  case TL_EDIT_MODE_VI_INSERT:  mode = "vi insert"; break;
  case TL_EDIT_MODE_VI_COMMAND: mode = "vi normal"; break;
  default:                      mode = "vi visual"; break;
  }

  if (itl_g_status != NULL && itl_g_status[0] != '\0') {
    itl_prefix_append(out, out_size, &out_length, itl_g_status);
    itl_prefix_append(out, out_size, &out_length, ". ");
  }
  itl_prefix_append(out, out_size, &out_length, "line ");
  itl_prefix_append_size(out, out_size, &out_length, line_number);
  itl_prefix_append(out, out_size, &out_length, " of ");
  itl_prefix_append_size(out, out_size, &out_length, line_count);
  itl_prefix_append(out, out_size, &out_length, ", column ");
  itl_prefix_append_size(out, out_size, &out_length, column);
  itl_prefix_append(out, out_size, &out_length, ", byte ");
  itl_prefix_append_size(out, out_size, &out_length,
                         itl_g_rows_cache.cursor_byte -
                             itl_g_rows_cache.line_start + 1);
  if (itl_g_rows_cache.is_saved_different) {
    itl_prefix_append(out, out_size, &out_length, ", unsaved changes");
  }
  switch (itl_g_edit_mode) {
  case TL_EDIT_MODE_EMACS:
    keys = itl_g_emacs_selection_active
               ? "ctrl-w to cut, alt-w to copy, alt-q to wrap, backspace to "
                 "delete, ctrl-g to leave the selection"
               : "ctrl-x to see the menu, alt-x to run a command";
    break;
  case TL_EDIT_MODE_VI_INSERT:
    keys = "esc to leave insert mode";
    break;
  case TL_EDIT_MODE_VI_COMMAND:
    keys = ": to enter a command, i to insert, d to delete, c to change, "
           "r to replace, y to yank, p to paste, v to select, u to undo";
    break;
  default:
    keys = ": to run a command on the selection, d to delete, c to change, "
           "y to yank, esc to leave the selection";
    break;
  }
  itl_prefix_append(out, out_size, &out_length, "\nemulating ");
  itl_prefix_append(out, out_size, &out_length, mode);
  itl_prefix_append(out, out_size, &out_length, ". ");
  itl_prefix_append(out, out_size, &out_length,
                    itl_g_save_message[0] != '\0' ? itl_g_save_message : keys);

  return out;
}

/* Ask the host for the hint of this line and lay it out for the terminal. An
   open prefix takes the rows before the host is asked, and only while the
   rows are enabled, held by nothing, and not closed. The first line break ends
   the header, and control bytes, later line breaks among them, become spaces.
   The result lands in itl_g_hint_next, empty for no hint. */
ITL_DEF void
itl_hint_compose(const char *line,
                 size_t      cursor_byte,
                 size_t      cols,
                 size_t      row_budget)
{
  char        prefix_text[1024];
  const char *sgr      = NULL;
  const char *returned = NULL;
  const char *line_break;
  size_t      text_bytes  = 0, kept_bytes = 0, header_end, i;
  size_t      input_start = itl_g_minibuffer_label != NULL
                                ? strlen(itl_g_minibuffer_label)
                                : (size_t) -1;

  itl_g_hint_source_len = 0;
  itl_g_hint_header_len = 0;
  itl_g_hint_source[0]  = '\0';
  itl_g_hint_input_start = (size_t) -1;

  if (itl_g_minibuffer_paths != NULL) {
    itl_g_footer_shows_status = false;
    itl_hint_layout(cols, row_budget);
    return;
  } else if (itl_g_full_screen) {
    returned =
        itl_full_screen_rows(prefix_text, sizeof(prefix_text), line, cursor_byte);
  } else if (itl_g_hint_callback != NULL && itl_g_hint_hold_count == 0 &&
             !itl_g_hint_is_closed)
  {
    if (itl_prefix_hint(prefix_text, sizeof(prefix_text))) {
      returned = prefix_text;
    } else {
      returned = itl_g_hint_callback(line, cursor_byte, &sgr);
    }
  }

  if (returned != NULL) {
    while (text_bytes < ITL_HINT_TEXT_MAX && returned[text_bytes] != '\0') {
      text_bytes += 1;
    }
  }

  line_break =
      text_bytes > 0 ? (const char *) memchr(returned, '\n', text_bytes) : NULL;
  header_end = line_break != NULL ? (size_t) (line_break - returned) : 0;
  if (header_end > 0 && returned[header_end - 1] == '\r') {
    header_end -= 1;
  }

  i = 0;
  while (i < text_bytes) {
    uint8_t byte            = (uint8_t) returned[i];
    bool    is_after_joiner = false;
    size_t  step_bytes, step_width;
    bool    is_notation;

    if (i == input_start) itl_g_hint_input_start = kept_bytes;
    if (line_break != NULL && i == header_end) {
      itl_g_hint_header_len = kept_bytes;
      i                     = (size_t) (line_break - returned) + 1;
      continue;
    }

    itl_visible_step(returned + i, text_bytes - i, &is_after_joiner,
                     &step_bytes, &step_width);
    is_notation = step_bytes == 1
                      ? byte < 0x20 || byte >= 0x7F
                      : byte == 0xC2 && (uint8_t) returned[i + 1] < 0xA0;
    /* A line break after the header starts a new body row. */
    if (byte == '\n' && line_break != NULL && i > header_end) {
      itl_g_hint_source[kept_bytes++] = '\n';
    } else if (is_notation) {
      itl_g_hint_source[kept_bytes++] = ' ';
    } else {
      memcpy(itl_g_hint_source + kept_bytes, returned + i, step_bytes);
      kept_bytes += step_bytes;
    }
    i += step_bytes;
  }
  itl_g_hint_source_len         = kept_bytes;
  itl_g_hint_source[kept_bytes] = '\0';

  if (sgr == NULL || strlen(sgr) >= ITL_HINT_SGR_MAX) {
    sgr = ITL_DIM_SGR;
  }
  memcpy(itl_g_hint_sgr, sgr, strlen(sgr) + 1);

  itl_hint_layout(cols, row_budget);
}

/* The byte offset of the codepoint at index in line. */
ITL_DEF size_t
itl_string_byte_offset(const itl_string_t *line, size_t index)
{
  size_t offset = 0;
  size_t i;

  /* Every codepoint of a line with as many bytes as codepoints is one byte. */
  if (line->size == line->length) {
    return ITL_MIN(index, line->length);
  }
  for (i = 0; i < index && i < line->length; ++i) {
    offset += line->chars[i].size;
  }

  return offset;
}

/* The caret's byte offset into the serialized line. */
ITL_DEF size_t
itl_le_cursor_byte_offset(const itl_le_t *le)
{
  return itl_string_byte_offset(le->line, le->cursor_position);
}

ITL_DEF bool
itl_hint_is_unchanged(void)
{
  return itl_g_hint_next_len == itl_g_hint_shown_len &&
         memcmp(itl_g_hint_next, itl_g_hint_shown, itl_g_hint_next_len) == 0;
}

/* Bring the rows under the last input row to the composed ones, laid out again
   first when the block leaves a different number of rows free. The caret
   must sit on that last row. A line feed enters each row, which scrolls the
   screen when the block ends at the bottom, rows on screen past the new last
   row are erased, and steps up return to the caret's row, with the column left
   for the caller to restore. */
ITL_DEF void
itl_le_tty_draw_hint(itl_char_buf_t *b, size_t row_budget)
{
  size_t row_count, row, offset = 0, shown_offset = 0;

  if (row_budget != itl_g_hint_layout_rows) {
    itl_hint_layout(itl_g_hint_layout_cols, row_budget);
  }
  if (itl_hint_is_unchanged()) {
    return;
  }

  row_count = ITL_MAX(itl_g_hint_next_rows, itl_g_hint_shown_rows);
  for (row = 0; row < row_count; ++row) {
    itl_char_buf_append_cstr(b, ITL_LF);

    if (row < itl_g_hint_next_rows) {
      const char *start = itl_g_hint_next + offset;
      const char *end =
          (const char *) memchr(start, '\n', itl_g_hint_next_len - offset);
      size_t length =
          end != NULL ? (size_t) (end - start) : itl_g_hint_next_len - offset;
      const char *shown       = itl_g_hint_shown + shown_offset;
      const char *shown_end   = NULL;
      size_t      shown_count = 0;

      if (row < itl_g_hint_shown_rows && shown_offset <= itl_g_hint_shown_len) {
        shown_end = (const char *) memchr(shown, '\n',
                                          itl_g_hint_shown_len - shown_offset);
        shown_count = shown_end != NULL ? (size_t) (shown_end - shown)
                                        : itl_g_hint_shown_len - shown_offset;
        shown_offset += shown_count + 1;
      }

      /* A row the screen already shows is passed over. */
      if (row >= itl_g_hint_shown_rows || shown_count != length ||
          memcmp(shown, start, length) != 0)
      {
        ITL_TTY_MOVE_TO_COLUMN(b, 1);
        itl_char_buf_append_bytes(b, start, length);
        ITL_TTY_CLEAR_TO_END(b);
      }
      offset += length + 1;
    } else {
      ITL_TTY_MOVE_TO_COLUMN(b, 1);
      ITL_TTY_CLEAR_WHOLE_LINE(b);
    }
  }

  if (row_count > 0) {
    ITL_TTY_MOVE_UP(b, row_count);
  }

  memcpy(itl_g_hint_shown, itl_g_hint_next, itl_g_hint_next_len);
  itl_g_hint_shown_len  = itl_g_hint_next_len;
  itl_g_hint_shown_rows = itl_g_hint_next_rows;
}

/* Erase the hint rows from the first of them, with the cursor in its first
   column, and come back to that row. */
ITL_DEF void
itl_le_tty_erase_hint_rows(itl_char_buf_t *b)
{
  size_t row;

  for (row = 0; row < itl_g_hint_shown_rows; ++row) {
    if (row > 0) {
      ITL_TTY_MOVE_DOWN(b, 1);
    }
    ITL_TTY_CLEAR_WHOLE_LINE(b);
  }
  if (itl_g_hint_shown_rows > 1) {
    ITL_TTY_MOVE_UP(b, itl_g_hint_shown_rows - 1);
  }

  itl_hint_forget_shown();
}

/* The column the right prompt starts at when the first input row ends at
   row_end_col, or zero when it is not drawn. It ends at the right edge and
   keeps one free column after the row. A prompt cut to fit
   leaves no room for it. */
ITL_DEF size_t
itl_right_prompt_column(const itl_le_t *le, size_t row_end_col, size_t cols)
{
  if (itl_g_right_prompt_width == 0 || itl_g_right_prompt_is_held ||
      le->prompt_width >= cols ||
      row_end_col + itl_g_right_prompt_width + 1 > cols)
  {
    return 0;
  }

  return cols - itl_g_right_prompt_width;
}

/* Draw the right prompt on the current row from start_col. The caller moves
   the caret back afterwards. */
ITL_DEF void
itl_le_tty_draw_right_prompt(itl_char_buf_t *b, size_t start_col)
{
  ITL_TTY_MOVE_TO_COLUMN(b, start_col + 1);
  itl_char_buf_append_cstr(b, itl_g_right_prompt);
  itl_char_buf_append_cstr(b, itl_color_sequence(ITL_HIGHLIGHT_RESET));
}

/* Draw the title on the top row, cut to the width as a prompt is, and park at
   the block top under it. */
ITL_DEF void
itl_le_tty_draw_title(itl_char_buf_t *b, size_t cols)
{
  size_t title_rows  = 0;
  size_t title_width = itl_prompt_last_row_width(itl_g_title, &title_rows);
  size_t rendered_width;
  size_t cut =
      itl_prompt_render_cut(itl_g_title, title_width, cols, &rendered_width);

  itl_char_buf_append_cstr(b, "\x1b[1;1H");
  if (cut == 0) {
    itl_char_buf_append_cstr(b, itl_g_title);
  } else if (rendered_width > 0) {
    itl_char_buf_append_cstr(b, ITL_PROMPT_ELLIPSIS);
    itl_char_buf_append_cstr(b, itl_g_title + cut);
  }
  itl_char_buf_append_cstr(b, itl_color_sequence(ITL_HIGHLIGHT_RESET));
  ITL_TTY_CLEAR_TO_END(b);
  itl_char_buf_append_cstr(b, "\x1b[2;1H");
}

/* Folds the SGR sequences of text into state, the sequences in effect since
   the last reset, so a row drawn alone can start with the colors it had. */
ITL_DEF void
itl_sgr_state_fold(itl_char_buf_t *state, const char *text, size_t size)
{
  size_t i = 0;

  while (i + 2 < size) {
    size_t end = i + 2;

    if (text[i] != 0x1b || text[i + 1] != '[') {
      i += 1;
      continue;
    }

    while (end < size && (isdigit((unsigned char) text[end]) ||
                          text[end] == ';' || text[end] == ':'))
    {
      end += 1;
    }

    if (end < size && text[end] == 'm') {
      bool is_reset = end == i + 2 || (end == i + 3 && text[i + 2] == '0');

      if (is_reset) {
        ITL_CHAR_BUF_CLEAR(state);
      } else {
        itl_char_buf_append_bytes(state, text + i, end + 1 - i);
      }
    }

    i = end + 1;
  }
}

/* Whether row index of the new rows equals row old_index of the cached rows,
   where an index out of the cached rows matches nothing. */
ITL_DEF bool
itl_row_cache_matches(const itl_char_buf_t *rows,
                      const size_t         *ends,
                      size_t                index,
                      size_t                old_index)
{
  size_t start, old_start, size;

  if (old_index >= itl_g_row_cache_count) {
    return false;
  }

  start     = index == 0 ? 0 : ends[index - 1];
  old_start = old_index == 0 ? 0 : itl_g_row_cache_ends[old_index - 1];
  size      = ends[index] - start;

  return size == itl_g_row_cache_ends[old_index] - old_start &&
         memcmp(rows->data + start, itl_g_row_cache.data + old_start, size) ==
             0;
}

/* The bytes at the start of a new row that equal its previous version and
   end at a point where drawing can resume: after a CSI or two-byte escape
   sequence or a printable ASCII character, at a column before cols. column is
   set to the screen column there. A wider or joined character or an OSC
   sequence ends the run, so the column stays exact. */
ITL_DEF size_t
itl_row_common_prefix(const char *row,
                      size_t      size,
                      const char *old_row,
                      size_t      old_size,
                      size_t      cols,
                      size_t     *column)
{
  size_t i = 0, count = 0;

  *column = 0;
  while (i < size && i < old_size && row[i] == old_row[i]) {
    if (row[i] == 0x1b) {
      size_t end = i + 1;

      if (end < size && row[end] == ']') {
        break;
      }
      if (end < size && row[end] == '[') {
        end += 1;
        while (end < size && !(row[end] >= 0x40 && row[end] <= 0x7e)) {
          end += 1;
        }
      }
      end += 1;
      if (end > size || end > old_size || memcmp(row + i, old_row + i, end - i))
      {
        break;
      }

      i     = end;
      count = i;
      continue;
    }

    if ((uint8_t) row[i] < 0x20 || (uint8_t) row[i] >= 0x7f ||
        *column + 1 >= cols)
    {
      break;
    }

    i += 1;
    *column += 1;
    count = i;
  }

  return count;
}

/* Replaces the full redraw of a full-screen frame in b, which clears every row
   from clear_start and draws them from rows_start to its end, with a redraw
   of the rows that differ from the previous frame. The rows run from the title
   row, which ends at the move to the second row, down to the last window row,
   one row per line feed. Each row is compared with the colors it starts with.
   A changed row is drawn again from its first changed character, and the
   frame ends on the last window row. When the window rows moved by some rows,
   the terminal scrolls them first, so only the rows that came into view are
   drawn. Returns whether b was replaced. */
ITL_DEF bool
itl_le_tty_redraw_changed_rows(itl_char_buf_t *b,
                               size_t          clear_start,
                               size_t          rows_start,
                               size_t          tty_rows,
                               size_t          tty_cols)
{
  size_t            hint_start    = b->size;
  bool              is_applied    = false;
  static const char TITLE_START[] = "\x1b[1;1H";
  static const char TITLE_END[]   = "\x1b[2;1H";

  itl_char_buf_t *rows  = itl_char_buf_alloc();
  itl_char_buf_t *state = itl_char_buf_alloc();
  size_t          ends[ITL_ROW_CACHE_MAX_ROWS];
  size_t          row_count = 0, first_row = 1, position = rows_start, i;
  bool            is_valid = true;

  /* The title row is drawn by absolute moves, and the window rows after it
     start on the second screen row. */
  if (hint_start - position >= sizeof(TITLE_START) - 1 &&
      memcmp(b->data + position, TITLE_START, sizeof(TITLE_START) - 1) == 0)
  {
    const char *title = b->data + position + sizeof(TITLE_START) - 1;
    size_t      left  = hint_start - position - (sizeof(TITLE_START) - 1);
    size_t      title_size;

    for (title_size = 0; title_size + sizeof(TITLE_END) - 1 <= left;
         ++title_size)
    {
      if (memcmp(title + title_size, TITLE_END, sizeof(TITLE_END) - 1) == 0) {
        break;
      }
    }

    if (title_size + sizeof(TITLE_END) - 1 > left) {
      is_valid = false;
    } else {
      itl_char_buf_append_bytes(rows, title, title_size);
      itl_sgr_state_fold(state, title, title_size);
      ends[row_count++] = rows->size;
      position =
          (size_t) (title - b->data) + title_size + sizeof(TITLE_END) - 1;
    }
  } else {
    first_row = 1 + itl_full_screen_title_rows();
  }

  while (is_valid && row_count < ITL_ROW_CACHE_MAX_ROWS) {
    const char *start = b->data + position;
    const char *line_feed =
        (const char *) memchr(start, '\n', hint_start - position);
    size_t size         = line_feed != NULL ? (size_t) (line_feed - start)
                                            : hint_start - position;
    size_t content_size = size > 0 && start[size - 1] == '\r' ? size - 1 : size;

    itl_char_buf_append_bytes(rows, state->data, state->size);
    itl_char_buf_append_bytes(rows, start, content_size);
    itl_sgr_state_fold(state, start, content_size);
    ends[row_count++] = rows->size;

    if (line_feed == NULL) {
      break;
    }
    position += size + 1;
  }
  if (row_count == ITL_ROW_CACHE_MAX_ROWS) {
    is_valid = false;
  }

  if (is_valid && itl_g_row_cache_count == row_count &&
      itl_g_row_cache_tty_rows == tty_rows &&
      itl_g_row_cache_tty_cols == tty_cols &&
      itl_g_row_cache_flush_count == itl_g_flush_count)
  {
    itl_char_buf_t *out        = itl_char_buf_alloc();
    itl_char_buf_t *kept_state = itl_char_buf_alloc();
    size_t          kept       = 0;
    size_t          last_row   = first_row + row_count - 1;
    size_t          window_first =
        first_row == 1 && row_count > 1 && itl_full_screen_title_rows() > 0 ? 1
                                                                            : 0;
    size_t changed_count = 0, best_changed_count, best_shift = 0;
    bool   is_shift_up = true;
    size_t shift;

    itl_char_buf_append_bytes(out, b->data, clear_start);

    for (i = 0; i < row_count; ++i) {
      if (!itl_row_cache_matches(rows, ends, i, i)) {
        changed_count += 1;
      }
    }

    /* Shifting by N exposes at least N rows and costs one more for the
       scroll itself. Stop when that cost cannot beat the current best. */
    best_changed_count = changed_count;
    for (shift = 1;
         shift + 1 < best_changed_count && shift + window_first < row_count;
         ++shift)
    {
      size_t up_count = 0, down_count = 0;

      for (i = window_first; i < row_count; ++i) {
        if (!itl_row_cache_matches(rows, ends, i, i + shift)) {
          up_count += 1;
        }
        if (i < window_first + shift ||
            !itl_row_cache_matches(rows, ends, i, i - shift))
        {
          down_count += 1;
        }
      }
      for (i = 0; i < window_first; ++i) {
        if (!itl_row_cache_matches(rows, ends, i, i)) {
          up_count += 1;
          down_count += 1;
        }
      }

      if (up_count + 1 < best_changed_count) {
        best_changed_count = up_count + 1;
        best_shift         = shift;
        is_shift_up        = true;
      }
      if (down_count + 1 < best_changed_count) {
        best_changed_count = down_count + 1;
        best_shift         = shift;
        is_shift_up        = false;
      }
    }

    /* The scroll goes through index at the bottom margin and reverse index at
       the top margin, which every VT100 terminal follows. */
    if (best_shift > 0) {
      itl_char_buf_append_cstr(out, "\x1b[0m\x1b[");
      itl_char_buf_append_size_t(out, first_row + window_first);
      itl_char_buf_append_byte(out, ';');
      itl_char_buf_append_size_t(out, last_row);
      itl_char_buf_append_cstr(out, "r\x1b[");
      itl_char_buf_append_size_t(out, is_shift_up ? last_row
                                                  : first_row + window_first);
      itl_char_buf_append_cstr(out, ";1H");
      for (shift = 0; shift < best_shift; ++shift) {
        itl_char_buf_append_cstr(out, is_shift_up ? "\x1b"
                                                    "D"
                                                  : "\x1b"
                                                    "M");
      }
      itl_char_buf_append_cstr(out, "\x1b[r");
    }

    for (i = 0; i < row_count; ++i) {
      size_t start     = i == 0 ? 0 : ends[i - 1];
      size_t size      = ends[i] - start;
      size_t old_index = i;

      if (best_shift > 0 && i >= window_first) {
        old_index = is_shift_up                      ? i + best_shift
                    : i >= window_first + best_shift ? i - best_shift
                                                     : (size_t) -1;
      }
      if (itl_row_cache_matches(rows, ends, i, old_index)) {
        continue;
      }

      /* A row still holding its previous version keeps the cells up to its
         first change, and the rest of the row is cleared and drawn. */
      if (old_index < itl_g_row_cache_count) {
        size_t old_start =
            old_index == 0 ? 0 : itl_g_row_cache_ends[old_index - 1];
        size_t column;

        kept = itl_row_common_prefix(
            rows->data + start, size, itl_g_row_cache.data + old_start,
            itl_g_row_cache_ends[old_index] - old_start, tty_cols, &column);
        ITL_CHAR_BUF_CLEAR(kept_state);
        itl_sgr_state_fold(kept_state, rows->data + start, kept);
        itl_char_buf_append_cstr(out, "\x1b[");
        itl_char_buf_append_size_t(out, first_row + i);
        itl_char_buf_append_byte(out, ';');
        itl_char_buf_append_size_t(out, column + 1);
        itl_char_buf_append_cstr(out, "H\x1b[0m\x1b[K");
        itl_char_buf_append_bytes(out, kept_state->data, kept_state->size);
        itl_char_buf_append_bytes(out, rows->data + start + kept, size - kept);
        continue;
      }

      itl_char_buf_append_cstr(out, "\x1b[");
      itl_char_buf_append_size_t(out, first_row + i);
      itl_char_buf_append_cstr(out, ";1H\x1b[0m\x1b[2K");
      itl_char_buf_append_bytes(out, rows->data + start, size);
    }
    itl_char_buf_append_cstr(out, "\x1b[0m");
    itl_char_buf_append_bytes(out, state->data, state->size);
    itl_char_buf_append_cstr(out, "\x1b[");
    itl_char_buf_append_size_t(out, last_row);
    itl_char_buf_append_cstr(out, ";1H");

    ITL_CHAR_BUF_CLEAR(b);
    itl_char_buf_append_bytes(b, out->data, out->size);
    ITL_CHAR_BUF_FREE(out);
    ITL_CHAR_BUF_FREE(kept_state);
    is_applied = true;
  }

  ITL_CHAR_BUF_CLEAR(&itl_g_row_cache);
  itl_g_row_cache_count = 0;
  if (is_valid) {
    itl_char_buf_append_bytes(&itl_g_row_cache, rows->data, rows->size);
    memcpy(itl_g_row_cache_ends, ends, row_count * sizeof(ends[0]));
    itl_g_row_cache_count    = row_count;
    itl_g_row_cache_tty_rows = tty_rows;
    itl_g_row_cache_tty_cols = tty_cols;
  }

  ITL_CHAR_BUF_FREE(rows);
  ITL_CHAR_BUF_FREE(state);

  return is_applied;
}

ITL_DEF bool
itl_le_tty_refresh_frame(itl_le_t *le);

ITL_DEF size_t
itl_picker_max_rows(void)
{
  return ITL_PICKER_MAX_ROWS + (itl_g_picker_footer_query != NULL);
}

ITL_DEF size_t
itl_picker_footer_rows(size_t tty_rows)
{
  size_t input_rows = itl_full_screen_title_rows() + 1;

  return ITL_MIN(itl_picker_max_rows(),
                 tty_rows > input_rows ? tty_rows - input_rows : 0);
}

ITL_DEF void
itl_picker_move_to_cell(itl_char_buf_t *b, size_t row, size_t column)
{
  itl_char_buf_append_cstr(b, "\x1b[");
  itl_char_buf_append_size_t(b, row);
  itl_char_buf_append_byte(b, ';');
  itl_char_buf_append_size_t(b, column);
  itl_char_buf_append_byte(b, 'H');
}

/* The footer rows the composed hint wants on a terminal of cols columns: its
   header row and each body row as wrapped, within the footer limits. The
   status keeps the fewest rows. */
ITL_DEF size_t
itl_footer_rows_wanted(size_t cols)
{
  const char *body     = itl_g_hint_source + itl_g_hint_header_len;
  size_t      body_len = itl_g_hint_source_len - itl_g_hint_header_len;
  size_t      room     = cols > itl_g_hint_indent_width + 2
                             ? cols - 1 - itl_g_hint_indent_width
                             : 1;
  size_t      rows     = itl_g_hint_header_len > 0 ? 1 : 0;
  if (itl_g_minibuffer_paths != NULL) {
    return itl_picker_footer_rows(itl_g_tty_prev_rows);
  }

  if (itl_g_footer_shows_status) {
    return ITL_FOOTER_ROWS_MIN;
  }
  while (body_len > 0 && rows < ITL_FOOTER_ROWS_MAX) {
    const char *line_end = (const char *) memchr(body, '\n', body_len);
    size_t line_len = line_end != NULL ? (size_t) (line_end - body) : body_len;
    size_t width    = itl_visible_width(body, line_len);

    rows += width == 0 ? 1 : (width + room - 1) / room;
    if (line_end == NULL) {
      break;
    }
    body += line_len + 1;
    body_len -= line_len + 1;
  }

  return ITL_MIN(ITL_MAX(rows, ITL_FOOTER_ROWS_MIN), ITL_FOOTER_ROWS_MAX);
}

/* Draws one frame. The line holds still while it is drawn. A full-screen
   footer that wants another number of rows than it had draws the frame again
   with them. */
ITL_DEF bool
itl_le_tty_refresh(itl_le_t *le)
{
  bool is_drawn;

  itl_g_is_line_still           = true;
  is_drawn                      = itl_le_tty_refresh_frame(le);
  itl_g_is_line_still           = false;
  itl_g_is_frame_text_unchanged = false;

  if (is_drawn && itl_g_full_screen) {
    size_t wanted = itl_footer_rows_wanted(ITL_MAX(itl_g_tty_prev_cols, 1));

    if (wanted != itl_g_footer_rows) {
      itl_g_footer_rows             = wanted;
      itl_g_tty_should_refresh_text = true;
      itl_g_is_line_still           = true;
      is_drawn                      = itl_le_tty_refresh_frame(le);
      itl_g_is_line_still           = false;
      itl_g_is_frame_text_unchanged = false;
    }
  }

#if defined ITL_POSIX
  if (is_drawn && itl_g_mouse_context == ITL_MOUSE_CONTEXT_PROMPT &&
      !itl_g_hint_is_closed && itl_g_minibuffer_label == NULL &&
      itl_g_minibuffer_paths == NULL)
  {
    /* Committed geometry excludes the hints and counts from the top of the
       viewport. Rows above the last row of a multiline prompt have no input. */
    size_t first = ITL_MAX(itl_g_view_top_row, le->prompt_rows);
    size_t skip  = first - itl_g_view_top_row;
    size_t count = itl_g_le_prev_total_rows;
    ptrdiff_t offset =
        (ptrdiff_t) skip - (ptrdiff_t) (itl_g_le_prev_cursor_row - 1);
    itl_mouse_frame(offset, first, count > skip ? count - skip : 0, 0,
                    itl_g_tty_prev_cols, count - itl_g_le_prev_cursor_row +
                                             itl_g_hint_shown_rows);
  }
#endif

  return is_drawn;
}

/* NOTE: Hottest function in the library. */
ITL_DEF bool
itl_le_tty_refresh_frame(itl_le_t *le)
{
  size_t           i, tty_rows, tty_cols, cols, indent;
  size_t           col, row, move_up;
  itl_le_metrics_t m                = ITL_ZERO_INIT;
  bool             is_metrics_ready = false;
  bool             has_resize;
  /* Where the full clear of a text refresh starts, where its rows start, and
     where its hint rows start in b, for the redraw of the changed rows. */
  size_t row_clear_start = (size_t) -1, row_start = 0;
  size_t row_saved_hint_len = 0, row_saved_hint_rows = 0;
  /* A first render draws on a screen the stored rows do not describe. */
  bool was_first_render = itl_g_tty_first_render;

  /* A frame that starts without a text change shows the line of the last
     frame, whatever else it redraws. */
  bool did_text_change = itl_g_tty_should_refresh_text;

  itl_g_is_frame_text_unchanged = !did_text_change;

  if (did_text_change) {
    itl_g_row_index_is_current = false;
  }
#if defined ITL_POSIX
  sigset_t previous_signals;

  if (!itl_block_input_wake_signals(&previous_signals)) {
    return false;
  }
  has_resize             = itl_g_tty_changed_size != 0;
  itl_g_tty_changed_size = 0;
  if (!itl_restore_input_wake_signals(&previous_signals)) {
    if (has_resize) {
      itl_g_tty_changed_size = 1;
    }
    return false;
  }
#else
  has_resize             = itl_g_tty_changed_size != 0;
  itl_g_tty_changed_size = 0;
#endif
  /* A genuine resize reflowed the previous render, so the stored row counts are
     stale and the clear below cannot trust them. The first render has no
     previous block, so it is never treated as a resize. */
  bool is_resize = has_resize && !itl_g_tty_first_render;

  /* A resize that lands while an arrow key cleared the text-refresh flag must
     still reflow and repaint, so force the text path. Otherwise the cursor-only
     branch would swallow the resize, record the new size, and leave the stale
     row counts against a reflowed screen. */
  if (is_resize) {
    itl_mouse_forget_frame();
    itl_g_tty_should_refresh_text = true;
  }

  /* Write everything into a buffer, then dump it all at once */
  itl_char_buf_t *b;

  TL_ASSERT(le->line);
  TL_ASSERT(le->line->chars);
  TL_ASSERT(le->line->size >= le->line->length);
  TL_ASSERT(le->line->length <= itl_g_line_max);

  if (has_resize) {
    ITL_TRY(itl_tty_get_size(&tty_rows, &tty_cols), {
      /* Could not get terminal size? */
      tty_rows = 24;
      tty_cols = 80;
    });
  } else {
    tty_rows = itl_g_tty_prev_rows;
    tty_cols = itl_g_tty_prev_cols;
  }
  if (itl_g_full_screen && itl_g_minibuffer_paths != NULL) {
    itl_g_footer_rows = itl_picker_footer_rows(tty_rows);
  }

  cols   = ITL_MAX(tty_cols, 1);
  indent = ITL_LE_INDENT(le, cols);
  if (itl_g_minibuffer_paths != NULL) {
    if (itl_g_open_file_callback != NULL) {
      /* The file host browser owns the whole screen, so its rows span every
         column instead of following the buffer caret. */
      itl_g_picker_anchor = 0;
    } else {
      size_t row    = 0;
      size_t column = itl_le_prompt_indent(le, cols);

      itl_wrap_walk_range(le->line, 0, itl_g_picker_query_start, cols, indent,
                          &row, &column);
      itl_g_picker_anchor = column + 1 < cols ? column : 0;
    }
  }

  /* A block taller than the terminal shows a window of rows that keeps the
     caret in view, and every frame of it is a full redraw of that window. */
  bool was_view_active = itl_g_view_is_active;
  bool is_view_active  = false;
  /* A window frame where only the caret moved inside the same window keeps the
     rows on screen and redraws only the rows under it that changed. A
     selection, a search, a command line, or several carets color rows by the
     caret, so they always redraw the window. */
  bool is_window_caret_frame =
      !itl_g_tty_should_refresh_text && !is_resize && !itl_g_tty_first_render &&
      !itl_g_search_spans_active && !itl_g_multicursor_active &&
      !itl_g_emacs_selection_active && !itl_g_is_finding &&
      itl_g_minibuffer_label == NULL &&
      itl_g_edit_mode != TL_EDIT_MODE_VI_VISUAL;
  bool   should_draw_hint_only = false;
  size_t view_rows             = itl_le_view_rows(tty_rows);
  size_t view_top              = 0;
  size_t view_end              = (size_t) -1;
  if (itl_le_may_exceed_view(le, cols, indent, view_rows)) {
#if !defined NDEBUG
    itl_g_debug_metrics_scan_count += 1;
#endif
    m                = itl_le_compute_metrics(le, tty_cols);
    is_metrics_ready = true;
    /* The full-screen layout keeps a window even when the input fits, and
       empty rows fill it below the input. */
    if (m.total_rows > view_rows || itl_g_full_screen) {
      is_view_active = true;
      view_top = itl_g_view_top_row;
      if (m.cursor_row < view_top) {
        view_top = m.cursor_row;
      } else if (m.cursor_row >= view_top + view_rows) {
        view_top = m.cursor_row - view_rows + 1;
      }
      if (m.total_rows <= view_rows) {
        view_top = 0;
      } else if (view_top > m.total_rows - view_rows) {
        view_top = m.total_rows - view_rows;
      }
      /* The prompt is drawn only with the top of the block, so a window that
         would cut into it starts at the top or under the whole prompt,
         whichever keeps the caret in view. */
      if (view_top <= le->prompt_rows) {
        view_top = m.cursor_row < view_rows
                       ? 0
                       : ITL_MIN(le->prompt_rows + 1, m.cursor_row);
      }
      view_end = view_top + view_rows;
      if (!is_window_caret_frame || !was_view_active ||
          view_top != itl_g_view_top_row)
      {
        is_window_caret_frame         = false;
        itl_g_tty_should_refresh_text = true;
      }
    }
    /* The stored geometry of a window does not match a block that fits again,
       so leaving the window redraws everything. */
    if (was_view_active && !is_view_active) {
      itl_g_tty_should_refresh_text = true;
    }
  }
  itl_g_view_top_row   = view_top;
  itl_g_view_is_active = is_view_active;
  itl_g_highlight_visible_start =
      is_view_active ? itl_le_index_at_visual(le, tty_cols, view_top, 0) : 0;
  itl_g_highlight_visible_end =
      is_view_active ? itl_le_index_at_visual(le, tty_cols, view_end, 0)
                     : (size_t) -1;

  tl_highlight_span itl_spans[ITL_HIGHLIGHT_MAX_SPANS];
  size_t            span_count = 0;

  /* A caret move can change the hint and a caret-dependent highlight, so the
     cursor-only frame asks for them here. A hint or spans that differ from
     the ones on screen turn the frame into a text refresh, which redraws the
     line and the row. */
  bool is_hint_ready      = false;
  bool is_highlight_ready = false;
  bool should_follow_highlight =
      !itl_g_tty_should_refresh_text && itl_g_highlight_follows_cursor &&
      !itl_g_search_spans_active && itl_should_run_highlight();
  if (!itl_g_tty_should_refresh_text &&
      (itl_g_hint_callback != NULL || itl_g_full_screen ||
       should_follow_highlight))
  {
    bool was_serialized = itl_g_serialized_line_ready;

    itl_le_reuse_prev_render(le);

    bool   is_serialized = itl_le_serialize_line(le);
    size_t cursor_offset = itl_le_cursor_byte_offset(le);

    if (itl_g_hint_callback != NULL || itl_g_full_screen) {
      if (is_serialized) {
        itl_hint_compose(
            itl_g_serialized_line, cursor_offset, cols,
            itl_hint_row_budget(tty_rows, itl_g_le_prev_total_rows));
      } else {
        itl_hint_drop_next();
      }
      is_hint_ready = true;
    }

    if (should_follow_highlight && is_serialized) {
      span_count = itl_le_collect_highlight(itl_g_serialized_line, itl_spans,
                                            le->line->length, cursor_offset);
      is_highlight_ready = true;

      if (!itl_le_prev_spans_equal(itl_spans, span_count)) {
        itl_g_tty_should_refresh_text = true;
      }
    }
    if (is_hint_ready && !itl_hint_is_unchanged()) {
      if (is_view_active && is_window_caret_frame) {
        should_draw_hint_only = true;
      } else {
        itl_g_tty_should_refresh_text = true;
      }
    }
    /* A text refresh below takes the line serialized here, since nothing
       edits it in between. */
    if (!itl_g_tty_should_refresh_text) {
      itl_g_serialized_line_ready = was_serialized;
    }
  }

  if (is_metrics_ready) {
    /* The window check above already measured the block. */
  } else if (itl_g_tty_plain_append_pending && !is_resize &&
             !itl_g_tty_first_render && itl_g_le_prev_cursor_at_end &&
             itl_g_le_prev_cursor_col + itl_g_tty_plain_append_width < cols)
  {
    m.total_rows     = itl_g_le_prev_total_rows;
    m.cursor_row     = itl_g_le_prev_cursor_row - 1;
    m.cursor_col     = itl_g_le_prev_cursor_col + itl_g_tty_plain_append_width;
    is_metrics_ready = true;
  } else if (!itl_g_tty_should_refresh_text ||
             (!is_resize && !itl_g_tty_first_render &&
              itl_g_le_prev_cursor_at_end &&
              le->cursor_position == le->line->length))
  {
#if !defined NDEBUG
    itl_g_debug_metrics_scan_count += 1;
#endif
    m                = itl_le_compute_metrics(le, tty_cols);
    is_metrics_ready = true;
  }

  ITL_TRACELN("refresh: total %zu, crow %zu, ccol %zu, curp %zu\n",
              m.total_rows, m.cursor_row, m.cursor_col, le->cursor_position);

  /* The new frame's text and its highlight spans are computed once here and
     shared by the append fast path and the full redraw below, so the line is
     serialized and the host callback runs at most once per refresh. The host
     receives the line and fills colored codepoint spans, sorted by start and
     non-overlapping, so one left-to-right cursor opens and closes them. The
     escapes are emitted between codepoints, so they carry zero column width
     and the metrics pass that placed the cursor never sees them, the same
     zero-width handling the ghost text relies on. Out-of-bounds or empty spans
     are dropped here. */
  const char       *itl_cur_render  = NULL;
  bool              have_cur_render = false;
  tl_highlight_span itl_syntax_spans[ITL_HIGHLIGHT_MAX_SPANS];
  const char       *append_tail_sgr = NULL;
  if (itl_g_tty_should_refresh_text) {
    if (!did_text_change) {
      itl_le_reuse_prev_render(le);
    }
    have_cur_render             = itl_le_serialize_line(le);
    itl_cur_render              = itl_g_serialized_line;
    itl_g_serialized_line_ready = false;
    if (itl_g_menu_search_input ||
        (itl_g_minibuffer_paths != NULL && itl_g_picker_footer_query == NULL)) {
      size_t start = itl_g_minibuffer_paths != NULL ? itl_g_picker_color_start
                                                    : itl_g_menu_search_start;
      size_t end   = itl_g_minibuffer_paths != NULL ? itl_g_picker_color_end
                                                    : itl_g_menu_search_end;
      size_t syntax_count =
          !(itl_g_menu_search_input && start == 0 && end == le->line->length) &&
                  have_cur_render && itl_should_run_highlight()
              ? itl_le_collect_highlight(itl_cur_render, itl_syntax_spans,
                                         le->line->length,
                                         itl_le_cursor_byte_offset(le))
              : 0;
      tl_highlight_span input_span = itl_minibuffer_input_span(start, end);
      span_count                   = itl_merge_visual_spans(
          itl_syntax_spans, syntax_count, &input_span,
          itl_g_colors_enabled && start < end ? 1 : 0, le->line->length,
          itl_spans, ITL_HIGHLIGHT_MAX_SPANS);
    } else if (itl_g_search_spans_active &&
               (itl_g_edit_mode == TL_EDIT_MODE_VI_VISUAL ||
                itl_g_multicursor_active || itl_g_emacs_selection_active ||
                itl_g_minibuffer_row_start > 0 ||
                itl_g_minibuffer_label != NULL || itl_g_is_finding) &&
               have_cur_render && itl_should_run_highlight())
    {
      size_t syntax_count = itl_le_collect_highlight(
          itl_cur_render, itl_syntax_spans, le->line->length,
          itl_le_cursor_byte_offset(le));

      if (itl_g_minibuffer_row_start > 0) {
        size_t kept_count = 0;
        size_t i;

        for (i = 0; i < syntax_count; ++i) {
          if (itl_syntax_spans[i].start >= itl_g_minibuffer_row_start) {
            continue;
          }
          itl_syntax_spans[kept_count] = itl_syntax_spans[i];
          if (itl_syntax_spans[kept_count].end > itl_g_minibuffer_row_start) {
            itl_syntax_spans[kept_count].end = itl_g_minibuffer_row_start;
          }
          kept_count += 1;
        }
        syntax_count = kept_count;
      }

      span_count = itl_merge_visual_spans(
          itl_syntax_spans, syntax_count, itl_g_search_spans,
          itl_g_search_span_count, le->line->length, itl_spans,
          ITL_HIGHLIGHT_MAX_SPANS);
    } else if (itl_g_search_spans_active) {
      /* The reverse search prebuilt its spans for the whole block, so the host
         callback is skipped and those spans are validated and drawn. */
      span_count =
          itl_spans_keep_valid(itl_g_search_spans, itl_g_search_span_count,
                               itl_spans, le->line->length);
    } else if (have_cur_render && !is_highlight_ready &&
               itl_should_run_highlight())
    {
      span_count =
          itl_le_collect_highlight(itl_cur_render, itl_spans, le->line->length,
                                   itl_le_cursor_byte_offset(le));
    }
  }

  if (itl_g_tty_should_refresh_text && !is_hint_ready) {
    if (have_cur_render) {
      itl_hint_compose(itl_cur_render, itl_le_cursor_byte_offset(le), cols,
                       itl_hint_row_budget(tty_rows, itl_g_le_prev_total_rows));
    } else {
      itl_hint_drop_next();
    }
  }

  bool spans_are_append_compatible = itl_le_prev_spans_append_compatible(
      itl_spans, span_count, le->line->length, &append_tail_sgr);
  if (is_metrics_ready && itl_g_tty_should_refresh_text && !is_resize &&
      !itl_g_tty_first_render && have_cur_render && !itl_g_full_screen &&
      m.total_rows == itl_g_le_prev_total_rows &&
      m.cursor_row + 1 == itl_g_le_prev_cursor_row &&
      le->cursor_position == le->line->length && itl_g_le_prev_cursor_at_end &&
      spans_are_append_compatible)
  {
    /* A successful itl_string_to_cstr wrote exactly the line's byte size, so
       the length is read off the line rather than recounted with strlen. */
    size_t cur_len = le->line->size;
    if (cur_len > itl_g_le_prev_render_len &&
        (itl_g_le_prev_render_len == 0 ||
         memcmp(itl_cur_render, itl_g_le_prev_render,
                itl_g_le_prev_render_len) == 0))
    {
      itl_char_buf_t *fb = &itl_g_char_buffer;
      size_t          tail_index;
      if (append_tail_sgr != NULL) {
        itl_char_buf_append_cstr(fb, append_tail_sgr);
      }
      for (tail_index = itl_g_le_prev_length; tail_index < le->line->length;
           ++tail_index)
      {
        itl_char_buf_append_line_char(fb, le->line->chars[tail_index]);
      }
      if (append_tail_sgr != NULL) {
        itl_char_buf_append_cstr(fb, ITL_HIGHLIGHT_RESET);
      }
      ITL_TTY_CLEAR_TO_END(fb);
      bool was_ghost_drawn =
          itl_le_tty_draw_ghost(fb, true, m.cursor_col, cols);
      bool should_restore_column = was_ghost_drawn;
      /* The clear above took a right prompt on the caret's row with it, so it
         is drawn again while the row still leaves room for it. */
      if (m.cursor_row == le->prompt_rows) {
        size_t row_end_col =
            m.cursor_col + (was_ghost_drawn ? itl_g_ghost_width : 0);
        size_t right_prompt_col =
            itl_right_prompt_column(le, row_end_col, cols);

        if (right_prompt_col > 0) {
          ITL_TTY_AUTOWRAP_OFF(fb);
          itl_le_tty_draw_right_prompt(fb, right_prompt_col);
          ITL_TTY_AUTOWRAP_ON(fb);
          should_restore_column = true;
        }
        itl_g_le_prev_right_prompt_is_shown = right_prompt_col > 0;
      }
      if (should_restore_column) {
        ITL_TTY_MOVE_TO_COLUMN(fb, m.cursor_col + 1);
      }
      if (!itl_hint_is_unchanged()) {
        ITL_TTY_HIDE_CURSOR(fb);
        itl_le_tty_draw_hint(fb, itl_hint_row_budget(tty_rows, m.total_rows));
        ITL_TTY_MOVE_TO_COLUMN(fb, m.cursor_col + 1);
        ITL_TTY_SHOW_CURSOR(fb);
      }
      itl_le_commit_geometry(m, true);
      itl_le_commit_render(itl_cur_render, cur_len, le->line->length, itl_spans,
                           span_count);
#if !defined NDEBUG
      itl_g_debug_append_refresh_count += 1;
#endif
      itl_g_tty_plain_append_pending = false;
      ITL_CHAR_BUF_DUMP(fb);
      ITL_CHAR_BUF_CLEAR(fb);
      itl_g_row_cache_flush_count = itl_g_flush_count;
      return true;
    }
  }

  b = &itl_g_char_buffer;
#if !defined NDEBUG
  if (itl_g_tty_should_refresh_text) {
    itl_g_debug_full_refresh_count += 1;
  }
#endif
  itl_vi_sync_cursor_shape(b);
  if (!itl_g_tty_should_refresh_text && !should_draw_hint_only &&
      !itl_g_tty_first_render && itl_g_picker_footer_query == NULL &&
      itl_g_minibuffer_label == NULL &&
      itl_g_row_cache_flush_count == itl_g_flush_count)
  {
    size_t cursor_row = m.cursor_row - (is_view_active ? view_top : 0);
    size_t prev_row   = itl_g_le_prev_cursor_row - 1;

    if (cursor_row < prev_row) ITL_TTY_MOVE_UP(b, prev_row - cursor_row);
    if (cursor_row > prev_row) ITL_TTY_MOVE_DOWN(b, cursor_row - prev_row);
    if (m.cursor_col != itl_g_le_prev_cursor_col)
      ITL_TTY_MOVE_TO_COLUMN(b, m.cursor_col + 1);
    if (is_view_active) {
      m.total_rows = view_rows;
      m.cursor_row = cursor_row;
    }
    itl_le_commit_geometry(m, le->cursor_position == le->line->length);
    itl_g_tty_plain_append_pending = false;
    ITL_CHAR_BUF_DUMP(b);
    ITL_CHAR_BUF_CLEAR(b);
    itl_g_row_cache_flush_count = itl_g_flush_count;
    return true;
  }
  ITL_TTY_HIDE_CURSOR(b);
  ITL_TTY_AUTOWRAP_OFF(b);

  if (itl_g_tty_should_refresh_text) {
    if (is_resize && (was_view_active || is_view_active)) {
      /* A window fills the screen, so a resize starts over from the top-left
         corner of a cleared screen. */
      itl_char_buf_append_cstr(b, "\x1b[H\x1b[2J");
    } else if (is_resize) {
      /* The terminal reflowed the previous render and the stored row counts are
         stale. The cursor sits on the caret's reflowed row. Step up by the
         reflowed rows above it to reach the block top, then clear everything
         below. Nothing under the block survives a resize, and an open menu
         draws its own rows again once the block is back. */
      size_t rows_above =
          itl_le_reflow_rows_above_caret(le, itl_g_tty_prev_cols, tty_cols);
      if (rows_above > 0) {
        ITL_TTY_MOVE_UP(b, rows_above);
      }
      ITL_TTY_MOVE_TO_COLUMN(b, 1);
      ITL_TTY_CLEAR_BELOW(b);
    } else {
      row_clear_start     = b->size;
      row_saved_hint_len  = itl_g_hint_shown_len;
      row_saved_hint_rows = itl_g_hint_shown_rows;
      /* Park at the top-left of the previous render. */
      itl_le_tty_move_to_block_top(b);

      /* Clear every row the previous render occupied, and the hint rows under
         it, leaving rows we do not own untouched. */
      size_t clear_rows = itl_g_le_prev_total_rows + itl_g_hint_shown_rows;
      for (i = 0; i < clear_rows; ++i) {
        ITL_TTY_CLEAR_WHOLE_LINE(b);
        if (i + 1 < clear_rows) {
          ITL_TTY_MOVE_DOWN(b, 1);
        }
      }
      if (clear_rows > 1) {
        ITL_TTY_MOVE_UP(b, clear_rows - 1);
      }
      ITL_TTY_MOVE_TO_COLUMN(b, 1);
      row_start = b->size;
    }
    itl_hint_forget_shown();

    if (itl_full_screen_title_rows() > 0) {
      itl_le_tty_draw_title(b, tty_cols);
    }

    if (le->prompt != NULL && view_top == 0) {
      /* A prompt at or past the terminal width renders as the ellipsis
         marker and its tail, the same cut the indent math uses, so the
         render and the cursor accounting agree. */
      size_t prompt_cut = itl_prompt_render_cut(
          le->prompt, le->prompt_width, tty_cols, &col);
      if (prompt_cut == 0) {
        itl_char_buf_append_cstr(b, le->prompt);
      } else {
        const char *last_break = strrchr(le->prompt, '\n');
        if (last_break != NULL)
          itl_char_buf_append_bytes(b, le->prompt,
                                    (size_t) (last_break + 1 - le->prompt));
        if (col > 0) {
          itl_char_buf_append_cstr(b, ITL_PROMPT_ELLIPSIS);
          itl_char_buf_append_cstr(b, le->prompt + prompt_cut);
        }
      }
    } else {
      col = itl_le_prompt_indent(le, cols);
    }

    /* Emit the buffer, reproducing the metrics column accounting so our own
       line breaks stay in sync with the terminal. Continuation rows are padded
       by the continuation indent. The span cursor closes a span
       that ends at this codepoint, then opens the one that starts here. */
    size_t      next_span    = 0;
    bool        in_span      = false;
    size_t      open_end     = 0;
    const char *open_sgr     = NULL;
    bool        suppress_pad = itl_g_edit_mode == TL_EDIT_MODE_VI_VISUAL;
    /* Where the first input row ends. A row that wrapped fills the width. */
    size_t first_row_end_col = cols;
    row                      = le->prompt_rows;
    /* The flash repaints the whole line in one tone. It opens that SGR once and
       the loop below skips the per-span color. */
    if (itl_g_tty_flash_active) {
      itl_char_buf_append_cstr(b, itl_flash_sgr_on());
    }
    /* The full-screen layout shades the blanks that end each line, from
       trailing_start to the end of the line. */
    size_t trailing_start = (size_t) -1;
    /* The end of the line that trailing_start belongs to. A window that starts
       inside a wrapped line computes it from its first drawn character. */
    size_t trailing_line_end = 0;
    /* The empty lines that start at or after extra_line_start follow the last
       text of the buffer, and the full-screen layout shades their first
       cell. */
    size_t extra_line_start = (size_t) -1;

    if (itl_g_full_screen) {
      extra_line_start = le->line->length;
      while (extra_line_start > 0 &&
             (ITL_LE_IS_BLANK(le->line->chars[extra_line_start - 1]) ||
              ITL_LE_IS_NEWLINE(le->line->chars[extra_line_start - 1])))
      {
        extra_line_start -= 1;
      }
      extra_line_start += 1;
    }

    /* A window starts at the line that reaches its top row, and the lines
       above it are passed without a walk by character. A span that covers
       that line start stays open. */
    i = 0;
    if (is_view_active && is_metrics_ready) {
      i = itl_le_skip_lines_above(le, cols, indent, view_top, &row, &col);
      while (next_span < span_count && itl_spans[next_span].end <= i) {
        next_span++;
      }
      if (i > 0 && !itl_g_tty_flash_active && next_span < span_count &&
          itl_spans[next_span].start < i)
      {
        in_span  = true;
        open_end = itl_spans[next_span].end;
        open_sgr = itl_spans[next_span].sgr;
        next_span++;
      }
      if (i > 0 && row == view_top) {
        itl_char_buf_append_spaces(b, indent);
        if (in_span) {
          itl_char_buf_append_cstr(b, open_sgr);
        }
      }
    }

    for (; i < le->line->length; ++i) {
      itl_utf8_t      ch = le->line->chars[i];
      itl_char_buf_t *out =
          row >= view_top && row < view_end ? b : &itl_g_view_discard;

      /* A row outside the window draws nothing. Once the metrics are known,
         the rows below the window are not walked at all, and a row above it
         only advances the spans and the position. A character that wraps
         early onto the top row of the window is drawn there. */
      if (out != b && is_metrics_ready &&
          !(row + 1 == view_top && !ITL_LE_IS_NEWLINE(ch) &&
            itl_wrap_is_early_break(
                col, itl_line_char_width(le->line->chars, i), cols)))
      {
        if (row >= view_end) {
          break;
        }

        if (!itl_g_tty_flash_active) {
          if (in_span && i == open_end) {
            in_span = false;
          }
          if (!in_span && next_span < span_count &&
              i == itl_spans[next_span].start)
          {
            in_span  = true;
            open_end = itl_spans[next_span].end;
            open_sgr = itl_spans[next_span].sgr;
            next_span++;
          }
        }

        if (ITL_LE_IS_NEWLINE(ch)) {
          if (in_span && i + 1 == open_end) {
            in_span = false;
          }
          if (row == le->prompt_rows) {
            first_row_end_col = col;
          }
          col = itl_le_tty_view_break(b, in_span, suppress_pad, open_sgr,
                                      indent, &row, view_top, view_end);
          continue;
        }

        {
          size_t char_width = itl_line_char_width(le->line->chars, i);

          if (itl_wrap_is_early_break(col, char_width, cols)) {
            col = itl_le_tty_view_break(b, in_span, suppress_pad, open_sgr,
                                        indent, &row, view_top, view_end);
          }
          col += char_width;
          if (itl_wrap_is_break_after(col, cols)) {
            col = itl_le_tty_view_break(b, in_span, suppress_pad, open_sgr,
                                        indent, &row, view_top, view_end);
          }
        }
        continue;
      }

      if (out != b) {
        ITL_CHAR_BUF_CLEAR(out);
      }
      if (itl_g_full_screen &&
          (i == 0 || ITL_LE_IS_NEWLINE(le->line->chars[i - 1]) ||
           i > trailing_line_end))
      {
        trailing_line_end = itl_le_line_end_of(le, i);
        trailing_start    = trailing_line_end;
        while (trailing_start > i &&
               ITL_LE_IS_BLANK(le->line->chars[trailing_start - 1]))
        {
          trailing_start -= 1;
        }
      }

      if (!is_metrics_ready && i == le->cursor_position) {
        m.cursor_row = row;
        m.cursor_col = col;
      }

      if (!itl_g_tty_flash_active) {
        if (in_span && i == open_end) {
          itl_char_buf_append_cstr(out, ITL_HIGHLIGHT_RESET);
          in_span = false;
        }
        if (!in_span && next_span < span_count &&
            i == itl_spans[next_span].start)
        {
          itl_char_buf_append_cstr(out, itl_spans[next_span].sgr);
          in_span  = true;
          open_end = itl_spans[next_span].end;
          open_sgr = itl_spans[next_span].sgr;
          next_span++;
        }
      }

      if (ITL_LE_IS_NEWLINE(ch)) {
        /* A block selection over an empty line carries a one-cell span on this
           newline, which has no character of its own to reverse. A reversed
           space is drawn in its place so the selected cell and the mock cursor
           still show, then the span is closed since it ends at this cell. */
        if (in_span && i + 1 == open_end) {
          itl_char_buf_append_byte(out, ' ');
          itl_char_buf_append_cstr(out, ITL_HIGHLIGHT_RESET);
          in_span = false;
        } else if (i >= extra_line_start &&
                   ITL_LE_IS_NEWLINE(le->line->chars[i - 1]))
        {
          itl_char_buf_append_shaded_cell(out);
        }

        if (row == le->prompt_rows) {
          first_row_end_col = col;
        }
        col = itl_le_tty_view_break(b, in_span, suppress_pad, open_sgr, indent,
                                    &row, view_top, view_end);

        continue;
      }

      {
        size_t char_width = itl_line_char_width(le->line->chars, i);

        if (itl_wrap_is_early_break(col, char_width, cols)) {
          col = itl_le_tty_view_break(b, in_span, suppress_pad, open_sgr,
                                      indent, &row, view_top, view_end);
          out = row >= view_top && row < view_end ? b : &itl_g_view_discard;
        }

        if (i >= trailing_start && ch.size == 1 && ch.bytes[0] == ' ') {
          itl_char_buf_append_cstr(out,
                                   itl_color_sequence(ITL_SHADED_BLANK_SGR));
          itl_char_buf_append_byte(out, ' ');
          itl_char_buf_append_cstr(
              out, itl_color_sequence(ITL_DEFAULT_BACKGROUND_SGR));
        } else {
          itl_char_buf_append_line_char(out, ch);
        }
        col += char_width;

        if (itl_wrap_is_break_after(col, cols)) {
          col = itl_le_tty_view_break(b, in_span, suppress_pad, open_sgr,
                                      indent, &row, view_top, view_end);
        }
      }
    }
    ITL_CHAR_BUF_CLEAR(&itl_g_view_discard);

    if (!is_metrics_ready) {
      if (le->cursor_position == le->line->length) {
        m.cursor_row = row;
        m.cursor_col = col;
      }

      m.total_rows     = row + 1;
      is_metrics_ready = true;
    }

    /* A caret past the last character has no cell of its own, so while the
       command line holds the real cursor a reversed space marks it. */
    if (itl_g_minibuffer_label != NULL && itl_g_colors_enabled &&
        le->cursor_position == le->line->length && row >= view_top &&
        row < view_end && col < cols)
    {
      itl_char_buf_append_cstr(b, ITL_VI_SGR_SELECT);
      itl_char_buf_append_byte(b, ' ');
      itl_char_buf_append_cstr(b, ITL_HIGHLIGHT_RESET);
      in_span = false;
    }

    /* A span that runs to the end of the line never hit its close in the loop,
       so its reset is emitted here. */
    if (in_span || is_view_active) {
      itl_char_buf_append_cstr(b, ITL_HIGHLIGHT_RESET);
    }
    /* Close the flash SGR so the trailing clear and the ghost draw run normal.
     */
    if (itl_g_tty_flash_active) {
      itl_char_buf_append_cstr(b, itl_flash_sgr_off());
    }
    ITL_TTY_CLEAR_TO_END(b);
    /* The last line has no newline of its own, so its cell is shaded after
       the clear. */
    if (le->line->length >= extra_line_start &&
        ITL_LE_IS_NEWLINE(le->line->chars[le->line->length - 1]) &&
        row >= view_top && row < view_end)
    {
      itl_char_buf_append_shaded_cell(b);
    }
    bool picker_ghost =
        itl_g_minibuffer_paths != NULL && itl_g_picker_footer_query == NULL &&
        row < view_end &&
        itl_le_tty_draw_ghost(b, le->cursor_position == le->line->length, col,
                              cols);

    /* A window shorter than its rows is filled with empty ones, so the rows
       under it stay where the layout puts them. */
    if (is_view_active) {
      size_t last_row     = row < view_end ? row : view_end - 1;
      size_t drawn_rows   = last_row - view_top + 1;
      size_t padding_rows = drawn_rows < view_rows ? view_rows - drawn_rows : 0;

      for (i = 0; i < padding_rows; ++i) {
        itl_char_buf_append_cstr(b, ITL_LF);
        ITL_TTY_CLEAR_TO_END(b);
      }
    }

    /* A window counts only its own rows, and the caret row is taken from its
       top. Other ghosts and the right prompt are left out of a window. */
    size_t screen_rows = is_view_active ? view_rows : m.total_rows;
    bool   was_ghost_drawn =
        picker_ghost ||
        (itl_g_minibuffer_paths == NULL && !is_view_active &&
         itl_le_tty_draw_ghost(b, le->cursor_position == le->line->length, col,
                               cols));
    /* The rows are complete here. When only the changed ones are redrawn, the
       hint rows on screen stay, and each is drawn again only when it
       changed. */
    if (!itl_g_full_screen || is_resize || was_first_render) {
      itl_g_row_cache_count = 0;
    }
    if (itl_g_full_screen && !is_resize && row_clear_start != (size_t) -1 &&
        itl_le_tty_redraw_changed_rows(b, row_clear_start, row_start, tty_rows,
                                       tty_cols))
    {
      itl_g_hint_shown_len  = row_saved_hint_len;
      itl_g_hint_shown_rows = row_saved_hint_rows;
    }
    itl_le_tty_draw_hint(b, itl_hint_row_budget(tty_rows, screen_rows));

    if (row == le->prompt_rows) {
      first_row_end_col = col + (was_ghost_drawn ? itl_g_ghost_width : 0);
    }
    size_t right_prompt_col =
        is_view_active ? 0
                       : itl_right_prompt_column(le, first_row_end_col, cols);
    itl_g_le_prev_right_prompt_is_shown = right_prompt_col > 0;

    if (right_prompt_col > 0) {
      /* The right prompt goes on the first input row, and the caret steps down
         from there to its own row. */
      if (m.total_rows - 1 > le->prompt_rows) {
        ITL_TTY_MOVE_UP(b, m.total_rows - 1 - le->prompt_rows);
      }
      itl_le_tty_draw_right_prompt(b, right_prompt_col);
      if (m.cursor_row > le->prompt_rows) {
        ITL_TTY_MOVE_DOWN(b, m.cursor_row - le->prompt_rows);
      }
    } else {
      /* Move from the end of the rendered text up to the cursor's row. */
      move_up = (screen_rows - 1) - (m.cursor_row - view_top);
      if (move_up > 0) {
        ITL_TTY_MOVE_UP(b, move_up);
      }
    }
  } else {
    /* Only the caret moved, so step from the previously stored caret row. A
       window stores rows from its top. */
    size_t prev_row   = itl_g_le_prev_cursor_row - 1;
    size_t cursor_row = m.cursor_row - (is_view_active ? view_top : 0);

    if (should_draw_hint_only) {
      /* The rows under a window start after its last row. */
      if (view_rows - 1 > prev_row) {
        ITL_TTY_MOVE_DOWN(b, view_rows - 1 - prev_row);
      } else if (view_rows - 1 < prev_row) {
        ITL_TTY_MOVE_UP(b, prev_row - (view_rows - 1));
      }
      itl_le_tty_draw_hint(b, itl_hint_row_budget(tty_rows, view_rows));
      prev_row = view_rows - 1;
    }
    if (cursor_row < prev_row) {
      ITL_TTY_MOVE_UP(b, prev_row - cursor_row);
    } else if (cursor_row > prev_row) {
      ITL_TTY_MOVE_DOWN(b, cursor_row - prev_row);
    }
  }

  if (itl_g_picker_footer_query != NULL && itl_g_picker_footer_row != 0) {
    itl_picker_move_to_cell(b, itl_full_screen_title_rows() + view_rows +
                                   itl_g_picker_footer_row,
                            itl_g_picker_footer_column + 1);
  } else {
    ITL_TTY_MOVE_TO_COLUMN(b, m.cursor_col + 1);
  }

  if (is_view_active) {
    m.total_rows = view_rows;
    m.cursor_row -= view_top;
  }
  itl_le_commit_geometry(m, le->cursor_position == le->line->length);

  /* A cursor-only refresh leaves the line untouched and keeps the stored
     render. A failed conversion forces a full redraw next time. */
  if (itl_g_tty_should_refresh_text) {
    if (have_cur_render) {
      /* A successful itl_string_to_cstr wrote exactly the line's byte size, so
         the length is read off the line rather than recounted with strlen. */
      itl_le_commit_render(itl_cur_render, le->line->size, le->line->length,
                           itl_spans, span_count);
    } else {
      itl_le_commit_render(itl_cur_render, 0, 0, itl_spans, span_count);
    }
  }

  itl_g_tty_prev_rows            = tty_rows;
  itl_g_tty_prev_cols            = tty_cols;
  itl_g_tty_first_render         = false;
  itl_g_tty_plain_append_pending = false;

  if (!itl_g_full_screen) {
    itl_g_row_cache_count = 0;
  }

  ITL_TTY_AUTOWRAP_ON(b);
  ITL_TTY_SHOW_CURSOR(b);

  ITL_CHAR_BUF_DUMP(b);
  ITL_CHAR_BUF_CLEAR(b);
  itl_g_row_cache_flush_count = itl_g_flush_count;

  return true;
}

ITL_DEF ITL_THREAD_LOCAL itl_le_t itl_g_le = ITL_ZERO_INIT;

#if defined ITL_POSIX
ITL_DEF ITL_THREAD_LOCAL struct sigaction itl_g_prev_sigwinch = ITL_ZERO_INIT;
ITL_DEF ITL_THREAD_LOCAL bool             itl_g_has_sigwinch_handler = false;

ITL_DEF void
itl_handle_sigwinch(int signal_number)
{
  if (signal_number != SIGWINCH) {
    return;
  }
  /* Only set the flag here. The main loop does the redraw in normal context. */
  itl_g_tty_changed_size = 1;
}

ITL_DEF bool
itl_install_sigwinch_handler(void)
{
  struct sigaction action = ITL_ZERO_INIT;

  action.sa_handler = itl_handle_sigwinch;
  if (sigemptyset(&action.sa_mask) != 0 ||
      sigaction(SIGWINCH, &action, &itl_g_prev_sigwinch) != 0)
  {
    return false;
  }

  itl_g_has_sigwinch_handler = true;
  return true;
}

ITL_DEF bool
itl_restore_sigwinch_handler(void)
{
  if (!itl_g_has_sigwinch_handler) {
    return true;
  }
  if (sigaction(SIGWINCH, &itl_g_prev_sigwinch, NULL) != 0) {
    return false;
  }

  itl_g_has_sigwinch_handler = false;
  return true;
}
#endif

ITL_DEF ITL_THREAD_LOCAL int itl_g_last_control = TL_KEY_UNKN;

TL_DEF int
tl_last_control_sequence(void)
{
  return itl_g_last_control;
}

/* The host completion callback, or NULL when completion is disabled. Only the
   interactive host registers one. */
ITL_DEF ITL_THREAD_LOCAL tl_complete_fn itl_g_complete_callback = NULL;
ITL_DEF ITL_THREAD_LOCAL void (*itl_g_close_path_search)(void)  = NULL;
ITL_DEF ITL_THREAD_LOCAL bool (*itl_g_directory_identity)(
    const char *word, char *out, size_t capacity) = NULL;
ITL_DEF ITL_THREAD_LOCAL bool (*itl_g_same_directory_identity)(
    const char *first, const char *second) = NULL;

TL_DEF void
tl_set_complete_callback(tl_complete_fn callback)
{
  itl_g_complete_callback = callback;
}

/* The host history selector callback, or NULL when ctrl-R stays inside the
   editor. Only a host that drives a program of its own registers one. */
ITL_DEF ITL_THREAD_LOCAL tl_history_select_fn itl_g_history_select_callback =
    NULL;

TL_DEF void
tl_set_history_select_callback(tl_history_select_fn callback)
{
  itl_g_history_select_callback = callback;
}

ITL_DEF ITL_THREAD_LOCAL tl_path_complete_fn itl_g_path_complete_callback =
    NULL;
TL_DEF void
tl_set_open_file_callback(tl_open_file_fn callback)
{
  itl_g_open_file_callback = callback;
}

TL_DEF void
tl_set_path_complete_callback(tl_path_complete_fn callback)
{
  itl_g_path_complete_callback = callback;
}

ITL_DEF ITL_THREAD_LOCAL tl_edit_fn itl_g_edit_callback = NULL;

TL_DEF void
tl_set_edit_callback(tl_edit_fn callback)
{
  itl_g_edit_callback = callback;
}

TL_DEF void
tl_set_option_callback(tl_option_fn callback)
{
  itl_g_option_callback = callback;
}

TL_DEF void
tl_set_format_callback(tl_format_fn callback)
{
  itl_g_format_callback = callback;
}

TL_DEF void
tl_set_save_callback(tl_save_fn callback)
{
  itl_g_save_callback = callback;
}

TL_DEF void
tl_set_saved_text(const char *text)
{
  itl_g_saved_text = text;
  itl_g_saved_text_serial += 1;
}

/* Write a mouse mode sequence at once. */
ITL_DEF void
itl_tty_write_mouse_mode(bool is_enabled)
{
  itl_char_buf_t *b = &itl_g_char_buffer;

  itl_char_buf_append_cstr(b, is_enabled ? ITL_MOUSE_ON : ITL_MOUSE_OFF);
  ITL_CHAR_BUF_DUMP(b);
  ITL_CHAR_BUF_CLEAR(b);
}

TL_DEF void
tl_set_full_screen(int enabled)
{
  bool is_enabled = enabled != 0;

  if (is_enabled != itl_g_full_screen) {
    itl_set_mouse_context(ITL_MOUSE_CONTEXT_OFF);
    itl_tty_write_mouse_mode(is_enabled);
  }
  itl_g_full_screen         = is_enabled;
  if (!is_enabled) itl_set_mouse_context(ITL_MOUSE_CONTEXT_PROMPT);
  itl_g_footer_rows         = ITL_FOOTER_ROWS_MIN;
  itl_g_footer_shows_status = true;
}

TL_DEF void
tl_set_line_max(size_t byte_count)
{
  itl_g_line_max =
      byte_count > ITL_STRING_MAX_LEN ? byte_count : ITL_STRING_MAX_LEN;
}

TL_DEF void
tl_set_title(const char *title)
{
  itl_g_title = title;
}

TL_DEF void
tl_set_status(const char *status)
{
  itl_g_status = status;
}

TL_DEF void
tl_set_history_search_snapshot_callback(tl_history_search_snapshot_fn callback)
{
  itl_g_history_search_snapshot_callback = callback;
}

/* Whether the dimmed ghost suggestion is offered at all. A host that wants no
   inline hint, such as one started with a no-completion flag, turns it off so
   neither the completion nor the history source fills it. */
ITL_DEF ITL_THREAD_LOCAL int itl_g_ghost_enabled = 1;

TL_DEF void
tl_set_ghost_enabled(int enabled)
{
  /* A dumb terminal cannot render the dimmed ghost suggestion, so the ghost
     stays off there whatever the host requests. */
  itl_g_ghost_enabled = enabled && itl_term_supports_decorations();
}

TL_DEF void
tl_set_history_prefix_search(int enabled)
{
  itl_g_history_prefix_search_enabled = enabled;
}

/* Whether a typed opener inserts its closer, and how many closers the editor
   inserted that still sit right after the caret. A typed character lands
   before them and a backspace erases before them, so both keep the count.
   Any other key forgets it. */
ITL_DEF ITL_THREAD_LOCAL bool            itl_g_auto_pair_enabled  = false;
ITL_DEF ITL_THREAD_LOCAL size_t          itl_g_auto_pair_count    = 0;
ITL_DEF ITL_THREAD_LOCAL tl_pair_role_fn itl_g_pair_role_callback = NULL;

TL_DEF void
tl_set_auto_pair(int enabled)
{
  itl_g_auto_pair_enabled = enabled != 0;
  itl_g_auto_pair_count   = 0;
}

TL_DEF void
tl_set_pair_role_callback(tl_pair_role_fn callback)
{
  itl_g_pair_role_callback = callback;
}

/* What the typed byte does at the caret, or the given fallback when no host
   callback answers. */
ITL_DEF int
itl_le_pair_role(const itl_le_t *le, uint8_t byte, int fallback)
{
  if (itl_g_pair_role_callback == NULL) {
    return fallback;
  }

  itl_line_buffer_reserve(&itl_g_serialized_line,
                          &itl_g_serialized_line_capacity, le->line->size);
  if (itl_string_to_cstr(le->line, itl_g_serialized_line,
                         itl_g_serialized_line_capacity) != TL_SUCCESS)
  {
    return fallback;
  }

  itl_g_serialized_line_ready = false;
  return itl_g_pair_role_callback(itl_g_serialized_line,
                                  itl_le_cursor_byte_offset(le), byte);
}

/* The closer an opener pairs with, or zero for any other byte. */
ITL_DEF uint8_t
itl_auto_pair_closer(uint8_t opener)
{
  switch (opener) {
  case '(':  return ')';
  case '[':  return ']';
  case '{':  return '}';
  case '"':  return '"';
  case '\'': return '\'';
  default:   return 0;
  }
}

/* The byte of a single-byte character at position, or zero past the line
   end and for a multibyte character. */
ITL_DEF uint8_t
itl_le_ascii_at(const itl_le_t *le, size_t position)
{
  if (position >= le->line->length || le->line->chars[position].size != 1) {
    return 0;
  }
  return le->line->chars[position].bytes[0];
}

/* An opener is paired only before the line end, a blank, a closing bracket, a
   quote, or a closer the editor inserted, and never after a backslash. So an
   opener typed inside a pair the editor made, such as $( inside a closed
   double quote, pairs too. A quote after a word character, or next to the same
   quote, more likely closes a string or sits inside a word, so it stays single
   there. */
ITL_DEF bool
itl_le_auto_pair_fits(const itl_le_t *le, uint8_t opener)
{
  size_t  caret            = le->cursor_position;
  uint8_t next             = itl_le_ascii_at(le, caret);
  uint8_t previous         = caret > 0 ? itl_le_ascii_at(le, caret - 1) : ' ';
  bool    is_previous_wide = caret > 0 && le->line->chars[caret - 1].size != 1;

  if (caret < le->line->length && itl_g_auto_pair_count == 0 && next != ' ' &&
      next != '\t' && next != '\n' && next != ')' && next != ']' &&
      next != '}' && next != '"' && next != '\'')
  {
    return false;
  }
  if (previous == '\\') {
    return false;
  }
  if (opener == '"' || opener == '\'') {
    return !is_previous_wide && !isalnum(previous) && previous != opener &&
           next != opener;
  }
  return true;
}

/* Steps over an inserted closer or inserts an opener with its closer, and
   returns whether the typed byte was handled. */
ITL_DEF bool
itl_le_auto_pair_type(itl_le_t *le, uint8_t byte)
{
  uint8_t closer;

  if (!itl_g_auto_pair_enabled || itl_g_vi_block_insert_active) {
    return false;
  }

  if (itl_g_auto_pair_count > 0 &&
      itl_le_ascii_at(le, le->cursor_position) == byte &&
      (byte == ')' || byte == ']' || byte == '}' || byte == '"' ||
       byte == '\'') &&
      itl_le_pair_role(le, byte, TL_PAIR_CLOSES) == TL_PAIR_CLOSES)
  {
    itl_le_move_right(le, 1);
    itl_g_auto_pair_count -= 1;
    return true;
  }

  closer = itl_auto_pair_closer(byte);
  if (closer == 0 || !itl_le_auto_pair_fits(le, byte) ||
      itl_le_pair_role(le, byte, TL_PAIR_OPENS) != TL_PAIR_OPENS)
  {
    return false;
  }
  if (!itl_le_insert(le, itl_utf8_parse(byte))) {
    return false;
  }
  if (itl_le_insert(le, itl_utf8_parse(closer))) {
    itl_le_move_left(le, 1);
    itl_g_auto_pair_count += 1;
  }
  return true;
}

/* Deletes an empty pair around the caret whose closer the editor inserted,
   and returns whether it did. */
ITL_DEF bool
itl_le_auto_pair_erase(itl_le_t *le)
{
  size_t  caret = le->cursor_position;
  uint8_t closer;

  if (itl_g_auto_pair_count == 0 || caret == 0) {
    return false;
  }

  closer = itl_auto_pair_closer(itl_le_ascii_at(le, caret - 1));
  if (closer == 0 || itl_le_ascii_at(le, caret) != closer) {
    return false;
  }

  itl_le_move_right(le, 1);
  ITL_LE_ERASE_BACKWARD(le, 2);
  itl_g_auto_pair_count -= 1;
  return true;
}

/* Whether a second TAB opens the selectable menu. A host that wants the plain
   printed list, or that drives another selector of its own, leaves it off. */
ITL_DEF ITL_THREAD_LOCAL int itl_g_completion_menu_enabled = 0;

/* Whether accepted complete candidates receive a trailing separator. */
ITL_DEF ITL_THREAD_LOCAL tl_space_after_completion
    itl_g_space_after_completion = TL_SPACE_AFTER_COMPLETION_OFF;

TL_DEF void
tl_set_completion_menu_enabled(int enabled)
{
  /* The menu draws a reversed selection band and dimmed text. A dumb terminal
     keeps the plain list whatever the host requests. */
  itl_g_completion_menu_enabled = enabled && itl_term_supports_decorations();
}

/* Hint rows start at the left edge while the last row of the prompt has no
   width, so they line up with input on the first column, and are indented
   otherwise. */
ITL_DEF void
itl_le_set_hint_indent(const itl_le_t *le)
{
  itl_g_hint_indent_width = le->prompt_width == 0 ? 0 : ITL_HINT_INDENT_WIDTH;
}

TL_DEF void
tl_set_space_after_completion(tl_space_after_completion mode)
{
  itl_g_space_after_completion = mode;
}

TL_DEF void
tl_set_colors_enabled(int enabled)
{
  itl_g_colors_enabled = enabled != 0;
}

/* The host ghost validation callback, or NULL when every history entry is
   acceptable. Consulted by the history scan only. */
ITL_DEF ITL_THREAD_LOCAL tl_ghost_validate_fn itl_g_ghost_validate_callback =
    NULL;

TL_DEF void
tl_set_ghost_validate_callback(tl_ghost_validate_fn callback)
{
  itl_g_ghost_validate_callback = callback;
}

TL_DEF void
tl_set_wake_callback(tl_wake_fn callback)
{
  itl_g_wake_callback = callback;
}

TL_DEF void
tl_set_idle_callback(tl_idle_fn callback, int delay_ms, int repeat_ms)
{
  itl_g_idle_callback  = callback;
  itl_g_idle_delay_ms  = delay_ms > 0 ? delay_ms : 0;
  itl_g_idle_repeat_ms = repeat_ms > 0 ? repeat_ms : 1;
  itl_g_idle_due_ms    = 0;
}

TL_DEF void
tl_set_highlight_follows_cursor(int follows_cursor)
{
  itl_g_highlight_follows_cursor = follows_cursor != 0;
}

TL_DEF void
tl_set_highlight_callback(tl_highlight_fn callback)
{
  itl_g_highlight_callback = callback;
}

TL_DEF void
tl_set_hint_callback(tl_hint_fn callback)
{
  itl_g_hint_callback = callback;
}

/* Whether every control in the text opens an SGR sequence, ESC [ parameters m.
   Any other control, such as a tab, a carriage return, a cursor movement, or a
   C1 control, moves the cursor by an amount the width walker cannot know. */
ITL_DEF bool
itl_text_has_only_sgr_controls(const char *text)
{
  const uint8_t *p = (const uint8_t *) text;

  while (*p != '\0') {
    if (*p == 0x1B) {
      if (p[1] != '[') {
        return false;
      }
      p += 2;
      while (*p >= 0x30 && *p <= 0x3F) {
        p += 1;
      }
      if (*p != 'm') {
        return false;
      }
      p += 1;
      continue;
    }

    if (*p < 0x20 || *p == 0x7F) {
      return false;
    }
    if (p[0] == 0xC2 && p[1] >= 0x80 && p[1] < 0xA0) {
      return false;
    }

    p += 1;
  }

  return true;
}

ITL_DEF size_t
itl_right_prompt_width(const char *right_prompt)
{
  if (right_prompt == NULL || !itl_text_has_only_sgr_controls(right_prompt)) {
    return 0;
  }

  return itl_cstr_display_width(right_prompt);
}

TL_DEF void
tl_set_right_prompt(const char *right_prompt)
{
  itl_g_right_prompt       = right_prompt;
  itl_g_right_prompt_width = itl_right_prompt_width(right_prompt);
}

TL_DEF void
tl_set_transient_right_prompt(const char *right_prompt)
{
  itl_g_transient_right_prompt       = right_prompt;
  itl_g_transient_right_prompt_width = itl_right_prompt_width(right_prompt);
}

TL_DEF void
tl_set_transient_prompt(const char *transient_prompt)
{
  itl_g_transient_prompt = transient_prompt;
}

TL_DEF void
tl_set_edit_mode(int mode)
{
  if (mode == TL_EDIT_MODE_VI_INSERT || mode == TL_EDIT_MODE_VI_COMMAND ||
      mode == TL_EDIT_MODE_VI_VISUAL)
  {
    itl_g_edit_mode_base = TL_EDIT_MODE_VI_INSERT;
  } else {
    itl_g_edit_mode_base = TL_EDIT_MODE_EMACS;
  }

  itl_g_edit_mode       = itl_g_edit_mode_base;
  itl_g_edit_mode_start = mode == TL_EDIT_MODE_VI_COMMAND ? mode : -1;
}

/* Insert a UTF-8 C-string at the cursor, one decoded character at a time, so
   the line editor's character model stays intact. Returns false when the line
   buffer would overflow, leaving the part that fit in place. */
ITL_DEF bool
itl_le_insert_cstr(itl_le_t *le, const char *text)
{
  size_t i = 0;
  while (text[i] != '\0') {
    uint8_t    first = (uint8_t) text[i];
    uint8_t    width = itl_utf8_width(first);
    itl_utf8_t ch;
    uint8_t    k;

    if (width < 1) {
      width = 1;
    }
    ch.bytes[0] = first;
    ch.size     = 1;
    for (k = 1; k < width && text[i + k] != '\0'; ++k) {
      ch.bytes[k] = (uint8_t) text[i + k];
      ch.size += 1;
    }
    if (!itl_le_insert(le, ch)) {
      return false;
    }
    i += ch.size;
  }
  return true;
}

/* Clear the recorded ghost text, so the next refresh draws none. */
ITL_DEF void
itl_ghost_clear(void)
{
  itl_g_ghost_len                 = 0;
  itl_g_ghost_width               = 0;
  itl_g_ghost[0]                  = '\0';
  itl_g_ghost_should_replace_line = false;
}

/* Keep the hint rows away while a menu or a search is open. Rows already on
   screen are erased with one forced text refresh. */
ITL_DEF void
itl_hint_hold(itl_le_t *le)
{
  itl_g_hint_hold_count += 1;

  if (itl_g_hint_shown_len > 0) {
    itl_g_tty_should_refresh_text = true;
    itl_le_tty_refresh(le);
  }
}

ITL_DEF void
itl_hint_release(void)
{
  itl_g_hint_hold_count -= 1;
}

/* Redraw a finished line after the transient prompt. The erase runs from the
   top of the block to the end of the screen, so the old prompt rows, the right
   prompt, the hint rows, and any rows under the input go with it, and the erase
   and the redraw leave in one write. */
ITL_DEF void
itl_le_tty_draw_transient(itl_le_t *le)
{
  itl_char_buf_t *b = &itl_g_char_buffer;

  itl_le_tty_move_to_block_top(b);
  ITL_TTY_MOVE_TO_COLUMN(b, 1);
  ITL_TTY_CLEAR_BELOW(b);

  le->prompt       = itl_g_transient_prompt;
  le->prompt_size  = strlen(le->prompt);
  le->prompt_width = itl_prompt_last_row_width(le->prompt, &le->prompt_rows);
  itl_le_set_hint_indent(le);

  itl_g_tty_first_render = true;
  itl_le_invalidate_prev_frame();
  itl_g_tty_should_refresh_text = true;
  if (!itl_le_tty_refresh(le)) {
    ITL_CHAR_BUF_DUMP(b);
    ITL_CHAR_BUF_CLEAR(b);
  }
}

/* Hand the line back to the host with no ghost left anywhere. itl_ghost_clear
   only drops the recorded text, so a ghost that reached the screen also needs
   one forced text refresh to erase it. With nothing drawn the line on screen is
   already correct and the repaint is skipped, which avoids a full-block flicker
   on a multiline submit. With a transient prompt, a submitted or interrupted
   line is redrawn after it instead, so the scrollback keeps the short prompt
   for a cancelled line too. */
ITL_DEF tl_status_code
itl_le_finish_input(itl_le_t *le, tl_status_code code)
{
  /* Final repaint belongs to scrollback. Do not solicit a cursor report that
     could arrive on the next foreground program's stdin. */
  itl_set_mouse_context(ITL_MOUSE_CONTEXT_OFF);
  if (itl_g_tty_did_skip_frame) {
    itl_le_prepare_full_frame();
    itl_le_tty_refresh(le);
  }

  bool was_ghost_drawn = itl_g_le_prev_ghost_len > 0;
  bool was_hint_drawn  = itl_g_hint_shown_len > 0;
  bool is_line_kept = code == TL_PRESSED_ENTER || code == TL_PRESSED_INTERRUPT;
  bool has_transient_right_prompt =
      is_line_kept && itl_g_transient_right_prompt != NULL;
  const char *right_prompt       = itl_g_right_prompt;
  size_t      right_prompt_width = itl_g_right_prompt_width;

  itl_ghost_clear();
  itl_g_hint_is_closed   = true;
  itl_g_le_is_submitting = code == TL_PRESSED_ENTER;

  if (has_transient_right_prompt) {
    itl_g_right_prompt       = itl_g_transient_right_prompt;
    itl_g_right_prompt_width = itl_g_transient_right_prompt_width;
  }

  if (is_line_kept && itl_g_transient_prompt != NULL) {
    itl_le_tty_draw_transient(le);
  } else if (was_ghost_drawn || was_hint_drawn || has_transient_right_prompt) {
    itl_g_tty_should_refresh_text = true;
    itl_le_tty_refresh(le);
  } else if (itl_g_le_is_submitting && itl_g_highlight_follows_cursor) {
    itl_le_tty_refresh(le);
  }

  itl_g_right_prompt       = right_prompt;
  itl_g_right_prompt_width = right_prompt_width;
  itl_g_le_is_submitting   = false;
  itl_le_clear_line(le);

  return code;
}

TL_DEF tl_status_code
tl_set_signal_keys(int enabled)
{
#if defined ITL_POSIX
  struct termios term;

  ITL_TRY(itl_g_entered_raw_mode, return TL_ERROR);
  ITL_TRY(tcgetattr(STDIN_FILENO, &term) == 0, return TL_ERROR);

  /* Raw mode cleared ISIG, which is why the interrupt key arrives as an
     ordinary byte. Setting it back makes the terminal raise SIGINT again
     without disturbing echo, canonical input, or the timing controls. */
  if (enabled) {
    term.c_lflag |= (tcflag_t) ISIG;
  } else {
    term.c_lflag &= (tcflag_t) ~ISIG;
  }

  ITL_TRY(tcsetattr(STDIN_FILENO, TCSANOW, &term) == 0, return TL_ERROR);
  itl_g_signal_keys_enabled = enabled != 0;

  /* The kitty form of the interrupt key is a sequence the terminal driver does
     not turn into SIGINT, so the extended keys are withdrawn meanwhile. */
  itl_set_extended_keys_active(!enabled && itl_g_extended_keys_enabled);
  return TL_SUCCESS;
#else
  /* The Windows console has no equivalent knob, and the host handles the key
     itself there. */
  (void) enabled;
  return TL_SUCCESS;
#endif /* ITL_POSIX */
}

TL_DEF void
tl_set_extended_keys(int enabled)
{
  itl_g_extended_keys_enabled = enabled != 0;
  if (itl_g_entered_raw_mode) {
    itl_set_extended_keys_active(itl_g_extended_keys_enabled &&
                                 !itl_g_signal_keys_enabled);
  }
}

/* The height of the prompt block the picker was opened under, so the resume
   side knows how far back up the block starts. Zero when no handoff is open. */
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_external_screen_rows = 0;

TL_DEF tl_status_code
tl_begin_external_screen(void)
{
  itl_char_buf_t *b = &itl_g_char_buffer;
  size_t          move_down;
  size_t          i;

  TL_ASSERT(itl_g_is_active && "tl_init() should be called");
  ITL_TRY(itl_g_entered_raw_mode, return TL_ERROR);

  /* The prompt and the line being edited stay on screen, so the picker opens
     under them and the user keeps reading what the completion is for. Only the
     cursor moves, down past the last row of the block, which is where a
     height-limited child starts drawing. */
  move_down = itl_g_le_prev_total_rows - (itl_g_le_prev_cursor_row - 1);
  itl_g_external_screen_rows = itl_g_le_prev_total_rows;

  ITL_CHAR_BUF_CLEAR(b);
  for (i = 0; i < move_down; ++i) {
    itl_char_buf_append_cstr(b, ITL_LF);
  }
  if (itl_g_hint_shown_rows > 0) {
    ITL_TTY_MOVE_TO_COLUMN(b, 1);
    itl_le_tty_erase_hint_rows(b);
  }
  ITL_TTY_AUTOWRAP_ON(b);
  ITL_TTY_SHOW_CURSOR(b);
  ITL_CHAR_BUF_DUMP(b);
  ITL_CHAR_BUF_CLEAR(b);

  return tl_exit_raw_mode();
}

TL_DEF tl_status_code
tl_end_external_screen(void)
{
  itl_char_buf_t *b = &itl_g_char_buffer;

  TL_ASSERT(itl_g_is_active && "tl_init() should be called");
  ITL_TRY(!itl_g_entered_raw_mode, return TL_ERROR);
  ITL_TRY(tl_enter_raw_mode() == TL_SUCCESS, return TL_ERROR);

  /* A child that limits its own height restores the cursor where it started,
     which is one row past the block. Walking back to the top of the block and
     erasing from there drops both the stale prompt and whatever the child left
     behind, so the repaint below lands the new prompt in the same spot rather
     than under a copy of the old one. */
  ITL_CHAR_BUF_CLEAR(b);
  if (itl_g_external_screen_rows > 0) {
    ITL_TTY_MOVE_UP(b, itl_g_external_screen_rows);
  }
  ITL_TTY_MOVE_TO_COLUMN(b, 1);
  ITL_TTY_CLEAR_BELOW(b);
  ITL_CHAR_BUF_DUMP(b);
  ITL_CHAR_BUF_CLEAR(b);
  itl_g_external_screen_rows = 0;

  /* The child may also have moved the cursor, switched screen buffers, resized
     the window, or repainted anywhere. Every incremental-render shortcut is
     therefore dropped so the next refresh repaints from scratch. The line
     buffer, cursor, undo history, and history draft are untouched. */
  itl_g_tty_changed_size         = 1;
  itl_g_tty_first_render         = true;
  itl_g_tty_should_refresh_text  = true;
  itl_g_tty_plain_append_pending = false;
  itl_le_invalidate_prev_frame();
  itl_ghost_clear();
  itl_g_ghost_sticky_target[0] = '\0';
  return TL_SUCCESS;
}

/* Byte length of the leading word of the ghost, counting the spaces before it.
   A ghost made only of spaces counts whole. */
ITL_DEF size_t
itl_ghost_word_length(void)
{
  size_t length = 0;

  while (length < itl_g_ghost_len &&
         ITL_CHAR_IS_SPACE((unsigned char) itl_g_ghost[length]))
  {
    length += 1;
  }
  while (length < itl_g_ghost_len &&
         !ITL_CHAR_IS_SPACE((unsigned char) itl_g_ghost[length]))
  {
    length += 1;
  }

  return length;
}

/* Accepts the first byte_count bytes of the ghost. The whole ghost is accepted
   when byte_count covers it. */
ITL_DEF void
itl_ghost_accept_bytes(itl_le_t *le, size_t byte_count)
{
  if (byte_count > itl_g_ghost_len) {
    byte_count = itl_g_ghost_len;
  }

  if (itl_g_ghost_should_replace_line) {
    /* itl_le_clear_line drops the sticky target, so the corrected line is taken
       aside before the line is cleared. */
    char   target[ITL_STRING_MAX_LEN];
    size_t target_len = strlen(itl_g_ghost_sticky_target);

    memcpy(target, itl_g_ghost_sticky_target, target_len + 1);
    /* The target ends with the whole ghost, so a partial accept keeps the typed
       part and the accepted bytes of the target. */
    if (byte_count < itl_g_ghost_len && target_len >= itl_g_ghost_len) {
      target[target_len - itl_g_ghost_len + byte_count] = '\0';
    }

    /* The dispatch closed the insert run, so clear_line would otherwise erase
       the typed prefix before any snapshot captures it. Push the pre-accept
       line and open the run first, mirroring the plain accept path where the
       first insert snapshots, so undo restores the typed prefix. */
    itl_undo_push(le);
    itl_g_undo_insert_run_open = true;
    itl_le_clear_line(le);
    itl_le_insert_cstr(le, target);
  } else {
    char accepted[ITL_STRING_MAX_LEN];

    memcpy(accepted, itl_g_ghost, byte_count);
    accepted[byte_count] = '\0';
    itl_le_insert_cstr(le, accepted);
  }
}

ITL_DEF void
itl_ghost_accept(itl_le_t *le)
{
  itl_ghost_accept_bytes(le, itl_g_ghost_len);
}

ITL_DEF bool
itl_ghost_extends_completion_miss_plainly(const char *line_cstr,
                                          size_t      line_byte_len)
{
  size_t position;
  if (itl_g_ghost_completion_miss_prefix_length == 0 ||
      line_byte_len < itl_g_ghost_completion_miss_prefix_length ||
      memcmp(line_cstr, itl_g_ghost_completion_miss_prefix,
             itl_g_ghost_completion_miss_prefix_length) != 0)
  {
    return false;
  }

  for (position = itl_g_ghost_completion_miss_prefix_length;
       position < line_byte_len; position++)
  {
    unsigned char byte     = (unsigned char) line_cstr[position];
    bool          is_plain = (byte >= 'a' && byte <= 'z') ||
                             (byte >= 'A' && byte <= 'Z') ||
                             (byte >= '0' && byte <= '9') || byte == '_' ||
                             byte == '-' || byte == '.' || byte >= 0x80;
    if (!is_plain) {
      return false;
    }
  }

  return true;
}

ITL_DEF void
itl_ghost_record_completion_miss(const char *line_cstr, size_t line_byte_len)
{
  /* A line that ends in a blank asked about an empty word, which matches
     nothing, so its miss says nothing about the word typed next. */
  bool is_word_empty = line_byte_len == 0 ||
                       line_cstr[line_byte_len - 1] == ' ' ||
                       line_cstr[line_byte_len - 1] == '\t';

  if (is_word_empty ||
      line_byte_len >= sizeof(itl_g_ghost_completion_miss_prefix))
  {
    itl_g_ghost_completion_miss_prefix[0]     = '\0';
    itl_g_ghost_completion_miss_prefix_length = 0;
    return;
  }

  memcpy(itl_g_ghost_completion_miss_prefix, line_cstr, line_byte_len + 1);
  itl_g_ghost_completion_miss_prefix_length = line_byte_len;
}

/* Fill the ghost from a replacement for the token that starts at token_start.
   The ghost is the part of the replacement past what the user already typed, so
   it only ever appends. A replacement whose typed part differs from the line,
   in case or in spelling, also records the whole corrected line. */
ITL_DEF void
itl_ghost_fill_from_token_text(itl_le_t   *le,
                               const char *line_cstr,
                               size_t      line_byte_len,
                               size_t      token_start,
                               const char *text)
{
  size_t typed_len;
  size_t skip_offset = 0;
  size_t skipped     = 0;
  size_t suffix_len;
  size_t token_start_bytes = 0;
  size_t cp;
  size_t typed_byte_len;
  size_t text_byte_len;
  bool   differs;

  if (text == NULL || token_start > le->line->length) {
    return;
  }

  /* The token under the cursor runs from token_start to the end of the line.
     Its length in codepoints is the line length minus the start. token_start is
     a codepoint index. The replacement is measured in codepoints and then
     walked to its byte offset. */
  typed_len = le->line->length - token_start;
  if (tl_utf8_strlen(text) <= typed_len) {
    return;
  }

  /* Skip the typed codepoints to find where the untyped byte suffix begins,
     since the bytes the user already typed are not part of the ghost. */
  while (skipped < typed_len && text[skip_offset] != '\0') {
    if ((text[skip_offset] & 0xC0) != 0x80) {
      skipped += 1;
    }
    skip_offset += 1;
  }
  /* A continuation byte that belongs to the last skipped codepoint must not
     start the suffix, so advance past the whole codepoint. */
  while (text[skip_offset] != '\0' && (text[skip_offset] & 0xC0) == 0x80) {
    skip_offset += 1;
  }

  text_byte_len = strlen(text);
  suffix_len    = text_byte_len - skip_offset;
  if (suffix_len >= sizeof(itl_g_ghost)) {
    return;
  }
  memcpy(itl_g_ghost, text + skip_offset, suffix_len);
  itl_g_ghost[suffix_len] = '\0';
  itl_g_ghost_len         = suffix_len;

  for (cp = 0; cp < token_start && line_cstr[token_start_bytes] != '\0'; cp++) {
    token_start_bytes += 1;
    while (line_cstr[token_start_bytes] != '\0' &&
           (line_cstr[token_start_bytes] & 0xC0) == 0x80)
    {
      token_start_bytes += 1;
    }
  }

  typed_byte_len = line_byte_len - token_start_bytes;
  differs = skip_offset != typed_byte_len ||
            memcmp(text, line_cstr + token_start_bytes, typed_byte_len) != 0;
  if (differs &&
      token_start_bytes + text_byte_len < sizeof(itl_g_ghost_sticky_target))
  {
    memcpy(itl_g_ghost_sticky_target, line_cstr, token_start_bytes);
    memcpy(itl_g_ghost_sticky_target + token_start_bytes, text,
           text_byte_len + 1);
    itl_g_ghost_should_replace_line = true;
  }
}

/* Ask the host for the top completion of the current line and fill the ghost
   suffix when the longest common prefix extends the token under the cursor. The
   ghost is the part of the common prefix past what the user already typed, so
   it only ever appends. Leaves the ghost cleared when completion offers
   nothing. */
ITL_DEF void
itl_ghost_fill_from_completion(itl_le_t   *le,
                               const char *line_cstr,
                               size_t      line_byte_len)
{
  tl_completion result = ITL_ZERO_INIT;

  if (itl_g_complete_callback == NULL) {
    return;
  }
  if (itl_ghost_extends_completion_miss_plainly(line_cstr, line_byte_len)) {
    return;
  }
  itl_g_ghost_completion_miss_prefix[0]     = '\0';
  itl_g_ghost_completion_miss_prefix_length = 0;
  /* The cursor passed to the callback is a codepoint index, the unit toiletline
     edits in, and it equals the line length here since the ghost only fires at
     the end of the line. */
  if (!itl_g_complete_callback(line_cstr, le->line->length, &result, 0) ||
      result.count == 0)
  {
    itl_ghost_record_completion_miss(line_cstr, line_byte_len);
    return;
  }
  if (result.longest_common_prefix == NULL) {
    return;
  }

  itl_ghost_fill_from_token_text(le, line_cstr, line_byte_len,
                                 result.token_start,
                                 result.longest_common_prefix);
}

/* Fill the ghost from history before completion. The most recent history entry
   that begins with the whole typed line supplies the rest of that line as a
   dimmed suggestion. Leaves the ghost cleared when no entry matches. */
ITL_DEF void
itl_ghost_fill_from_history(const char *line_cstr, size_t line_byte_len)
{
  size_t index;
  bool   found_match = false;

  if (itl_g_history_path == NULL || itl_g_history_count == 0) {
    return;
  }

  if (line_byte_len >= itl_g_ghost_history_miss_prefix_length &&
      itl_g_ghost_history_miss_prefix_length > 0 &&
      itl_ascii_prefix_matches_casefold(line_cstr,
                                        itl_g_ghost_history_miss_prefix,
                                        itl_g_ghost_history_miss_prefix_length))
  {
    return;
  }

  /* The whole file is read into memory once and cached across keystrokes, so
     the newest-first scan below decodes each entry from the buffer rather than
     seeking and reading a fresh block per entry on every keystroke. The buffer
     is dropped by itl_history_read_fd_invalidate when the file changes. */
  if (!itl_history_ensure_read_buffer()) {
    return;
  }
  /* Newest first, so the most recent matching command wins, bounded to a recent
     window. */
  size_t scanned = 0;
  /* One scratch buffer for the whole scan. */
  static ITL_EDITOR_BUFFER char entry_cstr[ITL_STRING_MAX_LEN];
  for (index = itl_g_history_count; index-- > 0;) {
    size_t offset = itl_history_index_to_offset(index);
    size_t entry_len;

    if (scanned >= ITL_GHOST_HISTORY_SCAN_MAX) {
      break;
    }
    scanned += 1;

    if (!itl_history_decode_entry_buffered(offset, entry_cstr,
                                           sizeof(entry_cstr), &entry_len))
    {
      continue;
    }
    if (entry_len <= line_byte_len) {
      continue;
    }
    if (!itl_ascii_prefix_matches_casefold(entry_cstr, line_cstr,
                                           line_byte_len))
    {
      continue;
    }
    /* The host vets the entry before it becomes the suggestion, so a command
       that no longer resolves is skipped and the scan keeps looking. */
    if (itl_g_ghost_validate_callback != NULL &&
        !itl_g_ghost_validate_callback(entry_cstr))
    {
      continue;
    }
    {
      size_t suffix_len = entry_len - line_byte_len;
      if (suffix_len >= sizeof(itl_g_ghost)) {
        continue;
      }
      memcpy(itl_g_ghost, entry_cstr + line_byte_len, suffix_len);
      itl_g_ghost[suffix_len] = '\0';
      itl_g_ghost_len         = suffix_len;
      if (memcmp(entry_cstr, line_cstr, line_byte_len) != 0 &&
          entry_len < sizeof(itl_g_ghost_sticky_target))
      {
        memcpy(itl_g_ghost_sticky_target, entry_cstr, entry_len);
        itl_g_ghost_sticky_target[entry_len] = '\0';
        itl_g_ghost_should_replace_line      = true;
      } else {
        itl_g_ghost_should_replace_line = false;
      }
      found_match = true;
      break;
    }
  }

  if (!found_match && line_byte_len < sizeof(itl_g_ghost_history_miss_prefix)) {
    memcpy(itl_g_ghost_history_miss_prefix, line_cstr, line_byte_len + 1);
    itl_g_ghost_history_miss_prefix_length = line_byte_len;
  }
  /* The read handle stays open and cached for the next keystroke. */
}

/* Update the dimmed ghost suggestion shown after the cursor. History is tried
   first, then completion. It is shown only when the cursor sits at the very end
   of the line, so it never splits the buffer. */
ITL_DEF void
itl_ghost_update(itl_le_t *le)
{
  const char *line_cstr;
  size_t      line_byte_len;

  itl_ghost_clear();
  itl_g_serialized_line_ready = false;
  if (!itl_g_tty_plain_append_pending) {
    itl_g_ghost_completion_miss_prefix[0]     = '\0';
    itl_g_ghost_completion_miss_prefix_length = 0;
  }

  /* The full-screen layout draws no ghost. */
  if (itl_g_full_screen) {
    return;
  }

  if (!itl_le_serialize_line(le)) {
    return;
  }

  line_cstr = itl_g_serialized_line;

  /* The host turned the ghost off, so no source fills it. */
  if (!itl_g_ghost_enabled) {
    return;
  }

  /* A ghost past the end of a multiline or mid-line cursor would corrupt the
     redraw, so it is offered only at the very end of the line. */
  if (le->cursor_position != le->line->length) {
    return;
  }

  line_byte_len = le->line->size;
  /* An empty line has nothing to extend, and it ends any sticky suggestion so a
     line cleared back to empty does not keep the previous target. */
  if (line_cstr[0] == '\0') {
    itl_g_ghost_sticky_target[0] = '\0';
    return;
  }

  /* Stay on the target already suggested while the input is still a strict
     prefix of it, whichever source first produced it. Typing further into a
     suggestion keeps it rather than flipping as the candidate set shifts
     between the completion source and the history source. */
  {
    if (itl_g_ghost_sticky_target[0] != '\0') {
      size_t target_len = strlen(itl_g_ghost_sticky_target);
      /* The match is case-insensitive on the typed prefix, so a sticky target
         that corrected the case keeps its correction as the user types further
         into it, the way Tab does. */
      if (line_byte_len < target_len &&
          itl_ascii_prefix_matches_casefold(itl_g_ghost_sticky_target,
                                            line_cstr, line_byte_len))
      {
        size_t suffix_len = target_len - line_byte_len;
        if (suffix_len < sizeof(itl_g_ghost)) {
          memcpy(itl_g_ghost, itl_g_ghost_sticky_target + line_byte_len,
                 suffix_len);
          itl_g_ghost[suffix_len] = '\0';
          itl_g_ghost_len         = suffix_len;
          /* The typed prefix differs in case from the target, so accepting the
             ghost rewrites the whole line to the target's casing. */
          itl_g_ghost_should_replace_line =
              memcmp(itl_g_ghost_sticky_target, line_cstr, line_byte_len) != 0;

          itl_g_ghost_width = itl_visible_width(itl_g_ghost, itl_g_ghost_len);
          return;
        }
      }
      /* The input no longer extends the sticky target, so the target is dropped
         and a fresh suggestion is picked below. */
      itl_g_ghost_sticky_target[0] = '\0';
    }
  }

  itl_ghost_fill_from_history(line_cstr, line_byte_len);
  if (itl_g_ghost_len == 0) {
    itl_ghost_fill_from_completion(le, line_cstr, line_byte_len);
  }

  /* A multiline suggestion drawn on the current line would push the caret onto
     the next row and leave the column accounting off when the suggestion is
     accepted, so the ghost is clipped to its first line. */
  {
    char *newline = (char *) memchr(itl_g_ghost, '\n', itl_g_ghost_len);
    if (newline != NULL) {
      *newline        = '\0';
      itl_g_ghost_len = (size_t) (newline - itl_g_ghost);
      if (itl_g_ghost_should_replace_line) {
        itl_g_ghost_sticky_target[line_byte_len + itl_g_ghost_len] = '\0';
      }
      if (itl_g_ghost_len == 0) {
        itl_ghost_clear();
        itl_g_ghost_sticky_target[0] = '\0';
      }
    }
  }
  itl_g_ghost_width = itl_visible_width(itl_g_ghost, itl_g_ghost_len);

  /* A source that produced a suggestion records the whole line-plus-ghost as
     the sticky target, so the next keystroke keeps it while the input stays a
     prefix of it rather than re-running the sources and flipping. */
  if (itl_g_ghost_len > 0 && !itl_g_ghost_should_replace_line) {
    if (line_byte_len + itl_g_ghost_len + 1 <=
        sizeof(itl_g_ghost_sticky_target))
    {
      memcpy(itl_g_ghost_sticky_target, line_cstr, line_byte_len);
      memcpy(itl_g_ghost_sticky_target + line_byte_len, itl_g_ghost,
             itl_g_ghost_len + 1);
    }
  }
}

/* The widest description of the list as it is drawn. A list without
   descriptions has none. */
ITL_DEF size_t
itl_menu_description_width(const tl_completion *result)
{
  size_t widest = 0;
  size_t i;

  if (result->descriptions == NULL) {
    return 0;
  }

  for (i = 0; i < result->count; ++i) {
    const char *desc = result->descriptions[i];
    size_t width     = desc != NULL ? itl_visible_width(desc, strlen(desc)) : 0;

    if (width > widest) {
      widest = width;
    }
  }

  return widest;
}

/* Print the candidate list below the input in columns, then leave the cursor on
   a fresh line so the next refresh redraws the prompt and line beneath the
   list. The previous-render row counts are reset so the refresh treats the spot
   below the list as untouched ground and does not clear the list it just
   printed. */
ITL_DEF void
itl_completion_print_list(const tl_completion *result, size_t anchor)
{
  itl_char_buf_t *b        = &itl_g_char_buffer;
  size_t          tty_cols = itl_g_tty_prev_cols > 0 ? itl_g_tty_prev_cols : 80;
  size_t          longest  = 0;
  size_t          widest_desc;
  size_t          i, column_width, columns, column;

  /* Move below the whole input block, the same accounting tl_emit_newlines
     uses, so the list never lands on top of the line. */
  size_t move_down = itl_g_le_prev_total_rows - (itl_g_le_prev_cursor_row - 1);

  ITL_CHAR_BUF_CLEAR(b);
  ITL_TTY_SHOW_CURSOR(b);
  for (i = 0; i < move_down; ++i) {
    itl_char_buf_append_cstr(b, ITL_LF);
  }
  if (itl_g_hint_shown_rows > 0) {
    ITL_TTY_MOVE_TO_COLUMN(b, 1);
    itl_le_tty_erase_hint_rows(b);
  }

  for (i = 0; i < result->count; ++i) {
    const char *name = result->candidates[i];
    size_t      len  = itl_visible_width(name, strlen(name));
    if (len > longest) {
      longest = len;
    }
  }

  /* The list starts under the token when its widest name, and the widest
     description beside it when there are descriptions, fits to the right of
     it, and at the leftmost column otherwise. */
  widest_desc = itl_menu_description_width(result);
  if (anchor + longest + (widest_desc > 0 ? 2 + widest_desc : 0) >= tty_cols) {
    anchor = 0;
  }
  tty_cols -= anchor;

  /* Two spaces between columns, at least one column even when a name is wider
     than the terminal. */
  column_width = longest + 2;
  columns      = column_width >= tty_cols ? 1 : tty_cols / column_width;

  /* With descriptions the list is one candidate per line, the description
     dimmed in a column after the name. Without them the candidates pack into
     columns. */
  if (result->descriptions != NULL) {
    /* The room left for a description after the name column, so a long one
       wraps onto continuation lines instead of running off the terminal. The
       wrap width is held to 80 columns even on a wider terminal so a line stays
       readable, and a little room is kept even when the name column is very
       wide. */
    size_t wrap_cols = tty_cols < 80 ? tty_cols : 80;
    size_t desc_room =
        wrap_cols > column_width + 1 ? wrap_cols - column_width : 20;
    for (i = 0; i < result->count; ++i) {
      const char *name = result->candidates[i];
      const char *desc = result->descriptions[i];
      size_t      len;
      itl_char_buf_append_spaces(b, anchor);
      len = itl_char_buf_append_visible(b, name, strlen(name), (size_t) -1,
                                        false);
      if (desc != NULL && desc[0] != '\0') {
        size_t      line_len = 0;
        const char *p        = desc;
        itl_char_buf_append_spaces(b, column_width - len);
        itl_char_buf_append_cstr(b, itl_color_sequence(ITL_DIM_SGR));
        /* One word at a time. A word that no longer fits the line opens a
           continuation line indented under the description column. A word
           wider than the room is emitted whole and overflows rather than
           splitting mid-word. */
        while (*p != '\0') {
          const char *word;
          size_t      word_len;
          while (*p == ' ' || *p == '\t')
            p++;
          if (*p == '\0') break;
          word = p;
          while (*p != '\0' && *p != ' ' && *p != '\t')
            p++;
          word_len = (size_t) (p - word);
          if (line_len > 0 &&
              line_len + 1 + itl_visible_width(word, word_len) > desc_room)
          {
            itl_char_buf_append_cstr(b, ITL_LF);
            itl_char_buf_append_spaces(b, anchor + column_width);
            line_len = 0;
          }
          if (line_len > 0) {
            itl_char_buf_append_byte(b, ' ');
            line_len += 1;
          }
          line_len += itl_char_buf_append_visible(b, word, word_len,
                                                  (size_t) -1, false);
        }
        itl_char_buf_append_cstr(b, itl_color_sequence(ITL_HIGHLIGHT_RESET));
      }
      itl_char_buf_append_cstr(b, ITL_LF);
    }
  } else {
    column = 0;
    for (i = 0; i < result->count; ++i) {
      const char *name = result->candidates[i];
      size_t      len;

      if (column == 0) {
        itl_char_buf_append_spaces(b, anchor);
      }
      len = itl_char_buf_append_visible(b, name, strlen(name), (size_t) -1,
                                        false);
      column += 1;
      if (column >= columns || i + 1 == result->count) {
        itl_char_buf_append_cstr(b, ITL_LF);
        column = 0;
      } else {
        itl_char_buf_append_spaces(b, column_width - len);
      }
    }
  }

  ITL_CHAR_BUF_DUMP(b);
  ITL_CHAR_BUF_CLEAR(b);

  /* The line is redrawn fresh below the list, so forget the old block. */
  itl_le_invalidate_prev_frame();
  itl_g_tty_should_refresh_text = true;
}

/* Replace the whole token span [token_start, token_end) with text, in codepoint
   units, leaving the cursor at the end of the inserted text. The span is erased
   first so a mid-word cursor does not keep the bytes to its right, then the
   replacement is inserted at the token start. Both make one undo step that
   restores the token and the caret. */
ITL_DEF bool
itl_completion_replace_token(itl_le_t            *le,
                             const tl_completion *result,
                             const char          *text)
{
  size_t line_length = le->line->length;
  size_t token_start = result->token_start;
  size_t token_end   = result->token_end;
  size_t token_size  = 0;
  size_t replacement_size;
  size_t remaining_size;
  size_t position;

  /* A host callback can return a span off the end of the line or inverted. The
     end is clamped to the line and the completion is ignored otherwise, so a
     bad span never traps the shift assert inside itl_string_insert. */
  if (token_start > line_length) {
    return false;
  }
  if (token_end > line_length) {
    token_end = line_length;
  }
  if (token_end < token_start) {
    return false;
  }

  for (position = token_start; position < token_end; ++position) {
    token_size += le->line->chars[position].size;
  }
  replacement_size = strlen(text);
  remaining_size   = le->line->size - token_size;
  if (remaining_size >= le->out_size ||
      replacement_size >= le->out_size - remaining_size)
  {
    return false;
  }

  {
    size_t token_len = token_end - token_start;
    bool   is_inserted;

    itl_history_reset_after_edit(le);
    itl_undo_push(le);
    le->cursor_position = token_start;
    if (token_len > 0) {
      itl_string_erase(le->line, token_start, token_len, false);
    }
    itl_g_undo_insert_run_open = true;
    is_inserted                = itl_le_insert_cstr(le, text);
    itl_g_undo_insert_run_open = false;
    return is_inserted;
  }
}

ITL_DEF bool
itl_byte_is_path_separator(uint8_t byte)
{
#if defined ITL_WIN32
  if (byte == '\\') {
    return true;
  }
#endif

  return byte == '/';
}

ITL_DEF size_t
itl_path_component_start(const char *text, size_t position)
{
  while (position > 0 &&
         itl_byte_is_path_separator((uint8_t) text[position - 1]))
  {
    --position;
  }
  while (position > 0 &&
         !itl_byte_is_path_separator((uint8_t) text[position - 1]))
  {
    --position;
  }
  return position;
}

ITL_DEF bool
itl_menu_is_directory_name(const char *name);

/* The option policy for the row just accepted; OFF is handled by
   itl_completion_append_space(). */
ITL_DEF bool
itl_completion_space_follows(const char *name)
{
  return itl_g_space_after_completion !=
             TL_SPACE_AFTER_COMPLETION_EXCEPT_AFTER_SLASH ||
         !itl_menu_is_directory_name(name);
}

/* Append the space the option asks for after a completed word. The space
   joins the undo step of the completion it follows. */
ITL_DEF void
itl_completion_append_space(itl_le_t *le)
{
  if (itl_g_space_after_completion == TL_SPACE_AFTER_COMPLETION_OFF ||
      le->cursor_position != le->line->length || le->line->length == 0)
  {
    return;
  }

  itl_utf8_t last = le->line->chars[le->line->length - 1];
  if (last.size == 1 && isspace(last.bytes[0])) {
    return;
  }
  if (itl_g_space_after_completion ==
          TL_SPACE_AFTER_COMPLETION_EXCEPT_AFTER_SLASH &&
      last.size == 1 && itl_byte_is_path_separator((uint8_t) last.bytes[0]))
  {
    return;
  }
  itl_g_undo_insert_run_open = true;
  itl_le_insert(le, itl_utf8_parse(' '));
  itl_g_undo_insert_run_open = false;
}

/* Advance past an existing separator, or insert one in the acceptance edit. */
ITL_DEF void
itl_menu_advance_word(itl_le_t *le, bool should_insert_space)
{
  size_t            cursor = le->cursor_position;
  const itl_utf8_t *chars  = le->line->chars;

  if (cursor > 0 && chars[cursor - 1].size == 1 &&
      ITL_CHAR_IS_SPACE(chars[cursor - 1].bytes[0]))
  {
    return;
  }
  if (cursor < le->line->length && chars[cursor].size == 1 &&
      ITL_CHAR_IS_SPACE(chars[cursor].bytes[0]))
  {
    itl_le_move_right(le, 1);
    return;
  }
  if (!should_insert_space) {
    return;
  }

  itl_g_undo_insert_run_open = true;
  itl_le_insert(le, itl_utf8_parse(' '));
  itl_g_undo_insert_run_open = false;
}

/* The selectable candidate menu drawn under the input block. Its rows sit
   outside the rows the line editor tracks. The menu clears them itself before
   every repaint and before it returns. */
#define ITL_MENU_MAX_ROWS          16
#define ITL_MENU_ROW_PREFIX        "  "
#define ITL_MENU_ROW_PREFIX_WIDTH  2
#define ITL_HISTORY_MENU_MAX_LINES 3

/* The width of the row prefix, which shrinks below ITL_MENU_ROW_PREFIX_WIDTH
   when the token starts closer to the left edge, so the entries still sit
   under it. */
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_menu_prefix_width =
    ITL_MENU_ROW_PREFIX_WIDTH;

ITL_DEF const char *
itl_menu_row_prefix(void)
{
  return &ITL_MENU_ROW_PREFIX[ITL_MENU_ROW_PREFIX_WIDTH -
                              itl_g_menu_prefix_width];
}

/* The reversed block of a selected row opens one column before the entry and
   closes one column after it. The plain first column of the prefix keeps the
   row aligned with an unselected one. */
#define ITL_MENU_SELECTED_MARGIN        " "
#define ITL_MENU_SELECTED_TINT_MARGIN   "\xc2\xa0"
#define ITL_MENU_SELECTED_MARGIN_WIDTH  1
#define ITL_MENU_SELECTED_SGR           "\x1b[7m"
#define ITL_MENU_SELECTED_TINT_SGR      "\x1b[38;5;231;48;5;26m"
#define ITL_MENU_SELECTED_TRUE_TINT_SGR "\x1b[38;5;231;48;2;40;102;206m"
#define ITL_MENU_DESCRIPTION_SGR        ITL_DIM_SGR
#define ITL_MENU_DIRECTORY_SGR          "\x1b[34m"
#define ITL_MENU_DIRECTORY_TINT_SGR     "\x1b[38;5;110m"

/* A terminal with the 256-color palette draws the selected row as white text
   on a blue background and a directory name in a pastel blue. A truecolor
   terminal uses a softer blue for that background. Another terminal reverses
   the selected row and draws a directory name in blue. */
ITL_DEF const char *
itl_menu_selected_sgr(void)
{
  if (!itl_g_colors_enabled || !itl_term_supports_256_color()) {
    return ITL_MENU_SELECTED_SGR;
  }
  return itl_term_supports_true_color() ? ITL_MENU_SELECTED_TRUE_TINT_SGR
                                        : ITL_MENU_SELECTED_TINT_SGR;
}
ITL_DEF const char *
itl_menu_selected_inner_margin(void)
{
  return itl_g_colors_enabled && itl_term_supports_256_color()
             ? ITL_MENU_SELECTED_TINT_MARGIN
             : ITL_MENU_SELECTED_MARGIN;
}
ITL_DEF const char *
itl_menu_directory_sgr(void)
{
  return itl_term_supports_256_color() ? ITL_MENU_DIRECTORY_TINT_SGR
                                       : ITL_MENU_DIRECTORY_SGR;
}
#define ITL_MENU_TITLE_SEPARATOR       ", "
#define ITL_MENU_TITLE_SEPARATOR_WIDTH 2
/* The row drawn in place of the candidates once the search has narrowed the
   list away. The menu stays open on it and a backspace brings the list back. */
#define ITL_MENU_EMPTY_TEXT   "no matches, backspace to widen the search"
#define ITL_MENU_LOADING_TEXT "loading..."

ITL_DEF tl_status_code
itl_le_key_handle(itl_le_t *le, int esc);

ITL_DEF tl_status_code
itl_le_key_handle_bounded(itl_le_t *le, int esc, size_t delete_limit);
ITL_DEF void
itl_vi_move_paragraph(itl_le_t *le, bool is_forward);
ITL_DEF void
itl_le_fill_paragraph(itl_le_t *le);
ITL_DEF tl_status_code
itl_emacs_execute_command(itl_le_t *le);
ITL_DEF tl_status_code
itl_emacs_repeat(itl_le_t *le);
ITL_DEF tl_status_code
itl_vi_ex_command(itl_le_t *le);
ITL_DEF tl_status_code
itl_emacs_find_file(itl_le_t *le, const char *path);
ITL_DEF tl_status_code
itl_emacs_pick_file(itl_le_t *le, int command_index, bool *was_escaped);
ITL_DEF tl_status_code
itl_vi_visual_loop(itl_le_t *le, bool is_linewise, size_t anchor);
ITL_DEF tl_status_code
itl_emacs_selection_loop(itl_le_t *le, size_t anchor);
ITL_DEF tl_status_code
itl_emacs_multicursor_loop(itl_le_t *le, const itl_string_t *paste);
ITL_DEF void
itl_vi_open_line(itl_le_t *le, bool is_above);
ITL_DEF void
itl_vi_clamp_command_cursor(itl_le_t *le);
ITL_DEF void
itl_le_find(itl_le_t   *le,
            bool        is_backward,
            bool        should_skip_cursor,
            const char *label,
            const char *hint);
ITL_DEF void
itl_le_find_again(itl_le_t *le, bool is_reversed);

/* The hint rows of a find in emacs mode and in vi mode. */
#define ITL_FIND_EMACS_HINT                                                    \
  "pressed ctrl-s or ctrl-r\nctrl-s for the next match, ctrl-r for the one "   \
  "before, enter to stay there, escape to go back"
#define ITL_FIND_VI_HINT                                                       \
  "pressed / or ?\nenter to go to the match, then n for the next one and N "   \
  "for the one before, escape to go back"

/* Every row of one menu repaint. The help row and the count row are counted
   here beside the candidates, and a repaint never draws a row the layout did
   not grant. */
typedef struct itl_menu_layout
{
  size_t candidate_rows;
  size_t body_rows;
  size_t help_row_count;
  bool   has_count_row;
} itl_menu_layout;

/* Divide the rows under the input block between the help rows, the candidates,
   and the count row. The whole block is held back first, since the terminal
   scrolls the prompt away once the rows below it are overrun. The help rows are
   the first to go and the count row is the second. A block that already fills
   the terminal leaves nothing, and the menu then draws no rows at all. The
   fixed ceiling keeps a long list from filling a tall terminal. The help text
   asks for help_rows rows, and zero asks for none. */
ITL_DEF itl_menu_layout
itl_menu_measure(size_t tty_rows, size_t help_rows)
{
  itl_menu_layout layout;
  size_t          available = tty_rows > itl_g_le_prev_total_rows
                                  ? tty_rows - itl_g_le_prev_total_rows
                                  : 0;

  /* The full-screen menu is drawn over the input under the caret, or above
     it when the rows under the caret are few and the rows above are more. */
  if (itl_g_full_screen) {
    size_t below = itl_g_le_prev_total_rows > itl_g_le_prev_cursor_row
                       ? itl_g_le_prev_total_rows - itl_g_le_prev_cursor_row
                       : 0;
    size_t above =
        itl_g_le_prev_cursor_row > 0 ? itl_g_le_prev_cursor_row - 1 : 0;

    itl_g_menu_is_above = below < 6 && above > below;
    available           = itl_g_menu_is_above ? above : below;
    available           = available > 0 ? available - 1 : 0;
  }

  layout.help_row_count = available >= help_rows + 2 ? help_rows : 0;
  layout.has_count_row  = available >= 2;

  available -= layout.help_row_count;

  if (layout.has_count_row) {
    available -= 1;
  }

  layout.body_rows = available;
  layout.candidate_rows =
      available > ITL_MENU_MAX_ROWS ? ITL_MENU_MAX_ROWS : available;

  return layout;
}

/* The index of the first candidate drawn. The origin is clamped against the end
   of the list, then moved by the least amount that brings the selection back
   into view. */
ITL_DEF size_t
itl_menu_window_start(size_t count,
                      size_t selected,
                      size_t window_start,
                      size_t rows)
{
  size_t last_start;

  if (count <= rows) {
    return 0;
  }

  last_start = count - rows;
  if (window_start > last_start) {
    window_start = last_start;
  }
  if (selected < window_start) {
    return selected;
  }
  if (selected >= window_start + rows) {
    return selected + 1 - rows;
  }

  return window_start;
}

ITL_DEF size_t
itl_history_menu_row_count(const char *entry)
{
  size_t count = 1;

  while (count < ITL_HISTORY_MENU_MAX_LINES &&
         (entry = strchr(entry, '\n')) != NULL)
  {
    ++entry;
    ++count;
  }

  return count;
}

/* Keep whole entries in view, except when the terminal cannot fit even one. */
ITL_DEF size_t
itl_history_menu_window(const tl_completion *result,
                        size_t               selected,
                        size_t               budget,
                        size_t              *start,
                        size_t              *row_count)
{
  size_t end            = selected;
  size_t previous_start = *start;

  *start     = selected;
  *row_count = 0;
  if (selected >= result->count) return result->count;

  *row_count =
      ITL_MIN(budget, itl_history_menu_row_count(result->candidates[selected]));
  while (*start > previous_start) {
    size_t rows = itl_history_menu_row_count(result->candidates[*start - 1]);

    if (*row_count + rows > budget) break;
    --*start;
    *row_count += rows;
  }
  while (++end < result->count) {
    size_t rows = itl_history_menu_row_count(result->candidates[end]);

    if (*row_count + rows > budget) break;
    *row_count += rows;
  }

  while (end == result->count && *start > 0) {
    size_t rows = itl_history_menu_row_count(result->candidates[*start - 1]);

    if (*row_count + rows > budget) break;
    --*start;
    *row_count += rows;
  }

  return end;
}

#define ITL_MENU_CUT_MARK       "..."
#define ITL_MENU_CUT_MARK_WIDTH 3

/* The columns of a cell left for text before the mark that ends a cut cell.
   A cell too narrow to hold the mark and a character is cut bare. */
ITL_DEF size_t
itl_menu_cell_text_width(const char *text, size_t text_bytes, size_t width)
{
  if (width <= ITL_MENU_CUT_MARK_WIDTH ||
      itl_visible_width(text, text_bytes) <= width)
  {
    return width;
  }

  return width - ITL_MENU_CUT_MARK_WIDTH;
}

/* Append at most width columns of text and pad the remainder with spaces when
   the caller asked for a fixed cell. Text cut to the width ends in an
   ellipsis. Returns the columns written, which can exceed the width by one
   when a double-width character straddles the edge. */
ITL_DEF size_t
itl_menu_append_cell(itl_char_buf_t *b,
                     const char     *text,
                     size_t          width,
                     bool            should_pad)
{
  size_t text_bytes = strlen(text);
  size_t text_width = itl_menu_cell_text_width(text, text_bytes, width);
  size_t drawn;

  itl_char_buf_reserve(b, b->size + text_bytes + width);

  drawn = itl_char_buf_append_visible(b, text, text_bytes, text_width,
                                      text_width == width);

  if (text_width < width) {
    itl_char_buf_append_cstr(b, ITL_MENU_CUT_MARK);
    drawn += ITL_MENU_CUT_MARK_WIDTH;
  }

  if (!should_pad) {
    return drawn;
  }

  if (drawn < width) {
    itl_char_buf_append_spaces(b, width - drawn);
  }

  return drawn > width ? drawn : width;
}

/* Return a single-line display copy without changing the candidate used for
   matching or acceptance. */
ITL_DEF const char *
itl_menu_display_name(const char *name, char *storage, size_t storage_size)
{
  const char *line_break = strpbrk(name, "\r\n");
  size_t      prefix_length;

  if (line_break == NULL) {
    return name;
  }
  if (storage_size == 0) {
    return "";
  }
  if (storage_size <= 3) {
    prefix_length = storage_size - 1;
    memcpy(storage, "...", prefix_length);
    storage[prefix_length] = '\0';
    return storage;
  }

  prefix_length = (size_t) (line_break - name);
  if (prefix_length + 3 >= storage_size) {
    prefix_length = storage_size > 4 ? storage_size - 4 : 0;
  }

  memcpy(storage, name, prefix_length);
  memcpy(storage + prefix_length, "...", 4);
  return storage;
}

/* Draw a cell whose text carries the colors the host chose for it. The spans
   are codepoint ranges over that same text, sorted and non-overlapping. Each
   colored run opens with its own sequence and closes with a reset. The cell
   keeps the width its column grants, ends cut text in an ellipsis, and pads
   the remainder for a caller that asked for a fixed cell. */
ITL_DEF void
itl_menu_append_colored_cell(itl_char_buf_t          *b,
                             const char              *text,
                             size_t                   width,
                             const tl_highlight_span *spans,
                             size_t                   span_count,
                             bool                     should_pad)
{
  size_t text_bytes      = strlen(text);
  size_t text_width      = itl_menu_cell_text_width(text, text_bytes, width);
  size_t byte_offset     = 0;
  size_t codepoint_index = 0;
  size_t drawn           = 0;
  size_t next_span       = 0;
  size_t open_span       = span_count;
  bool   is_after_joiner = false;

  itl_char_buf_reserve(b, b->size + text_bytes + width);

  while (byte_offset < text_bytes) {
    size_t active     = span_count;
    size_t step_bytes = 0;
    size_t step_width = 0;

    while (next_span < span_count && spans[next_span].end <= codepoint_index) {
      next_span += 1;
    }

    if (next_span < span_count && spans[next_span].start <= codepoint_index) {
      active = next_span;
    }

    if (active != open_span) {
      if (open_span != span_count) {
        itl_char_buf_append_cstr(b, itl_color_sequence(ITL_HIGHLIGHT_RESET));
      }

      if (active != span_count) {
        itl_char_buf_append_cstr(b, itl_color_sequence(spans[active].sgr));
      }

      open_span = active;
    }

    itl_visible_step(text + byte_offset, text_bytes - byte_offset,
                     &is_after_joiner, &step_bytes, &step_width);

    if (step_width > 0 && drawn + step_width > text_width) {
      break;
    }

    itl_char_buf_append_visible_step(b, text + byte_offset, step_bytes);

    byte_offset += step_bytes;
    codepoint_index += 1;
    drawn += step_width;
  }

  if (open_span != span_count) {
    itl_char_buf_append_cstr(b, itl_color_sequence(ITL_HIGHLIGHT_RESET));
  }

  if (text_width < width) {
    itl_char_buf_append_cstr(b, ITL_MENU_CUT_MARK);
    drawn += ITL_MENU_CUT_MARK_WIDTH;
  }

  if (!should_pad) {
    return;
  }

  if (drawn < width) {
    itl_char_buf_append_spaces(b, width - drawn);
  }
}

/* A candidate ending in a path separator is a directory, and the menu draws
   it in the directory color of ls. */
ITL_DEF bool
itl_menu_is_directory_name(const char *name)
{
  size_t name_bytes = strlen(name);

  return name_bytes > 0 &&
         itl_byte_is_path_separator((uint8_t) name[name_bytes - 1]);
}

/* Draw one candidate. The name keeps a fixed column when a description follows
   it. Every description starts at the same offset, and a row without one ends
   right after the name. The selected row reverses only the displayed entry.
   A source that asked for highlighting has its entries colored by the host. The
   selected row stays plain. Reverse video already marks it, and the ghost
   preview shows it colored on the line above. */
ITL_DEF void
itl_menu_append_row(itl_char_buf_t *b,
                    const char     *name,
                    const char     *desc,
                    size_t          name_width,
                    size_t          desc_width,
                    bool            is_selected,
                    bool            should_highlight)
{
  bool has_description = desc != NULL && desc[0] != '\0' && desc_width > 0;
  bool was_name_drawn  = false;

  if (is_selected) {
    if (itl_g_menu_prefix_width == ITL_MENU_ROW_PREFIX_WIDTH) {
      itl_char_buf_append_cstr(b, ITL_MENU_SELECTED_MARGIN);
    }
    itl_char_buf_append_cstr(b, itl_menu_selected_sgr());
    if (itl_g_menu_prefix_width > 0) {
      itl_char_buf_append_cstr(b, itl_menu_selected_inner_margin());
    }
  } else {
    itl_char_buf_append_cstr(b, itl_menu_row_prefix());
  }

  if (should_highlight && !is_selected && itl_should_run_highlight()) {
    tl_highlight_span name_spans[ITL_HIGHLIGHT_MAX_SPANS];
    tl_highlight      hl;

    hl.spans         = name_spans;
    hl.count         = 0;
    hl.capacity      = ITL_HIGHLIGHT_MAX_SPANS;
    hl.cursor        = TL_HIGHLIGHT_NO_CURSOR;
    hl.visible_start = 0;
    hl.visible_end   = (size_t) -1;

    if (itl_g_highlight_callback(name, &hl)) {
      size_t span_count = hl.count < ITL_HIGHLIGHT_MAX_SPANS
                              ? hl.count
                              : ITL_HIGHLIGHT_MAX_SPANS;

      itl_menu_append_colored_cell(b, name, name_width, name_spans, span_count,
                                   has_description);
      was_name_drawn = true;
    }
  }

  if (!was_name_drawn && !is_selected && itl_g_colors_enabled &&
      itl_menu_is_directory_name(name))
  {
    tl_highlight_span directory_span = {0, SIZE_MAX, itl_menu_directory_sgr()};

    itl_menu_append_colored_cell(b, name, name_width, &directory_span, 1,
                                 has_description);
    was_name_drawn = true;
  }

  if (!was_name_drawn) {
    itl_menu_append_cell(b, name, name_width, has_description);
  }

  if (has_description) {
    itl_char_buf_append_byte(b, ' ');
    if (!is_selected) {
      itl_char_buf_append_cstr(b, itl_color_sequence(ITL_MENU_DESCRIPTION_SGR));
    }

    itl_menu_append_cell(b, desc, desc_width, false);

    if (!is_selected) {
      itl_char_buf_append_cstr(b, itl_color_sequence(ITL_HIGHLIGHT_RESET));
    }
  }

  if (is_selected) {
    itl_char_buf_append_cstr(b, itl_menu_selected_inner_margin());
    itl_char_buf_append_cstr(b, ITL_HIGHLIGHT_RESET);
  }
}

/* Format the count shown while part of the list is out of view. */
ITL_DEF size_t
itl_menu_format_summary(
    char *text, size_t capacity, size_t first, size_t last, size_t count)
{
  itl_char_buf_t summary = {text, 0, capacity};

  itl_char_buf_append_cstr(&summary, "showing ");
  itl_char_buf_append_size_t(&summary, first);
  itl_char_buf_append_byte(&summary, '-');
  itl_char_buf_append_size_t(&summary, last);
  itl_char_buf_append_cstr(&summary, " of ");
  itl_char_buf_append_size_t(&summary, count);
  itl_char_buf_append_byte(&summary, '\0');
  return summary.size - 1;
}

/* Draw the dimmed row that stands in for an empty list. The text is cut at the
   row width and never wraps. */
ITL_DEF void
itl_menu_append_dimmed_row(itl_char_buf_t *b, const char *text, size_t width)
{
  itl_char_buf_append_cstr(b, itl_menu_row_prefix());
  itl_char_buf_append_cstr(b, itl_color_sequence(ITL_MENU_DESCRIPTION_SGR));
  itl_menu_append_cell(b, text, width, false);
  itl_char_buf_append_cstr(b, itl_color_sequence(ITL_HIGHLIGHT_RESET));
}

/* Picker rows use the native menu palette and clipping, but belong to the
   minibuffer's hint area so resizing and erasing follow the editor frame. */
ITL_DEF bool
itl_picker_append_row(itl_char_buf_t *row,
                      const char     *text,
                      const char     *sgr,
                      size_t          width,
                      bool            is_candidate,
                      bool            is_selected)
{
  bool has_padding = is_candidate && width > 2 * ITL_MENU_SELECTED_MARGIN_WIDTH;

  ITL_CHAR_BUF_CLEAR(row);
  if (itl_g_hint_next_rows > 0) itl_char_buf_append_byte(row, '\n');
  itl_char_buf_append_spaces(row, itl_g_picker_anchor);
  itl_char_buf_append_cstr(row, sgr);
  if (has_padding) {
    itl_char_buf_append_cstr(row, is_selected ? itl_menu_selected_inner_margin()
                                               : ITL_MENU_SELECTED_MARGIN);
    width -= 2 * ITL_MENU_SELECTED_MARGIN_WIDTH;
  }
  itl_menu_append_colored_cell(row, text, width, NULL, 0, false);
  if (has_padding && is_selected) {
    itl_char_buf_append_cstr(row, itl_menu_selected_inner_margin());
  }
  if (*sgr != '\0') itl_char_buf_append_cstr(row, ITL_HIGHLIGHT_RESET);
  if (row->size >= sizeof(itl_g_hint_next) - itl_g_hint_next_len) return false;
  memcpy(itl_g_hint_next + itl_g_hint_next_len, row->data, row->size);
  itl_g_hint_next_len += row->size;
  ++itl_g_hint_next_rows;
  return true;
}

ITL_DEF void
itl_picker_append_query_row(itl_char_buf_t *row, size_t width)
{
  const itl_string_t *query = itl_g_picker_footer_query;
  tl_highlight_span input =
      itl_minibuffer_input_span(itl_g_picker_color_start, query->length);
  size_t column = 0;

  ITL_CHAR_BUF_CLEAR(row);
  if (itl_g_hint_next_rows > 0) itl_char_buf_append_byte(row, '\n');
  itl_g_picker_footer_column = 0;

  for (size_t i = 0; i < query->length; ++i) {
    size_t char_width = itl_line_char_width(query->chars, i);

    if (column + char_width > width) break;
    if (i == input.start) itl_char_buf_append_cstr(row, input.sgr);
    itl_char_buf_append_line_char(row, query->chars[i]);
    column += char_width;
    if (i < itl_g_picker_footer_caret) itl_g_picker_footer_column = column;
  }

  itl_char_buf_append_cstr(row, itl_color_sequence(ITL_HIGHLIGHT_RESET));
  if (itl_g_picker_footer_caret == query->length &&
      column + itl_g_ghost_width <= width && itl_g_ghost_len != 0)
  {
    itl_char_buf_append_cstr(row, itl_color_sequence(ITL_DIM_SGR));
    itl_char_buf_append_visible(row, itl_g_ghost, itl_g_ghost_len,
                                itl_g_ghost_width, false);
    itl_char_buf_append_cstr(row, itl_color_sequence(ITL_HIGHLIGHT_RESET));
  }

  if (row->size < sizeof(itl_g_hint_next) - itl_g_hint_next_len) {
    memcpy(itl_g_hint_next + itl_g_hint_next_len, row->data, row->size);
    itl_g_hint_next_len += row->size;
    itl_g_picker_footer_row = ++itl_g_hint_next_rows;
  }
}

ITL_DEF void
itl_picker_layout(size_t cols, size_t row_budget)
{
  const tl_completion *paths    = itl_g_minibuffer_paths;
  size_t               selected = itl_g_minibuffer_path_selected;
  size_t               width =
      cols > itl_g_picker_anchor + 1 ? cols - itl_g_picker_anchor - 1 : 0;
  /* Hint composition runs outside the loop that discards offscreen text. */
  itl_char_buf_t *row = &itl_g_view_discard;
  size_t          end, index;
  bool            show_help, show_summary;
  char            count[sizeof("showing - of ") + 9 * sizeof(size_t)];

  size_t available_rows = row_budget;
  bool   has_query = itl_g_picker_footer_query != NULL;

  itl_g_picker_footer_row = 0;
  itl_g_picker_header_rows = itl_g_picker_candidate_rows = 0;
  row_budget = ITL_MIN(row_budget, itl_picker_max_rows());
  if (width == 0 || row_budget == 0) {
    return;
  }

  if (has_query) --row_budget;

  show_help = row_budget >= 3;
  row_budget -= show_help;
  show_summary = row_budget >= 2 &&
                 (paths->has_more_paths ||
                  paths->count > ITL_MIN(row_budget,
                                         (size_t) ITL_PICKER_MAX_CANDIDATES));
  row_budget -= show_summary;
  row_budget = ITL_MIN(row_budget, (size_t) ITL_PICKER_MAX_CANDIDATES);

  if (row_budget != 0 && paths->count != 0) {
    itl_g_picker_window_start = itl_menu_window_start(
        paths->count, selected, itl_g_picker_window_start, row_budget);
    end = itl_g_picker_window_start +
          ITL_MIN(row_budget, paths->count - itl_g_picker_window_start);
  } else {
    itl_g_picker_window_start = 0;
    end                       = 0;
  }

  if (show_help) {
    itl_picker_append_row(row, itl_g_minibuffer_hint,
                          itl_color_sequence(ITL_DIM_SGR), width, false, false);
  }
  if (has_query) {
    itl_picker_append_query_row(row, width);
  }
  itl_g_picker_header_rows = itl_g_hint_next_rows;

  for (index = itl_g_picker_window_start; index < end; ++index) {
    const char *name        = itl_picker_row_name(paths, index);
    bool        is_selected = index == selected;
    const char *sgr         = is_selected ? itl_menu_selected_sgr()
                              : itl_menu_is_directory_name(name)
                                  ? itl_color_sequence(itl_menu_directory_sgr())
                                  : "";

    /* A long row may not fit the hint buffer. Only the contiguous prefix of
       rows actually drawn has the one-row-per-candidate mouse mapping. */
    if (itl_picker_append_row(row, name, sgr, width, true, is_selected) &&
        index - itl_g_picker_window_start == itl_g_picker_candidate_rows)
      ++itl_g_picker_candidate_rows;
  }

  if (row_budget != 0 && paths->count == 0 && !show_summary) {
    const char *empty = paths->has_more_paths ? "searching..." : "no matches";

    itl_picker_append_row(row, empty, itl_color_sequence(ITL_DIM_SGR), width,
                          false, false);
  }

  if (show_summary) {
    const char *summary = "searching...";
    if (!paths->has_more_paths) {
      itl_menu_format_summary(count, sizeof(count),
                              itl_g_picker_window_start + 1, index,
                              paths->count);

      summary = count;
    }
    itl_picker_append_row(row, summary, itl_color_sequence(ITL_DIM_SGR), width,
                          false, false);
  }

  /* Empty rows are part of the bottom-aligned footer. Each owns only its
     line: a clear-to-end-of-screen here would erase other cached rows. */
  if (itl_g_open_file_callback != NULL && itl_g_full_screen &&
      itl_g_hint_next_rows != 0) {
    size_t prefix = available_rows - itl_g_hint_next_rows;
    if (prefix != 0 && prefix < sizeof(itl_g_hint_next) - itl_g_hint_next_len) {
      memmove(itl_g_hint_next + prefix, itl_g_hint_next, itl_g_hint_next_len);
      memset(itl_g_hint_next, '\n', prefix);
      itl_g_hint_next_len += prefix;
      itl_g_hint_next_rows += prefix;
      if (itl_g_picker_footer_row != 0) itl_g_picker_footer_row += prefix;
    }
  }
  itl_g_hint_next[itl_g_hint_next_len] = '\0';
}

/* Park the caret on the column the rows start at. The leftmost column is where
   every row break already lands. */
ITL_DEF void
itl_menu_move_to_anchor(itl_char_buf_t *b, size_t anchor)
{
  if (anchor > 0) {
    ITL_TTY_MOVE_TO_COLUMN(b, anchor + 1);
  }
}

/* Append the leading part of text that fits in width columns, ending in an
   ellipsis when something was cut. */
ITL_DEF void
itl_menu_append_elided(itl_char_buf_t *b,
                       const char     *text,
                       size_t          length,
                       size_t          width)
{
  size_t keep = itl_menu_cell_text_width(text, length, width);
  itl_char_buf_append_visible(b, text, length, keep, false);

  if (keep < width) {
    itl_char_buf_append_cstr(b, "...");
  }
}

/* Lay the help text out over rows of at most width columns, and draw it when b
   is not null. The phrase for the active source and the keys it answers form
   one list of items split at the item separator, and a row breaks only
   between two items. Every row opens with the row prefix, carries the dim of
   every other secondary text, and starts at the anchor column. An item wider
   than a row is cut and ends in an ellipsis. Items past max_rows are dropped.
   Returns the rows the text takes. */
ITL_DEF size_t
itl_menu_layout_help(itl_char_buf_t *b,
                     const char     *title,
                     const char     *keys,
                     size_t          width,
                     size_t          anchor,
                     size_t          max_rows)
{
  const char *parts[2];
  size_t      part_count = keys != NULL ? 2 : 1;
  size_t      rows       = 0;
  size_t      used       = 0;
  size_t      part;
  bool        is_full = false;

  parts[0] = title;
  parts[1] = keys;

  if (width == 0 || max_rows == 0) {
    return 0;
  }

  for (part = 0; part < part_count && !is_full; ++part) {
    const char *item = parts[part];

    while (*item != '\0') {
      const char *separator = strstr(item, ITL_MENU_TITLE_SEPARATOR);
      size_t      length =
          separator != NULL ? (size_t) (separator - item) : strlen(item);
      bool   has_next    = separator != NULL || part + 1 < part_count;
      size_t item_width  = itl_visible_width(item, length) + (has_next ? 1 : 0);
      bool   is_row_open = rows > 0 && used > 0;
      size_t cut;

      if (is_row_open && used + 1 + item_width > width) {
        is_row_open = false;
      }

      if (!is_row_open) {
        if (rows >= max_rows) {
          is_full = true;
          break;
        }
        if (b != NULL) {
          if (rows > 0) {
            itl_char_buf_append_cstr(b,
                                     itl_color_sequence(ITL_HIGHLIGHT_RESET));
            itl_char_buf_append_cstr(b, ITL_LF);
            itl_menu_move_to_anchor(b, anchor);
          }
          itl_char_buf_append_cstr(b, itl_menu_row_prefix());
          itl_char_buf_append_cstr(
              b, itl_color_sequence(ITL_MENU_DESCRIPTION_SGR));
        }
        rows += 1;
        used = 0;
      } else {
        if (b != NULL) {
          itl_char_buf_append_byte(b, ' ');
        }
        used += 1;
      }

      cut = item_width > width ? width : item_width;
      if (b != NULL) {
        if (item_width > width) {
          itl_menu_append_elided(b, item, length, cut);
        } else {
          itl_char_buf_append_visible(b, item, length, width, false);
          if (has_next) {
            itl_char_buf_append_byte(b, ',');
          }
        }
      }
      used += cut;

      item = separator != NULL ? separator + ITL_MENU_TITLE_SEPARATOR_WIDTH
                               : item + length;
    }
  }

  if (b != NULL && rows > 0) {
    itl_char_buf_append_cstr(b, itl_color_sequence(ITL_HIGHLIGHT_RESET));
  }

  return rows;
}

/* Step to the first row below the input block and clear everything under it,
   the same accounting tl_emit_newlines uses. Returns the rows stepped over so
   the caller can walk back up to the caret. */
ITL_DEF size_t
itl_menu_open_area(itl_char_buf_t *b)
{
  size_t move_down = itl_g_le_prev_total_rows - (itl_g_le_prev_cursor_row - 1);
  size_t i;

  for (i = 0; i < move_down; ++i) {
    itl_char_buf_append_cstr(b, ITL_LF);
  }
  ITL_TTY_MOVE_TO_COLUMN(b, 1);
  ITL_TTY_CLEAR_BELOW(b);

  return move_down;
}

/* The full-screen counterparts of itl_menu_open_area and itl_menu_close_area.
   The menu rows start on the row under the caret, or row_count rows above it,
   and nothing under them is cleared. */
ITL_DEF void
itl_menu_open_overlay(itl_char_buf_t *b, size_t row_count)
{
  if (itl_g_menu_is_above) {
    if (row_count > 0) {
      ITL_TTY_MOVE_UP(b, row_count);
    }
  } else {
    ITL_TTY_MOVE_DOWN(b, 1);
  }
  ITL_TTY_MOVE_TO_COLUMN(b, 1);
}

ITL_DEF void
itl_menu_close_overlay(itl_char_buf_t *b, size_t row_count, size_t drawn_rows)
{
  if (itl_g_menu_is_above) {
    ITL_TTY_MOVE_DOWN(b, row_count - drawn_rows + 1);
  } else {
    ITL_TTY_MOVE_UP(b, drawn_rows > 0 ? drawn_rows : 1);
  }
  ITL_TTY_MOVE_TO_COLUMN(b, itl_g_le_prev_cursor_col + 1);
  ITL_TTY_SHOW_CURSOR(b);
  ITL_CHAR_BUF_DUMP(b);
  ITL_CHAR_BUF_CLEAR(b);
}

/* Park the caret back on the input line after the menu rows were written. */
ITL_DEF void
itl_menu_close_area(itl_char_buf_t *b, size_t rows_below)
{
  if (rows_below > 0) {
    ITL_TTY_MOVE_UP(b, rows_below);
  }
  ITL_TTY_MOVE_TO_COLUMN(b, itl_g_le_prev_cursor_col + 1);
  ITL_TTY_SHOW_CURSOR(b);
  ITL_CHAR_BUF_DUMP(b);
  ITL_CHAR_BUF_CLEAR(b);
}

ITL_DEF const char *
itl_menu_candidate_name(const tl_completion *result, size_t row)
{
  if (result->path_row_name != NULL) return result->path_row_name(row);
  return result->candidates[row];
}

ITL_DEF size_t
itl_menu_name_width_of(const tl_completion *result,
                       bool                 is_history,
                       size_t               first,
                       size_t               count)
{
  char   display_name_storage[ITL_STRING_MAX_LEN + 1];
  size_t widest = 0;
  size_t i;

  for (i = first; i - first < count; ++i) {
    const char *name = itl_menu_candidate_name(result, i);
    if (name == NULL) continue;
    size_t width;

    if (is_history) {
      size_t line;

      for (line = 1; line <= ITL_HISTORY_MENU_MAX_LINES; ++line) {
        const char *end   = strchr(name, '\n');
        size_t      bytes = end != NULL ? (size_t) (end - name) : strlen(name);

        width = itl_visible_width(name, bytes);
        if (end != NULL && line == ITL_HISTORY_MENU_MAX_LINES) {
          width += ITL_MENU_CUT_MARK_WIDTH;
        }
        widest = ITL_MAX(widest, width);
        if (end == NULL) break;
        name = end + 1;
      }
      continue;
    }

    name  = itl_menu_display_name(name, display_name_storage,
                                  sizeof(display_name_storage));
    width = itl_visible_width(name, strlen(name));

    if (width > widest) {
      widest = width;
    }
  }

  return widest;
}

ITL_DEF size_t
itl_menu_name_width(const tl_completion *result, bool is_history)
{
  return itl_menu_name_width_of(result, is_history, 0, result->count);
}

/* The display column, counted from zero, of the token being completed. The menu
   loop sets it. A draw moves the row prefix left of it so the candidate text
   sits under the token, and uses it only when the whole menu fits to its right.
   It falls back to the leftmost column when it does not. */
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_menu_anchor_column = 0;

/* The display column where the codepoint at index token_start of the line
   begins, wrapped the way the renderer wraps the line. */
ITL_DEF size_t
itl_menu_anchor_column_of(const itl_le_t *le, size_t token_start)
{
  size_t cols   = itl_g_tty_prev_cols > 0 ? itl_g_tty_prev_cols : 80;
  size_t indent = ITL_LE_INDENT(le, cols);
  size_t row    = 0;
  size_t col    = itl_le_prompt_indent(le, cols);

  if (token_start > le->line->length) {
    token_start = le->line->length;
  }
  itl_wrap_walk_range(le->line, 0, token_start, cols, indent, &row, &col);

  return col;
}

/* The row prefix narrows only while the last row of the prompt is narrower
   than it, so the entries stay under a token near the left edge. */
ITL_DEF size_t
itl_menu_prefix_width_for(const itl_le_t *le)
{
  if (le->prompt_width >= ITL_MENU_ROW_PREFIX_WIDTH) {
    return ITL_MENU_ROW_PREFIX_WIDTH;
  }

  return ITL_MIN(itl_g_menu_anchor_column, ITL_MENU_ROW_PREFIX_WIDTH);
}

/* Where the shell word under the cursor starts, the place the token of a
   gather usually starts, so a loading frame drawn before the gather sits where
   the menu will. */
ITL_DEF size_t
itl_le_shell_word_start(const itl_le_t *le)
{
  size_t i = le->cursor_position;

  while (i > 0) {
    const itl_utf8_t *ch = &le->line->chars[i - 1];
    if (ch->size == 1 && strchr(" \t;|&<>()", ch->bytes[0]) != NULL) {
      break;
    }
    i -= 1;
  }

  return i;
}

/* Where the rows of a menu start and how wide they are. The rows start under
   the token when the whole row fits to its right, the prefix, the widest name,
   the widest description and the gap before it included, and no item of the
   help text would be cut there; the help text then wraps under the token.
   Otherwise the rows start at the leftmost column, and a description too wide
   for the terminal is cut there. */
typedef struct itl_menu_geometry
{
  size_t anchor;
  size_t row_cols;
  size_t text_width;
  size_t name_width;
  size_t desc_width;
  size_t box_cols;
} itl_menu_geometry;

/* The widest item of the help text, its trailing comma included. A row narrower
   than that would cut the item. */
ITL_DEF size_t
itl_menu_widest_help_item(const char *title, const char *keys)
{
  const char *parts[2];
  size_t      part_count = keys != NULL ? 2 : 1;
  size_t      widest     = 0;
  size_t      part;

  parts[0] = title;
  parts[1] = keys;

  if (title == NULL) {
    return 0;
  }

  for (part = 0; part < part_count; ++part) {
    const char *item = parts[part];

    while (*item != '\0') {
      const char *separator = strstr(item, ITL_MENU_TITLE_SEPARATOR);
      size_t      length =
          separator != NULL ? (size_t) (separator - item) : strlen(item);
      bool   has_next = separator != NULL || part + 1 < part_count;
      size_t width    = itl_visible_width(item, length) + (has_next ? 1 : 0);

      if (width > widest) {
        widest = width;
      }

      item = separator != NULL ? separator + ITL_MENU_TITLE_SEPARATOR_WIDTH
                               : item + length;
    }
  }

  return widest;
}

ITL_DEF itl_menu_geometry
itl_menu_geometry_of(const tl_completion *result,
                     size_t               name_width,
                     const char          *empty_text,
                     const char          *help_title,
                     const char          *help_keys)
{
  itl_menu_geometry geometry;
  size_t tty_cols  = itl_g_tty_prev_cols > 0 ? itl_g_tty_prev_cols : 80;
  size_t full_cols = tty_cols > 1 ? tty_cols - 1 : 1;
  size_t anchor    = itl_g_menu_anchor_column >= itl_g_menu_prefix_width
                         ? itl_g_menu_anchor_column - itl_g_menu_prefix_width
                         : 0;
  size_t widest_desc =
      result->count == 0 ? 0 : itl_menu_description_width(result);
  size_t needed_cols = itl_g_menu_prefix_width;
  size_t help_cols   = itl_g_menu_prefix_width +
                       itl_menu_widest_help_item(help_title, help_keys);
  size_t empty_width = result->count == 0
                           ? itl_visible_width(empty_text, strlen(empty_text))
                           : 0;

  if (result->is_path_search) {
    /* Match widths change as results arrive; only the help and empty message
       decide whether the fuzzy menu fits under the token. */
    needed_cols += sizeof(ITL_MENU_EMPTY_TEXT) - 1;
  } else if (result->count == 0) {
    needed_cols += empty_width;
  } else {
    needed_cols += name_width + ITL_MENU_SELECTED_MARGIN_WIDTH;
    if (widest_desc > 0) {
      needed_cols += 1 + widest_desc;
    }
  }

  if (help_cols > needed_cols) {
    needed_cols = help_cols;
  }

  if (anchor + needed_cols > full_cols) {
    anchor = 0;
  }

  geometry.anchor     = anchor;
  geometry.row_cols   = full_cols - anchor;
  geometry.text_width = geometry.row_cols > itl_g_menu_prefix_width
                            ? geometry.row_cols - itl_g_menu_prefix_width
                            : 1;

  if (name_width + itl_g_menu_prefix_width + ITL_MENU_SELECTED_MARGIN_WIDTH >=
      geometry.row_cols)
  {
    name_width = geometry.row_cols > itl_g_menu_prefix_width +
                                         ITL_MENU_SELECTED_MARGIN_WIDTH
                     ? geometry.row_cols - itl_g_menu_prefix_width -
                           ITL_MENU_SELECTED_MARGIN_WIDTH
                     : 1;
  }
  geometry.name_width = name_width;
  geometry.desc_width =
      geometry.row_cols > itl_g_menu_prefix_width + name_width + 1 +
                              ITL_MENU_SELECTED_MARGIN_WIDTH
          ? geometry.row_cols - itl_g_menu_prefix_width - name_width - 1 -
                ITL_MENU_SELECTED_MARGIN_WIDTH
          : 0;
  geometry.box_cols = itl_g_menu_prefix_width + 2 +
                      (result->count == 0 ? empty_width : name_width);
  if (widest_desc > 0 && geometry.desc_width > 0) {
    geometry.box_cols += 1 + ITL_MIN(widest_desc, geometry.desc_width);
  }

  return geometry;
}

/* Divide the rows under the input block for a list about to be drawn. The help
   text wraps at the width the rows will have, so its row count follows the
   anchor the same fit rule picks for the draw. */
ITL_DEF itl_menu_layout
itl_menu_measure_for(const itl_menu_geometry *geometry,
                     size_t                   tty_rows,
                     const char              *help_title,
                     const char              *help_keys)
{
  size_t help_rows = 0;

  if (help_title != NULL) {
    help_rows =
        itl_menu_layout_help(NULL, help_title, help_keys, geometry->text_width,
                             geometry->anchor, tty_rows);
  }

  return itl_menu_measure(tty_rows, help_rows);
}

/* Paint width columns of spaces from the anchor column and return there, so a
   full-screen menu row hides the input under it. width is cut at row_cols. */
ITL_DEF void
itl_menu_paint_box_row(itl_char_buf_t *b,
                       size_t          anchor,
                       size_t          width,
                       size_t          row_cols)
{
  if (!itl_g_full_screen) {
    return;
  }
  itl_char_buf_append_spaces(b, width < row_cols ? width : row_cols);
  ITL_TTY_MOVE_TO_COLUMN(b, anchor + 1);
}

ITL_DEF void
itl_menu_begin_row(itl_char_buf_t *b,
                   size_t          anchor,
                   size_t          width,
                   size_t          row_cols,
                   bool            should_start_next_row)
{
  if (should_start_next_row) {
    itl_char_buf_append_cstr(b, ITL_LF);
    itl_menu_move_to_anchor(b, anchor);
  }
  itl_menu_paint_box_row(b, anchor, width, row_cols);
}

/* Repaint the menu rows under the input block. The rows are written from the
   first row below the block downward, and the caret returns to the line. The
   editor's own render path never sees them. The layout owns which rows exist,
   and a help_title of null drops the help rows the layout granted. The help
   text wraps onto as many rows as the layout granted. An empty list draws the
   row that says so in place of the candidates. A layout with no candidate row
   leaves the screen untouched. */
ITL_DEF size_t
itl_menu_draw(const tl_completion     *result,
              size_t                   selected,
              size_t                   window_start,
              itl_menu_layout          layout,
              const char              *help_title,
              const char              *help_keys,
              bool                     should_highlight,
              bool                     is_history,
              const itl_menu_geometry *geometry,
              const char              *empty_text)
{
  char name_storage[ITL_STRING_MAX_LEN + ITL_MENU_CUT_MARK_WIDTH + 1];
  char preview_summary[sizeof("previewing  out of ") + 6 * sizeof(size_t)];
  char count_text[sizeof("showing - of ") + 9 * sizeof(size_t)];
  itl_char_buf_t *b          = &itl_g_char_buffer;
  size_t          anchor     = geometry->anchor;
  size_t          text_width = geometry->text_width;
  size_t          row_cols   = geometry->row_cols;
  size_t          window_end;
  size_t          body_row_count;
  size_t          drawn_rows   = 0;
  size_t          overlay_rows = 0;
  size_t          box_cols     = geometry->box_cols;
  size_t          move_down;
  size_t          i;
  size_t          detail_column;
  size_t          detail_width   = 0;
  const char     *detail         = NULL;
  const char     *detail_heading = NULL;
  const char     *detail_footer  = NULL;
  bool            has_count_row;
  const char     *detail_marker       = NULL;
  size_t          detail_overflow_row = (size_t) -1;
  size_t          detail_summary_row  = (size_t) -1;
  int             is_file_description = 0;

  if (layout.candidate_rows == 0) {
    if (itl_g_menu_mouse_is_active) itl_mouse_forget_frame();
    return window_start;
  }

  itl_frame_batch_begin();

  if (is_history) {
    size_t available =
        ITL_MIN(layout.body_rows + layout.has_count_row + layout.help_row_count,
                ITL_MENU_MAX_ROWS);

    if (layout.candidate_rows < available && result->count <= available) {
      size_t rows = 0;

      for (i = 0; i < result->count && rows <= available; ++i) {
        rows += itl_history_menu_row_count(result->candidates[i]);
      }

      if (rows > layout.candidate_rows && rows <= available) {
        if (rows > layout.body_rows + layout.has_count_row) {
          layout.help_row_count = 0;
        }
        layout.candidate_rows = rows;
        window_start          = 0;
      }
    }

    window_end =
        itl_history_menu_window(result, selected, layout.candidate_rows,
                                &window_start, &body_row_count);
  } else {
    window_start = itl_menu_window_start(result->count, selected, window_start,
                                         layout.candidate_rows);
    window_end   = ITL_MIN(window_start + layout.candidate_rows, result->count);
    body_row_count = window_end - window_start;
  }
  bool has_fixed_rows     = result->is_path_search;
  bool has_loading_footer = result->has_more_paths && layout.has_count_row &&
                            (has_fixed_rows || result->count > 0);
  has_count_row = !has_loading_footer && layout.has_count_row &&
                  (window_start > 0 || window_end < result->count);
  if (!is_history && !has_fixed_rows && has_count_row) ++body_row_count;
  detail_column = anchor + box_cols + ITL_MENU_SELECTED_MARGIN_WIDTH;
  if (has_count_row) {
    size_t count_width =
        itl_menu_format_summary(count_text, sizeof(count_text),
                                window_start + 1, window_end, result->count);
    size_t count_edge = anchor + itl_g_menu_prefix_width + count_width + 1;

    if (count_edge + 20 <= anchor + row_cols) {
      detail_column = ITL_MAX(detail_column, count_edge);
    }
  }

  if (!is_history && result->preview != NULL && selected >= window_start &&
      selected < window_end && detail_column + 20 <= anchor + row_cols)
  {
    size_t entry_row_count = 0;
    size_t entry_count     = 0;
    size_t available       = layout.body_rows + layout.has_count_row;

    detail_width = anchor + row_cols - detail_column;
    detail       = result->preview(
        result->candidates[selected],
        result->detail_keys != NULL ? result->detail_keys[selected] : NULL,
        &detail_heading, &detail_footer, &detail_marker, &entry_row_count,
        &entry_count, &is_file_description);
    size_t heading_rows = detail_heading != NULL ? 1 : 0;
    available -= heading_rows;
    if (entry_row_count > 0) {
      size_t shown = ITL_MIN(entry_row_count, available);
      size_t preview_rows;

      if (shown < entry_count && available > 1) {
        size_t         summary_shown = ITL_MIN(shown, available - 1);
        itl_char_buf_t summary = {preview_summary, 0, sizeof(preview_summary)};

        itl_char_buf_append_cstr(&summary, "previewing ");
        itl_char_buf_append_size_t(&summary, summary_shown);
        itl_char_buf_append_cstr(&summary, " out of ");
        itl_char_buf_append_size_t(&summary, entry_count);
        if (summary.size <= detail_width) {
          itl_char_buf_append_byte(&summary, '\0');
          shown              = summary_shown;
          detail_summary_row = window_start + heading_rows + shown;
        }
      }
      preview_rows        = shown + (detail_summary_row != (size_t) -1);
      detail_overflow_row = window_start + heading_rows + shown;
      if (detail_footer != NULL && preview_rows < available) {
        ++preview_rows;
      } else {
        detail_footer = NULL;
      }
      body_row_count = ITL_MAX(body_row_count, heading_rows + preview_rows);
    } else if (detail_heading != NULL) {
      size_t detail_rows =
          (detail != NULL && *detail != '\0') || detail_marker != NULL;
      if (detail_footer != NULL && detail_rows < available) {
        ++detail_rows;
      } else {
        detail_footer = NULL;
      }
      if (available == 0) {
        detail        = NULL;
        detail_marker = NULL;
      }
      body_row_count = ITL_MAX(body_row_count,
                               heading_rows + ITL_MIN(detail_rows, available));
    } else if (detail_marker != NULL && detail_footer != NULL && available > 1)
    {
      body_row_count = ITL_MAX(body_row_count, 2);
    } else if (body_row_count < 2) {
      detail_footer = NULL;
    }
  }

  /* Every row is at least as wide as the title row. */
  if (layout.help_row_count > 0) {
    box_cols = ITL_MAX(
        box_cols, itl_g_menu_prefix_width +
                      itl_visible_width(help_title, strlen(help_title)) + 2);
  }

  /* A full-screen menu covers the input, so the input is drawn again first,
     which also takes away the rows of a longer menu drawn before. */
  if (itl_g_full_screen) {
    itl_g_tty_should_refresh_text = true;
    itl_le_tty_refresh(&itl_g_le);
    overlay_rows = layout.help_row_count;

    if (has_fixed_rows) {
      overlay_rows += layout.candidate_rows + layout.has_count_row + 1;
    } else {
      overlay_rows += result->count == 0 ? 1 : 0;
      overlay_rows += body_row_count + 1;
      overlay_rows += has_loading_footer;
      if (is_history && has_count_row) overlay_rows += 1;
    }
  }

  ITL_CHAR_BUF_CLEAR(b);
  ITL_TTY_HIDE_CURSOR(b);

  if (itl_g_full_screen) {
    itl_menu_open_overlay(b, overlay_rows);
    move_down = 0;
  } else {
    move_down = itl_menu_open_area(b);
  }

  itl_menu_move_to_anchor(b, anchor);

  if (layout.help_row_count > 0) {
    itl_menu_paint_box_row(b, anchor, box_cols, row_cols);
    drawn_rows += itl_menu_layout_help(b, help_title, help_keys, text_width,
                                       anchor, layout.help_row_count);
  }

  size_t first_body_row = drawn_rows;
  if (result->count == 0 && !(has_fixed_rows && has_loading_footer)) {
    itl_menu_begin_row(b, anchor, box_cols, row_cols, drawn_rows > 0);
    itl_menu_append_dimmed_row(b, empty_text, text_width);
    drawn_rows += 1;
  }

  size_t draw_end = is_history ? window_end : window_start + body_row_count;
  for (i = window_start; i < draw_end; ++i) {
    if (is_history) {
      const char *name = result->candidates[i];
      size_t      line_count =
          ITL_MIN(ITL_HISTORY_MENU_MAX_LINES, layout.candidate_rows);
      size_t line;

      for (line = 1; line <= line_count; ++line) {
        const char *end          = strchr(name, '\n');
        const char *display_name = name;

        if (end != NULL) {
          size_t bytes = (size_t) (end - name);

          memcpy(name_storage, name, bytes);
          if (line == ITL_HISTORY_MENU_MAX_LINES) {
            memcpy(name_storage + bytes, ITL_MENU_CUT_MARK,
                   ITL_MENU_CUT_MARK_WIDTH + 1);
          } else {
            name_storage[bytes] = '\0';
          }
          display_name = name_storage;
        }
        itl_menu_begin_row(b, anchor, box_cols, row_cols, drawn_rows > 0);
        itl_menu_append_row(b, display_name, NULL, geometry->name_width, 0,
                            i == selected, should_highlight);
        ++drawn_rows;
        if (end == NULL) break;
        name = end + 1;
      }
      continue;
    }

    if (i == detail_overflow_row) {
      detail = NULL;
    }

    bool has_body   = detail != NULL && *detail != '\0';
    bool is_heading = i == window_start && detail_heading != NULL;
    bool is_summary = i == detail_summary_row;
    bool is_footer =
        !is_heading && !is_summary && detail_footer != NULL &&
        ((!has_body && detail_marker == NULL) || i + 1 == draw_end);
    bool is_marker = !is_heading && !is_summary && !is_footer && !has_body &&
                     detail_marker != NULL;
    bool has_detail =
        is_heading || is_summary || is_footer || is_marker || has_body;

    itl_menu_begin_row(b, anchor, has_detail ? row_cols : box_cols, row_cols,
                       drawn_rows > 0);
    if (i < window_end) {
      const char *name = itl_menu_candidate_name(result, i);
      name = itl_menu_display_name(name != NULL ? name : "", name_storage,
                                   sizeof(name_storage));
      const char *desc =
          result->descriptions != NULL ? result->descriptions[i] : NULL;

      itl_menu_append_row(b, name, desc, geometry->name_width,
                          geometry->desc_width, i == selected,
                          should_highlight);
    } else if (has_count_row && i == window_end) {
      size_t count_width = has_detail ? detail_column - anchor - 1 : row_cols;

      itl_menu_append_dimmed_row(b, count_text,
                                 count_width > itl_g_menu_prefix_width
                                     ? count_width - itl_g_menu_prefix_width
                                     : 0);
    }
    if (has_detail) {
      if (is_summary) detail = preview_summary;
      if (is_footer) {
        detail        = detail_footer;
        detail_footer = NULL;
      }
      if (is_marker) {
        detail        = detail_marker;
        detail_marker = NULL;
      }

      const char *detail_row = is_heading ? detail_heading : detail;
      const char *line_end   = strchr(detail_row, '\n');
      size_t      length = line_end != NULL ? (size_t) (line_end - detail_row)
                                            : strlen(detail_row);
      bool        is_directory =
          !is_heading && length > 0 &&
          itl_byte_is_path_separator((uint8_t) detail_row[length - 1]);
      bool is_description = is_heading || (is_file_description && !is_footer &&
                                           !is_summary && !is_marker);

      ITL_TTY_MOVE_TO_COLUMN(b, detail_column + 1);
      if (is_footer || is_summary || is_marker) {
        if (is_marker) itl_char_buf_append_cstr(b, "\x1b[1m");
        itl_char_buf_append_cstr(b,
                                 itl_color_sequence(ITL_MENU_DESCRIPTION_SGR));
      } else if (is_description) {
        itl_char_buf_append_cstr(b, "\x1b[1m");
      } else if (is_directory) {
        itl_char_buf_append_cstr(b,
                                 itl_color_sequence(itl_menu_directory_sgr()));
      }
      if (is_summary) {
        itl_char_buf_append_bytes(b, detail_row, length);
      } else {
        itl_menu_append_elided(b, detail_row, length, detail_width);
      }
      if (is_directory || is_footer || is_summary || is_marker ||
          is_description)
      {
        itl_char_buf_append_cstr(b, itl_color_sequence(ITL_HIGHLIGHT_RESET));
      }
      if (!is_heading) detail = line_end != NULL ? line_end + 1 : NULL;
    }
    drawn_rows += 1;
  }

  if (is_history && has_count_row) {
    itl_menu_begin_row(b, anchor, box_cols, row_cols, drawn_rows > 0);
    itl_menu_append_dimmed_row(b, count_text, text_width);
    drawn_rows += 1;
  }

  if (has_fixed_rows) {
    while (drawn_rows - first_body_row < layout.candidate_rows) {
      itl_menu_begin_row(b, anchor, box_cols, row_cols, drawn_rows > 0);
      ++drawn_rows;
    }
    if (layout.has_count_row) {
      itl_menu_begin_row(b, anchor, box_cols, row_cols, true);
      if (has_loading_footer || has_count_row)
        itl_menu_append_dimmed_row(
            b, has_loading_footer ? ITL_MENU_LOADING_TEXT : count_text,
            text_width);
      ++drawn_rows;
    }
  } else if (has_loading_footer) {
    itl_menu_begin_row(b, anchor, box_cols, row_cols, true);
    itl_menu_append_dimmed_row(b, ITL_MENU_LOADING_TEXT, text_width);
    drawn_rows += 1;
  }

  if (itl_g_full_screen) {
    itl_menu_begin_row(b, anchor, box_cols, row_cols, true);
    drawn_rows += 1;
    itl_menu_close_overlay(b, overlay_rows, drawn_rows);
  } else {
    itl_menu_close_area(b, drawn_rows > 0 ? move_down + drawn_rows - 1
                                          : move_down);
    if (itl_g_menu_mouse_is_active)
      itl_mouse_frame((ptrdiff_t)(move_down + first_body_row), window_start,
                      window_end - window_start, anchor, ITL_MIN(box_cols, row_cols),
                      move_down + drawn_rows - 1);
  }
  itl_frame_batch_end();

  return window_start;
}

/* Wipe every row the menu drew and leave the caret on the input line. */
ITL_DEF void
itl_menu_erase(void)
{
  itl_char_buf_t *b = &itl_g_char_buffer;
  size_t          move_down;

  /* A full-screen menu covered the input, which is drawn again in its place.
   */
  if (itl_g_full_screen) {
    itl_g_tty_should_refresh_text = true;
    itl_le_tty_refresh(&itl_g_le);
    return;
  }
  ITL_CHAR_BUF_CLEAR(b);
  ITL_TTY_HIDE_CURSOR(b);
  move_down = itl_menu_open_area(b);
  itl_menu_close_area(b, move_down);
}

ITL_DEF bool
itl_refresh_after_wake(itl_le_t *le)
{
  itl_char_buf_t *wake_buf;

  if (itl_g_wake_callback == NULL || !itl_g_wake_callback(0)) {
    return false;
  }

  wake_buf = &itl_g_char_buffer;
  itl_le_tty_move_to_block_top(wake_buf);
  ITL_TTY_MOVE_TO_COLUMN(wake_buf, 1);
  ITL_TTY_CLEAR_BELOW(wake_buf);
  ITL_CHAR_BUF_DUMP(wake_buf);
  ITL_CHAR_BUF_CLEAR(wake_buf);
  (void) itl_frame_batch_write();
  itl_g_wake_callback(1);
  itl_g_tty_first_render = true;
  itl_le_invalidate_prev_frame();
  itl_g_tty_should_refresh_text = true;
  itl_le_tty_refresh(le);
  return true;
}

/* A handled key starts a new pause, so the idle hook is due a whole delay from
   now. */
ITL_DEF void
itl_idle_arm(void)
{
  itl_g_idle_due_ms = itl_g_idle_callback == NULL
                          ? 0
                          : itl_monotonic_ms() + (uint64_t) itl_g_idle_delay_ms;
}

/* The milliseconds from now until due_ms, zero when it has passed, capped at
   INT_MAX. */
ITL_DEF int
itl_ms_until(uint64_t due_ms)
{
  uint64_t now_ms = itl_monotonic_ms();

  if (now_ms >= due_ms) {
    return 0;
  }
  if (due_ms - now_ms > (uint64_t) INT_MAX) {
    return INT_MAX;
  }
  return (int) (due_ms - now_ms);
}

/* The wait the input loop may spend before the idle hook is due, or -1 when no
   call is due. */
ITL_DEF int
itl_idle_wait_ms(void)
{
  if (itl_g_idle_due_ms == 0 || itl_g_idle_callback == NULL) {
    return -1;
  }

  return itl_ms_until(itl_g_idle_due_ms);
}

/* The wait a caller that returns on a redraw may spend. A menu waits for the
   moment its gather is due, or -1 for a key alone while none is. Any other
   caller waits for the idle hook. */
ITL_DEF int
itl_wait_budget_ms(bool should_return_on_redraw)
{
  if (!should_return_on_redraw || itl_g_idle_is_load_poll) {
    return itl_idle_wait_ms();
  }
  if (itl_g_menu_due_ms == 0) {
    return -1;
  }

  return itl_ms_until(itl_g_menu_due_ms);
}

/* Call the idle hook once for the line as it stands. A refresh that asks only
   for the caret composes the hint again and turns into a text refresh only when
   the row changed, so an unchanged hint redraws nothing. */
ITL_DEF void
itl_idle_run(itl_le_t *le)
{
  bool was_serialized   = itl_g_serialized_line_ready;
  bool was_text_refresh = itl_g_tty_should_refresh_text;
  int  outcome;

  itl_g_idle_due_ms  = 0;
  itl_g_idle_outcome = 0;
  /* the hook runs between frames, where the line is the one the last frame
     drew. */
  if (!itl_g_tty_should_refresh_text) {
    itl_le_reuse_prev_render(le);
  }
  if (itl_g_idle_callback == NULL || !itl_le_serialize_line(le)) {
    itl_g_serialized_line_ready = was_serialized;
    return;
  }

  outcome =
      itl_g_idle_callback(itl_g_serialized_line, itl_le_cursor_byte_offset(le));
  itl_g_serialized_line_ready = was_serialized;
  itl_g_idle_outcome          = outcome;

  if ((outcome & TL_IDLE_AGAIN) != 0) {
    itl_g_idle_due_ms = itl_monotonic_ms() + (uint64_t) itl_g_idle_repeat_ms;
  }
  if (itl_g_idle_is_load_poll) {
    return;
  }
  if ((outcome & TL_IDLE_REFRESH) != 0) {
    itl_g_tty_should_refresh_text = false;
    itl_le_tty_refresh(le);
    itl_g_tty_should_refresh_text = was_text_refresh;
  }
}

typedef enum itl_wait_outcome
{
  ITL_WAIT_FAILED,
  ITL_WAIT_KEY,
  ITL_WAIT_REDRAW,
  ITL_WAIT_IDLE
} itl_wait_outcome;

/* Wait until a key is pending. A resize or a wake report redraws the line and
   the wait goes on, or when should_return_on_redraw is set the wait ends with
   ITL_WAIT_REDRAW so a menu can redraw its own rows. The idle hook runs when a
   pause reaches its delay, except for a caller that returns on a redraw. A
   pending gather polls the hook instead: it runs the hook when due even on a
   redraw return, and each call ends the wait with ITL_WAIT_IDLE. A menu that
   armed its gather ends the wait with ITL_WAIT_IDLE at that moment, and the
   idle hook is not called. */
ITL_DEF itl_wait_outcome
itl_le_wait_for_input(itl_le_t *le, bool should_return_on_redraw)
{
#if defined ITL_POSIX
  for (;;) {
    sigset_t previous_signals;
    bool     is_idle_due   = false;
    bool     is_menu_due   = false;
    bool     should_redraw = false;

    if (!itl_block_input_wake_signals(&previous_signals)) {
      return ITL_WAIT_FAILED;
    }

    for (;;) {
      int wait_result;

      if (itl_g_tty_changed_size && should_return_on_redraw) {
        should_redraw = true;
        break;
      }
      if (itl_g_tty_changed_size) {
        itl_g_tty_should_refresh_text = true;
        itl_le_tty_refresh(le);
      }
      if (itl_refresh_after_wake(le) && should_return_on_redraw) {
        should_redraw = true;
        break;
      }
      if (itl_input_is_pending()) {
        break;
      }
      wait_result = itl_wait_for_input_until(
          &previous_signals, itl_wait_budget_ms(should_return_on_redraw));
      if (wait_result < 0) {
        itl_restore_input_wake_signals(&previous_signals);
        return ITL_WAIT_FAILED;
      }
      if (wait_result == 0) {
        is_menu_due = should_return_on_redraw && !itl_g_idle_is_load_poll;
        is_idle_due = !is_menu_due;
        break;
      }
    }

    if (!itl_restore_input_wake_signals(&previous_signals)) {
      return ITL_WAIT_FAILED;
    }
    if (should_redraw) {
      return ITL_WAIT_REDRAW;
    }
    if (is_menu_due) {
      return ITL_WAIT_IDLE;
    }
    if (!is_idle_due) {
      if (itl_g_mouse_cpr_is_pending && itl_g_pushback_byte < 0 &&
          itl_g_key_queue_index == itl_g_key_queue_length) {
        uint8_t byte;
        int event = itl_read_input_event(&byte);
        if (event < 0) return ITL_WAIT_FAILED;
        if (event == 0) {
          /* A trailing reply can be the pending byte that made the last
             insertion defer its repaint. No key will follow to flush it. */
          if (itl_g_tty_did_skip_frame && !itl_input_is_pending()) {
            itl_le_prepare_full_frame();
            itl_le_tty_refresh(le);
          }
          continue;
        }
        itl_g_pushback_byte = byte;
      }
      return ITL_WAIT_KEY;
    }
    itl_idle_run(le);
    if (itl_g_idle_is_load_poll) {
      return ITL_WAIT_IDLE;
    }
  }
#else  /* ITL_POSIX */
  /* The console raises no resize signal, so the wait blocks on the input
     handle and polls the size on its timeout, redrawing live when it
     changes, as the POSIX branch above does. */
  for (;;) {
    if (itl_g_tty_changed_size) {
      if (should_return_on_redraw) {
        return ITL_WAIT_REDRAW;
      }
      itl_g_tty_should_refresh_text = true;
      itl_le_tty_refresh(le);
    }
    if (itl_input_is_pending()) {
      return ITL_WAIT_KEY;
    }
    if (itl_wait_for_input_until(itl_wait_budget_ms(should_return_on_redraw)) ==
        0)
    {
      if (should_return_on_redraw && !itl_g_idle_is_load_poll) {
        return ITL_WAIT_IDLE;
      }
      itl_idle_run(le);
      if (itl_g_idle_is_load_poll) {
        return ITL_WAIT_IDLE;
      }
    }
  }
#endif /* ITL_POSIX */
}

ITL_DEF bool
itl_le_wait_for_key(itl_le_t *le)
{
  return itl_le_wait_for_input(le, false) == ITL_WAIT_KEY;
}

/* Open a prefix and wait for the key that completes it. The hint rows name
   the prefix while the editor waits, and a key already pending is read at once
   without drawing it. The prefix is closed again before this returns, so the
   next frame drops its hint. Returns false on an error. */
ITL_DEF bool
itl_le_await_chord(itl_le_t *le, itl_prefix_kind kind, uint8_t key)
{
  bool is_ready;

  itl_g_prefix_kind = kind;
  itl_g_prefix_key  = key;

  if (!itl_input_is_pending()) {
    itl_g_tty_plain_append_pending = false;
    itl_g_tty_should_refresh_text  = true;
    itl_le_tty_refresh(le);
    itl_idle_arm();
  }
  is_ready = itl_le_wait_for_key(le);

  itl_g_prefix_kind = ITL_PREFIX_NONE;
  itl_g_prefix_key  = 0;

  return is_ready;
}

/* Refills the menu candidates for the line as it stands now, returning false
   when the source has nothing to offer, which leaves the result untouched. The
   menu takes one of these so a second list, such as history, drives the same
   loop the completion candidates do. */
typedef bool (*itl_menu_gather_fn)(itl_le_t *le, tl_completion *result);

/* Everything that separates one menu source from another. gather refills the
   list as the line changes. can_descend belongs to a list of paths and reopens
   the menu inside an accepted directory. should_regather_new_words belongs to
   a list whose meaning changes at word boundaries, and the source is asked
   again for the first byte of a word and for a byte that moves the token.
   should_show_loading belongs to a source whose gather may take noticeable
   time. should_submit_on_enter belongs to a list that only extends the line,
   and Enter then closes the menu and submits what the line already holds.
   should_highlight belongs to a list whose entries are whole commands, and
   the host colors them the way it colors the line. help_title labels the
   source on the first row and help_keys lists the keys it answers beside it.
   help_keys_full_screen lists them in the full-screen layout, where enter
   breaks the line instead of submitting it.
   should_anchor_to_token belongs to a list of replacements for a token, and
   the rows then start under the token instead of the leftmost column.
   should_keep_best_tier belongs to a completion host. Typing narrows a list
   the host marked as tier ranked by the same tiers, and any other list by
   prefix. */
typedef struct itl_menu_source
{
  itl_menu_gather_fn gather;
  bool               can_descend;
  bool               should_regather_new_words;
  bool               should_show_loading;
  bool               should_submit_on_enter;
  bool               should_highlight;
  bool               restore_on_escape;
  const char        *help_title;
  const char        *help_keys;
  const char        *help_keys_full_screen;
  bool               should_anchor_to_token;
  bool               should_keep_best_tier;
  bool               should_stay_open;
  bool               should_regather_on_edit;
  bool               should_show_history_lines;
} itl_menu_source;

/* The keys the menu of source lists beside its title in the current layout. */
ITL_DEF const char *
itl_menu_help_keys_of(const itl_menu_source *source)
{
  return itl_g_full_screen ? source->help_keys_full_screen : source->help_keys;
}

/* Read the key that ended the wait of a pending gather. It stays pending for
   the caller to type unless it is a lone escape or ctrl-c and the caller
   closes quietly, which consumes it. */
ITL_DEF void
itl_complete_take_key(bool should_consume_close_key)
{
  uint8_t byte;

  if (!ITL_READ_BYTE(&byte)) {
    return;
  }
  if (should_consume_close_key &&
      (byte == 3 ||
       (byte == 27 && itl_g_key_queue_index == itl_g_key_queue_length)))
  {
    return;
  }

  itl_g_pushback_byte = byte;
}

/* The source whose loading frame the gather in progress may draw, and whether
   the gather reloads an open menu, or NULL while the gather has no frame. */
ITL_DEF ITL_THREAD_LOCAL const itl_menu_source *itl_g_loading_source = NULL;
ITL_DEF ITL_THREAD_LOCAL bool itl_g_loading_is_menu_reload           = false;

/* Draw the loading frame of itl_g_loading_source and let it reach the
   terminal. A reload repaints the line first, and a first completion anchors
   the frame under the word. */
ITL_DEF void
itl_loading_frame_draw(itl_le_t *le)
{
  const itl_menu_source *source  = itl_g_loading_source;
  tl_completion          loading = ITL_ZERO_INIT;
  size_t          tty_rows = itl_g_tty_prev_rows > 0 ? itl_g_tty_prev_rows : 24;
  itl_menu_layout layout;

  itl_frame_batch_begin();
  if (itl_g_loading_is_menu_reload) {
    itl_g_tty_should_refresh_text = true;
    itl_le_tty_refresh(le);
  }
  itl_g_menu_anchor_column =
      itl_g_loading_is_menu_reload && !source->should_anchor_to_token
          ? 0
          : itl_menu_anchor_column_of(le, itl_le_shell_word_start(le));
  itl_g_menu_prefix_width     = itl_menu_prefix_width_for(le);
  const char       *help_keys = itl_menu_help_keys_of(source);
  itl_menu_geometry geometry  = itl_menu_geometry_of(
      &loading, 0, ITL_MENU_LOADING_TEXT, source->help_title, help_keys);
  layout =
      itl_menu_measure_for(&geometry, tty_rows, source->help_title, help_keys);
  itl_menu_draw(&loading, 0, 0, layout, source->help_title, help_keys,
                source->should_highlight, false, &geometry,
                ITL_MENU_LOADING_TEXT);
  itl_frame_batch_end();
  (void) itl_frame_batch_write();
  itl_terminal_drain_output();
}

/* The line editor and the drawn flag of the gather in progress, so a host that
   calls tl_show_completion_loading from its callback can put the frame up. */
ITL_DEF ITL_THREAD_LOCAL itl_le_t *itl_g_gather_le       = NULL;
ITL_DEF ITL_THREAD_LOCAL bool     *itl_g_gather_is_drawn = NULL;

TL_DEF void
tl_show_completion_loading(void)
{
  if (itl_g_gather_le == NULL || itl_g_gather_is_drawn == NULL ||
      itl_g_loading_source == NULL || *itl_g_gather_is_drawn)
  {
    return;
  }

  itl_loading_frame_draw(itl_g_gather_le);
  *itl_g_gather_is_drawn = true;
}

/* Ask the host for a listing, and while it answers TL_COMPLETE_PENDING keep
   waiting for input with the idle hook polled, asking again once the hook
   reports a finished load or no load left. The loading frame is drawn only
   once the wait has lasted the idle delay, so a load that finishes sooner
   opens its menu directly. A caller whose host has no idle hook draws the
   frame before the host is asked and sets *out_is_drawn. Returns what the
   host answered last, or zero with *out_is_abandoned set when a key or a
   failed wait ended the gather first. *out_is_drawn tells whether the frame
   is on screen. */
ITL_DEF int
itl_complete_gather(itl_le_t      *le,
                    const char    *line,
                    tl_completion *out,
                    bool           should_consume_close_key,
                    bool          *out_is_abandoned,
                    bool          *out_is_drawn)
{
  int      handled;
  uint64_t frame_due_ms = 0;

  *out_is_abandoned     = false;
  itl_g_gather_le       = le;
  itl_g_gather_is_drawn = out_is_drawn;
  handled         = itl_g_complete_callback(line, le->cursor_position, out, 1);
  itl_g_gather_le = NULL;
  itl_g_gather_is_drawn = NULL;
  if (handled != TL_COMPLETE_PENDING) {
    return handled;
  }
  if (itl_g_idle_callback == NULL) {
    return 0;
  }

  itl_g_idle_is_load_poll = true;
  itl_g_idle_due_ms       = itl_monotonic_ms();
  frame_due_ms            = itl_g_idle_due_ms + (uint64_t) itl_g_idle_delay_ms;
  while (handled == TL_COMPLETE_PENDING) {
    itl_wait_outcome outcome = itl_le_wait_for_input(le, true);

    if (outcome == ITL_WAIT_REDRAW) {
      if (*out_is_drawn) itl_menu_erase();
      itl_g_tty_should_refresh_text = true;
      itl_le_tty_refresh(le);
      if (*out_is_drawn) itl_loading_frame_draw(le);
      continue;
    }

    if (itl_g_loading_source != NULL && !*out_is_drawn &&
        outcome != ITL_WAIT_KEY && outcome != ITL_WAIT_FAILED &&
        itl_monotonic_ms() >= frame_due_ms)
    {
      itl_loading_frame_draw(le);
      *out_is_drawn = true;
    }

    if (outcome == ITL_WAIT_FAILED || outcome == ITL_WAIT_KEY) {
      if (outcome == ITL_WAIT_KEY) {
        itl_complete_take_key(should_consume_close_key);
      }
      *out_is_abandoned = true;
      handled           = 0;
    } else if (outcome == ITL_WAIT_IDLE &&
               ((itl_g_idle_outcome & TL_IDLE_REFRESH) != 0 ||
                (itl_g_idle_outcome & TL_IDLE_AGAIN) == 0))
    {
      itl_g_gather_le       = le;
      itl_g_gather_is_drawn = out_is_drawn;
      handled = itl_g_complete_callback(line, le->cursor_position, out, 1);
      itl_g_gather_le       = NULL;
      itl_g_gather_is_drawn = NULL;
      if (handled == TL_COMPLETE_PENDING) {
        itl_g_idle_due_ms =
            itl_monotonic_ms() + (uint64_t) itl_g_idle_repeat_ms;
      }
    }
  }
  itl_g_idle_is_load_poll = false;

  return handled;
}

/* Whether the last regather left its loading frame on the screen, and whether
   a key ended it before the host finished. */
ITL_DEF ITL_THREAD_LOCAL bool itl_g_regather_is_drawn      = false;
ITL_DEF ITL_THREAD_LOCAL bool itl_g_regather_was_abandoned = false;

/* Ask the host for the candidates of the line as it stands now. The host keeps
   its storage valid until the next call. A fresh result replaces the one the
   menu held and the previous candidates are dropped. */
ITL_DEF bool
itl_menu_regather(itl_le_t *le, tl_completion *result)
{
  bool          is_abandoned;
  bool          is_drawn = false;
  int           handled;
  char          storage[ITL_STRING_MAX_LEN];
  char         *line_cstr;
  tl_completion fresh;

  memset(&fresh, 0, sizeof(fresh));
  fresh.token_start            = result->token_start;
  fresh.token_end              = result->token_end;
  fresh.is_path_search         = result->is_path_search;
  fresh.path_query_start       = result->path_query_start;
  fresh.should_search_siblings = result->should_search_siblings;
  itl_g_regather_is_drawn      = false;

  if (itl_g_complete_callback == NULL) {
    return false;
  }
  line_cstr = itl_string_acquire_cstr(le->line, storage, sizeof(storage));
  if (line_cstr == NULL) {
    return false;
  }
  handled = itl_complete_gather(le, line_cstr, &fresh, false, &is_abandoned,
                                &is_drawn);
  itl_string_release_cstr(line_cstr, storage);
  itl_g_regather_is_drawn      = is_drawn;
  itl_g_regather_was_abandoned = is_abandoned;
  if (handled && fresh.is_path_search) {
    *result = fresh;
    return true;
  }
  if (!handled || fresh.count == 0) {
    result->token_start      = fresh.token_start;
    result->token_end        = fresh.token_end;
    result->can_search_paths = fresh.can_search_paths;
    result->path_query_start = fresh.path_query_start;
    result->has_more_paths   = fresh.has_more_paths;
    return false;
  }

  *result = fresh;
  return true;
}

/* True when needle appears in haystack at or after start, comparing ASCII
   letters without case. An empty needle matches every entry. */
ITL_DEF bool
itl_ascii_contains_casefold(const char *haystack,
                            size_t      haystack_len,
                            const char *needle,
                            size_t      needle_len,
                            size_t      start)
{
  if (needle_len == 0) {
    return true;
  }

  for (; start + needle_len <= haystack_len; ++start) {
    if (itl_ascii_prefix_matches_casefold(haystack + start, needle, needle_len))
    {
      return true;
    }
  }

  return false;
}

/* True when every byte of needle appears in haystack in order, comparing ASCII
   letters without case. The bytes between the matched ones are free. An empty
   needle matches every entry. */
ITL_DEF bool
itl_ascii_subsequence_casefold(const char *haystack,
                               size_t      haystack_len,
                               const char *needle,
                               size_t      needle_len)
{
  size_t taken = 0;
  size_t position;

  for (position = 0; position < haystack_len && taken < needle_len; ++position)
  {
    if (itl_ascii_fold_byte((unsigned char) haystack[position]) ==
        itl_ascii_fold_byte((unsigned char) needle[taken]))
    {
      taken += 1;
    }
  }

  return taken == needle_len;
}

/* How well an entry answers the query. A smaller rank draws earlier. */
#define ITL_MENU_RANK_PREFIX      0
#define ITL_MENU_RANK_CONTAINS    1
#define ITL_MENU_RANK_SUBSEQUENCE 2
#define ITL_MENU_RANK_NONE        3

/* Rank one entry against the query by where the query sits inside it. An entry
   opening with the query comes first, one holding it whole comes next, and one
   whose bytes merely appear in order comes last. An empty query ranks every
   entry first. */
ITL_DEF unsigned
itl_menu_match_rank(const char *entry,
                    size_t      entry_len,
                    const char *query,
                    size_t      query_len)
{
  if (query_len == 0) {
    return ITL_MENU_RANK_PREFIX;
  }
  if (query_len > entry_len) {
    return ITL_MENU_RANK_NONE;
  }
  if (itl_ascii_prefix_matches_casefold(entry, query, query_len)) {
    return ITL_MENU_RANK_PREFIX;
  }
  if (itl_ascii_contains_casefold(entry, entry_len, query, query_len, 1)) {
    return ITL_MENU_RANK_CONTAINS;
  }
  if (itl_ascii_subsequence_casefold(entry, entry_len, query, query_len)) {
    return ITL_MENU_RANK_SUBSEQUENCE;
  }

  return ITL_MENU_RANK_NONE;
}

ITL_DEF bool
itl_history_query_text(const itl_le_t *le,
                       char           *out,
                       size_t          capacity,
                       size_t         *out_size)
{
  size_t start = itl_le_line_start_of(le, le->cursor_position);
  size_t end   = itl_le_line_end_of(le, le->cursor_position);
  size_t size  = 0;
  size_t index;

  *out_size = 0;
  if (capacity == 0) return false;
  out[0] = '\0';

  for (index = start; index < end; ++index) {
    size_t byte_count = le->line->chars[index].size;

    if (byte_count >= capacity - size) return false;
    memcpy(out + size, le->line->chars[index].bytes, byte_count);
    size += byte_count;
  }

  out[size] = '\0';
  *out_size = size;

  return true;
}

ITL_DEF int
itl_history_compare_text(const void *left, const void *right)
{
  const itl_history_corpus_entry *a = (const itl_history_corpus_entry *) left;
  const itl_history_corpus_entry *b = (const itl_history_corpus_entry *) right;
  int                             order = strcmp(a->text, b->text);

  if (order != 0) return order;

  return a->index > b->index ? -1 : a->index < b->index ? 1 : 0;
}

ITL_DEF int
itl_history_compare_newest(const void *left, const void *right)
{
  const itl_history_corpus_entry *a = (const itl_history_corpus_entry *) left;
  const itl_history_corpus_entry *b = (const itl_history_corpus_entry *) right;

  return a->index > b->index ? -1 : a->index < b->index ? 1 : 0;
}

ITL_DEF bool
itl_history_corpus_build(void)
{
  itl_history_corpus *corpus        = &itl_g_history_corpus;
  size_t              history_count = itl_history_search_count();
  size_t              byte_count    = 0;
  size_t              byte_capacity = 0;
  size_t              index;
  size_t              unique_count = 0;
  char                decoded[ITL_STRING_MAX_LEN + 1];

  if (corpus->is_ready) return true;
  if (!itl_history_search_prepare()) return false;
  if (history_count == 0) {
    corpus->is_ready = true;

    return true;
  }
  if (history_count > SIZE_MAX / sizeof(*corpus->entries) ||
      history_count > SIZE_MAX / sizeof(*corpus->ordered))
  {
    return false;
  }

  corpus->entries = (itl_history_corpus_entry *) itl_malloc(
      history_count * sizeof(*corpus->entries));
  corpus->ordered =
      (const char **) itl_malloc(history_count * sizeof(*corpus->ordered));

  for (index = 0; index < history_count; ++index) {
    size_t                    length;
    itl_history_corpus_entry *entry;

    if (!itl_history_search_decode_entry(
            itl_history_search_index_to_offset(index), decoded, sizeof(decoded),
            &length) ||
        length == 0)
    {
      continue;
    }
    if (length >= SIZE_MAX - byte_count) goto failed;
    if (length + 1 > byte_capacity - byte_count) {
      size_t required = byte_count + length + 1;
      size_t capacity = byte_capacity == 0 ? 16384 : byte_capacity;

      while (capacity < required) {
        if (capacity > SIZE_MAX / 2) {
          capacity = required;
          break;
        }
        capacity *= 2;
      }
      corpus->bytes = (char *) itl_realloc(corpus->bytes, capacity);
      byte_capacity = capacity;
    }

    memcpy(corpus->bytes + byte_count, decoded, length + 1);
    entry         = &corpus->entries[corpus->count++];
    entry->offset = byte_count;
    entry->length = length;
    entry->index  = index;
    entry->rank   = ITL_MENU_RANK_NONE;
    byte_count += length + 1;
  }

  for (index = 0; index < corpus->count; ++index) {
    corpus->entries[index].text = corpus->bytes + corpus->entries[index].offset;
  }

  qsort(corpus->entries, corpus->count, sizeof(*corpus->entries),
        itl_history_compare_text);

  for (index = 0; index < corpus->count; ++index) {
    if (unique_count == 0 || strcmp(corpus->entries[unique_count - 1].text,
                                    corpus->entries[index].text) != 0)
    {
      corpus->entries[unique_count++] = corpus->entries[index];
    }
  }

  corpus->count = unique_count;
  qsort(corpus->entries, corpus->count, sizeof(*corpus->entries),
        itl_history_compare_newest);
  corpus->is_ready = true;

  return true;

failed:
  if (corpus->bytes != NULL) ITL_FREE(corpus->bytes);
  ITL_FREE(corpus->entries);
  ITL_FREE(corpus->ordered);
  memset(corpus, 0, sizeof(*corpus));

  return false;
}

ITL_DEF bool
itl_history_menu_gather(itl_le_t *le, tl_completion *result)
{
  itl_history_corpus *corpus = &itl_g_history_corpus;
  char               *query;
  size_t              query_size;
  size_t              query_end = itl_le_line_end_of(le, le->cursor_position);
  size_t              counts[ITL_MENU_RANK_NONE] = {0};
  size_t              positions[ITL_MENU_RANK_NONE];
  size_t              count = 0;
  size_t              index;
  unsigned            rank;

  memset(result, 0, sizeof(*result));
  result->token_start         = 0;
  result->token_end           = le->line->length;
  result->is_space_suppressed = true;

  if (itl_history_search_count() == 0 ||
      (!itl_g_history_search_snapshot.is_active && itl_g_history_path == NULL))
  {
    return false;
  }
  query_size = 0;
  for (index = itl_le_line_start_of(le, le->cursor_position); index < query_end;
       ++index)
  {
    if (le->line->chars[index].size >= SIZE_MAX - query_size) return false;
    query_size += le->line->chars[index].size;
  }
  query = (char *) itl_malloc(query_size + 1);
  if (!itl_history_query_text(le, query, query_size + 1, &query_size) ||
      !itl_history_corpus_build())
  {
    ITL_FREE(query);

    return false;
  }

  for (index = 0; index < corpus->count; ++index) {
    itl_history_corpus_entry *entry = &corpus->entries[index];

    entry->rank =
        itl_menu_match_rank(entry->text, entry->length, query, query_size);
    if (entry->rank < ITL_MENU_RANK_NONE) counts[entry->rank]++;
  }

  ITL_FREE(query);

  for (rank = 0; rank < ITL_MENU_RANK_NONE; ++rank) {
    positions[rank] = count;
    count += counts[rank];
  }

  for (index = 0; index < corpus->count; ++index) {
    const itl_history_corpus_entry *entry = &corpus->entries[index];

    if (entry->rank < ITL_MENU_RANK_NONE)
      corpus->ordered[positions[entry->rank]++] = entry->text;
  }

  result->candidates = count > 0 ? corpus->ordered : NULL;
  result->count      = count;

  return count > 0;
}

/* True when name opens with the typed token in either case, so the ghost of
   its rest completes the name. A row matched elsewhere in its text, such as a
   subsequence, would draw the typed bytes followed by a suffix that does not
   continue them. token_start is a codepoint index. */
ITL_DEF bool
itl_menu_name_extends_token(const itl_le_t *le,
                            const char     *line_cstr,
                            size_t          token_start,
                            const char     *name)
{
  size_t token_start_byte;
  size_t typed_bytes;

  if (token_start > le->line->length) {
    return false;
  }
  token_start_byte = itl_string_byte_offset(le->line, token_start);
  typed_bytes      = le->line->size - token_start_byte;

  return strlen(name) >= typed_bytes &&
         itl_ascii_prefix_matches_casefold(name, line_cstr + token_start_byte,
                                           typed_bytes);
}

/* Set while the menu lists the word after a completed word and its space. The
   first row is not previewed until a typed byte starts the word, because the
   dim text after the space would read as the word inserted again. */
ITL_DEF ITL_THREAD_LOCAL bool itl_g_menu_is_next_word = false;

/* Show the highlighted candidate as ghost text on the line the menu opened on.
   The line above the rows is the line that accepting the candidate produces.
   The ghost only appends. A candidate that does not extend the typed token
   leaves the line bare. */
ITL_DEF void
itl_menu_ghost_preview(itl_le_t            *le,
                       const tl_completion *result,
                       size_t               selected)
{
  char        display_name_storage[ITL_STRING_MAX_LEN + 1];
  char        line_cstr[ITL_STRING_MAX_LEN];
  const char *name;

  itl_ghost_clear();

  if (!itl_g_ghost_enabled || selected >= result->count) {
    return;
  }
  if (itl_g_menu_is_next_word && result->token_end <= result->token_start) {
    return;
  }
  if (le->cursor_position != le->line->length) {
    return;
  }
  if (itl_string_to_cstr(le->line, line_cstr, sizeof(line_cstr)) != TL_SUCCESS)
  {
    return;
  }

  name = itl_menu_candidate_name(result, selected);
  if (name == NULL) return;
  name = itl_menu_display_name(name, display_name_storage,
                               sizeof(display_name_storage));
  if (!itl_menu_name_extends_token(le, line_cstr, result->token_start, name)) {
    return;
  }
  itl_ghost_fill_from_token_text(le, line_cstr, le->line->size,
                                 result->token_start, name);
  itl_g_ghost_width = itl_visible_width(itl_g_ghost, itl_g_ghost_len);
}

/* Drop every candidate while the menu stays open. A failed gather has already
   released the storage the host lent for the previous list. The pointers go
   with the count. The token span is kept, and a backspace still reaches the
   character that narrowed the list away. */
ITL_DEF void
itl_menu_empty_candidates(tl_completion *result)
{
  result->candidates            = NULL;
  result->count                 = 0;
  result->descriptions          = NULL;
  result->detail_keys           = NULL;
  result->preview               = NULL;
  result->longest_common_prefix = NULL;
  result->is_spec_completion    = false;
  result->path_parent           = NULL;
}

/* The entries one narrowing scans, and the rows it may keep. A source hands the
   menu its whole list once. Every key that follows is answered from that list,
   and it costs a scan of these bounds and no work from the host. */
#define ITL_MENU_FILTER_SCAN_MAX 65536
#define ITL_MENU_FILTER_MAX      512

ITL_DEF ITL_EDITOR_BUFFER const char *itl_g_menu_filtered[ITL_MENU_FILTER_MAX];
ITL_DEF ITL_EDITOR_BUFFER const char
    *itl_g_menu_filtered_descriptions[ITL_MENU_FILTER_MAX];
ITL_DEF ITL_EDITOR_BUFFER const char
    *itl_g_menu_filtered_detail_keys[ITL_MENU_FILTER_MAX];

/* What the narrowing of one base learns once and reuses on every key. lengths
   and masks hold, for each row, its byte length and a 64-bit set of the folded
   byte classes it contains, so a row missing a byte of the query is dropped
   without reading its text. survivors lists, in base order, the rows whose
   mask holds every class of the last query, and ranks holds the rank each was
   given. A query whose classes include those of the last one narrows the
   survivors in place instead of the whole base. The index belongs to the base
   at candidates and count, and is dropped whenever that storage may change. */
typedef struct itl_menu_index
{
  const char *const *candidates;
  size_t             count;
  size_t             capacity;
  uint32_t          *lengths;
  uint64_t          *masks;
  uint32_t          *survivors;
  unsigned char     *ranks;
  size_t             survivor_count;
  uint64_t           survivor_mask;
  bool               is_valid;
  bool               has_survivors;
} itl_menu_index;

ITL_DEF ITL_THREAD_LOCAL itl_menu_index itl_g_menu_index;

ITL_DEF void
itl_menu_index_free(itl_menu_index *index)
{
  if (index->lengths != NULL) {
    ITL_FREE(index->lengths);
  }
  if (index->masks != NULL) {
    ITL_FREE(index->masks);
  }
  if (index->survivors != NULL) {
    ITL_FREE(index->survivors);
  }
  if (index->ranks != NULL) {
    ITL_FREE(index->ranks);
  }

  memset(index, 0, sizeof(*index));
}

/* Forget what the index learned, because the base it describes may hold other
   rows now. The arrays are kept for the next base. */
ITL_DEF void
itl_menu_index_drop(itl_menu_index *index)
{
  index->is_valid      = false;
  index->has_survivors = false;
}

/* The bit of the byte class a byte belongs to, folding ASCII letters. Letters,
   digits, and the usual separators each have a class of their own. */
ITL_DEF uint64_t
itl_menu_index_bit(unsigned char byte)
{
  unsigned folded = itl_ascii_fold_byte(byte);

  if (folded >= 'a' && folded <= 'z') {
    return (uint64_t) 1 << (folded - 'a');
  }
  if (folded >= '0' && folded <= '9') {
    return (uint64_t) 1 << (26 + (folded - '0'));
  }

  return (uint64_t) 1 << (36 + folded % 28);
}

ITL_DEF uint64_t
itl_menu_index_mask_of(const char *text, size_t length)
{
  uint64_t mask = 0;
  size_t   position;

  for (position = 0; position < length; ++position) {
    mask |= itl_menu_index_bit((unsigned char) text[position]);
  }

  return mask;
}

/* Make the index describe the base, reading every row once. A base the index
   already describes costs nothing. */
ITL_DEF void
itl_menu_index_prepare(itl_menu_index *index, const tl_completion *base)
{
  size_t row;

  if (index->is_valid && index->candidates == base->candidates &&
      index->count == base->count)
  {
    return;
  }

  if (index->capacity < base->count || index->lengths == NULL) {
    size_t capacity = base->count > 0 ? base->count : 1;

    itl_menu_index_free(index);
    index->lengths   = (uint32_t *) itl_malloc(capacity * sizeof(uint32_t));
    index->masks     = (uint64_t *) itl_malloc(capacity * sizeof(uint64_t));
    index->survivors = (uint32_t *) itl_malloc(capacity * sizeof(uint32_t));
    index->ranks     = (unsigned char *) itl_malloc(capacity);
    index->capacity  = capacity;
  }

  for (row = 0; row < base->count; ++row) {
    const char *text   = base->candidates[row];
    size_t      length = strlen(text);

    index->lengths[row] = (uint32_t) length;
    index->masks[row]   = itl_menu_index_mask_of(text, length);
  }

  index->candidates    = base->candidates;
  index->count         = base->count;
  index->is_valid      = true;
  index->has_survivors = false;
}

/* Collect, in base order, the rows whose mask holds every class of the query.
   A query that keeps the classes of the last one narrows its survivors. */
ITL_DEF void
itl_menu_index_collect(itl_menu_index *index, uint64_t query_mask)
{
  size_t read_count;
  size_t written = 0;
  size_t position;
  bool   is_narrowing =
      index->has_survivors && (index->survivor_mask & ~query_mask) == 0;

  read_count = is_narrowing ? index->survivor_count : index->count;

  for (position = 0; position < read_count; ++position) {
    uint32_t row =
        is_narrowing ? index->survivors[position] : (uint32_t) position;

    if ((index->masks[row] & query_mask) == query_mask) {
      index->survivors[written] = row;
      written += 1;
    }
  }

  index->survivor_count = written;
  index->survivor_mask  = query_mask;
  index->has_survivors  = true;
}

/* Hand the menu the survivors whose rank lies from first_rank up to but not
   including end_rank. The groups are drawn best rank first and each group
   keeps the order the base gave it. The token span of the result is left
   alone. Returns false when no row is kept. */
ITL_DEF bool
itl_menu_keep_ranks(const itl_menu_index *index,
                    const tl_completion  *base,
                    unsigned              first_rank,
                    unsigned              end_rank,
                    tl_completion        *result)
{
  size_t   kept_count = 0;
  size_t   position;
  unsigned rank;

  for (rank = first_rank; rank < end_rank && kept_count < ITL_MENU_FILTER_MAX;
       ++rank)
  {
    for (position = 0;
         position < index->survivor_count && kept_count < ITL_MENU_FILTER_MAX;
         ++position)
    {
      uint32_t row;

      if (index->ranks[position] != rank) {
        continue;
      }

      row                             = index->survivors[position];
      itl_g_menu_filtered[kept_count] = base->candidates[row];
      if (base->descriptions != NULL) {
        itl_g_menu_filtered_descriptions[kept_count] = base->descriptions[row];
      }
      if (base->detail_keys != NULL) {
        itl_g_menu_filtered_detail_keys[kept_count] = base->detail_keys[row];
      }

      kept_count += 1;
    }
  }

  if (kept_count == 0) {
    return false;
  }

  result->candidates = itl_g_menu_filtered;
  result->descriptions =
      base->descriptions != NULL ? itl_g_menu_filtered_descriptions : NULL;
  result->detail_keys =
      base->detail_keys != NULL ? itl_g_menu_filtered_detail_keys : NULL;
  result->preview               = base->preview;
  result->longest_common_prefix = NULL;
  result->count                 = kept_count;
  result->is_spec_completion    = base->is_spec_completion;
  result->path_parent           = base->path_parent;

  return true;
}

/* The tiers a shell completion host ranks its candidates by, best first. It
   offers only the rows of the best tier any entry reaches. */
#define ITL_MENU_TIER_EXACT_PREFIX 0
#define ITL_MENU_TIER_PREFIX       1
#define ITL_MENU_TIER_SUBSEQUENCE  2
#define ITL_MENU_TIER_NONE         3

ITL_DEF bool
itl_menu_query_is_case_sensitive(const char *query, size_t query_len);
ITL_DEF unsigned
itl_menu_tier_rank(const char *entry,
                   size_t      entry_len,
                   const char *query,
                   size_t      query_len,
                   bool        is_case_sensitive);

/* How a narrowing ranks the rows that survive the byte classes of the query. */
typedef enum itl_menu_rank_mode
{
  ITL_MENU_RANK_MODE_WHERE,
  ITL_MENU_RANK_MODE_TIER,
  ITL_MENU_RANK_MODE_PREFIX
} itl_menu_rank_mode;

/* Narrow the base with the shared index: drop the rows missing a byte class of
   the query, rank the rest by the mode, and keep the rows of the wanted ranks.
   Returns false when no row is kept, and in tier mode when the best tier is not
   base_tier. */
ITL_DEF bool
itl_menu_narrow_ranked(const tl_completion *base,
                       const char          *query,
                       size_t               query_len,
                       itl_menu_rank_mode   mode,
                       unsigned             base_tier,
                       tl_completion       *result)
{
  itl_menu_index *index  = &itl_g_menu_index;
  bool is_case_sensitive = itl_menu_query_is_case_sensitive(query, query_len);
  unsigned      best     = ITL_MENU_TIER_NONE;
  size_t        base_scanned = base->count < ITL_MENU_FILTER_SCAN_MAX
                                   ? base->count
                                   : ITL_MENU_FILTER_SCAN_MAX;
  tl_completion scanned      = *base;
  size_t        position;

  scanned.count = base_scanned;
  itl_menu_index_prepare(index, &scanned);
  itl_menu_index_collect(index, itl_menu_index_mask_of(query, query_len));

  for (position = 0; position < index->survivor_count; ++position) {
    uint32_t    row       = index->survivors[position];
    const char *entry     = base->candidates[row];
    size_t      entry_len = index->lengths[row];
    unsigned    rank;

    if (mode == ITL_MENU_RANK_MODE_TIER) {
      rank = itl_menu_tier_rank(entry, entry_len, query, query_len,
                                is_case_sensitive);
      if (rank < best) {
        best = rank;
      }
    } else if (mode == ITL_MENU_RANK_MODE_PREFIX) {
      rank = entry_len >= query_len &&
                     itl_ascii_prefix_matches_casefold(entry, query, query_len)
                 ? ITL_MENU_RANK_PREFIX
                 : ITL_MENU_RANK_NONE;
    } else {
      rank = itl_menu_match_rank(entry, entry_len, query, query_len);
    }

    index->ranks[position] = (unsigned char) rank;
  }

  if (mode == ITL_MENU_RANK_MODE_TIER) {
    return best != ITL_MENU_TIER_NONE && best == base_tier &&
           itl_menu_keep_ranks(index, base, best, best + 1, result);
  }
  if (mode == ITL_MENU_RANK_MODE_PREFIX) {
    return itl_menu_keep_ranks(index, base, ITL_MENU_RANK_PREFIX,
                               ITL_MENU_RANK_PREFIX + 1, result);
  }

  return itl_menu_keep_ranks(index, base, 0, ITL_MENU_RANK_NONE, result);
}

/* The list the source last gave and the query it answered. Typing narrows this
   list in place. The source is asked again only when the line no longer
   extends the query, or when the local list has no row for it. base_tier is
   the best tier any base row reaches against that query. is_debounced is set
   once a question for the word being typed was put off, and a key that moves
   the token to a new word clears it. is_regather_armed is set while a
   question is put off: the menu keeps the rows it shows and the source is
   asked once the typing pauses for ITL_MENU_DEBOUNCE_MS. */
#ifndef ITL_MENU_DEBOUNCE_MS
#define ITL_MENU_DEBOUNCE_MS 24
#endif

typedef struct itl_menu_filter_state
{
  tl_completion base;
  char          query[ITL_STRING_MAX_LEN];
  size_t        query_len;
  size_t        name_width;
  unsigned      base_tier;
  bool          is_debounced;
  bool          is_regather_armed;
} itl_menu_filter_state;

/* True when the query holds an ASCII capital, which makes every tier compare
   case sensitively. */
ITL_DEF bool
itl_menu_query_is_case_sensitive(const char *query, size_t query_len)
{
  size_t position;

  for (position = 0; position < query_len; ++position) {
    if (query[position] >= 'A' && query[position] <= 'Z') {
      return true;
    }
  }

  return false;
}

/* True when a query may match as a subsequence. A single byte or one opening
   with a byte such as an option dash would match almost every entry. */
ITL_DEF bool
itl_menu_query_allows_subsequence(const char *query, size_t query_len)
{
  uint8_t first;

  if (query_len < 2) {
    return false;
  }

  first = (uint8_t) query[0];

  return (first >= 'a' && first <= 'z') || (first >= 'A' && first <= 'Z') ||
         (first >= '0' && first <= '9') || first == '_';
}

/* Rank one entry against the query the way a completion host does. An entry
   opening with the query byte for byte comes first. One opening with it in
   another case comes next, unless the query holds a capital. One holding the
   query bytes in order comes last, for a query that allows it. */
ITL_DEF unsigned
itl_menu_tier_rank(const char *entry,
                   size_t      entry_len,
                   const char *query,
                   size_t      query_len,
                   bool        is_case_sensitive)
{
  size_t taken = 0;
  size_t position;

  if (query_len > entry_len) {
    return ITL_MENU_TIER_NONE;
  }
  if (memcmp(entry, query, query_len) == 0) {
    return ITL_MENU_TIER_EXACT_PREFIX;
  }
  if (!is_case_sensitive &&
      itl_ascii_prefix_matches_casefold(entry, query, query_len))
  {
    return ITL_MENU_TIER_PREFIX;
  }
  if (!itl_menu_query_allows_subsequence(query, query_len)) {
    return ITL_MENU_TIER_NONE;
  }
  if (!is_case_sensitive) {
    return itl_ascii_subsequence_casefold(entry, entry_len, query, query_len)
               ? ITL_MENU_TIER_SUBSEQUENCE
               : ITL_MENU_TIER_NONE;
  }

  for (position = 0; position < entry_len && taken < query_len; ++position) {
    if (entry[position] == query[taken]) {
      taken += 1;
    }
  }

  return taken == query_len ? ITL_MENU_TIER_SUBSEQUENCE : ITL_MENU_TIER_NONE;
}

/* The best tier any of the first rows reaches against the query. */
ITL_DEF unsigned
itl_menu_best_tier(const tl_completion *base,
                   size_t               scanned_count,
                   const char          *query,
                   size_t               query_len)
{
  bool is_case_sensitive = itl_menu_query_is_case_sensitive(query, query_len);
  unsigned best          = ITL_MENU_TIER_NONE;
  size_t   index;

  for (index = 0; index < scanned_count && best > 0; ++index) {
    const char *entry = base->candidates[index];
    unsigned tier = itl_menu_tier_rank(entry, strlen(entry), query, query_len,
                                       is_case_sensitive);

    if (tier < best) {
      best = tier;
    }
  }

  return best;
}

/* Copy a span from the start of the token to end, in codepoints. Returns
   false when the span is off the line or the bytes do not fit. */
ITL_DEF bool
itl_menu_token_text(const itl_le_t *le,
                    size_t          token_start,
                    size_t          token_end,
                    char           *out,
                    size_t          out_size,
                    size_t         *out_len)
{
  size_t position;
  size_t used = 0;

  if (out_size == 0 || token_start > le->line->length) {
    return false;
  }
  if (token_end > le->line->length) {
    token_end = le->line->length;
  }
  if (token_end < token_start) {
    return false;
  }

  for (position = token_start; position < token_end; ++position) {
    itl_utf8_t ch = le->line->chars[position];

    if (used + ch.size >= out_size) {
      return false;
    }

    memcpy(out + used, ch.bytes, ch.size);
    used += ch.size;
  }

  out[used] = '\0';
  *out_len  = used;

  return true;
}

/* Narrow a base list the way its source answers a longer query and hand the
   rows to the menu. The token span of the result is left alone. A host that
   ranked the list by tiers keeps only the rows of the best tier. It offered
   only the rows of base_tier for its own query, so a narrowing whose best tier
   differs would miss rows the base never held. A host that did not rank keeps
   every row the query opens in either case, in the order the base gave them,
   since the host may offer any of them for the longer query. Any other source
   draws the rows best match first, each group in the order the base gave it.
   Returns false when nothing matches. */
ITL_DEF bool
itl_menu_filter_base(const itl_menu_source *source,
                     const tl_completion   *base,
                     unsigned               base_tier,
                     const char            *query,
                     size_t                 query_len,
                     tl_completion         *result)
{
  itl_menu_rank_mode mode = ITL_MENU_RANK_MODE_WHERE;

  if (source->should_keep_best_tier) {
    mode = base->is_tier_ranked ? ITL_MENU_RANK_MODE_TIER
                                : ITL_MENU_RANK_MODE_PREFIX;
  }

  return itl_menu_narrow_ranked(base, query, query_len, mode, base_tier,
                                result);
}

/* True when a typed byte moves where the token starts. A blank opens the next
   word, a quote changes how the token is read, an equals sign opens the value
   of an assignment or a flag, and an at sign opens the host of a login. The
   source then lists a different span. */
ITL_DEF bool
itl_menu_byte_moves_token(uint8_t byte)
{
  return ITL_CHAR_IS_SPACE(byte) || byte == '\'' || byte == '"' ||
         byte == '=' || byte == '@';
}

/* The bases a completion menu has gathered, kept until it closes. A base is
   keyed by the line before its token, the line after the caret, and the query
   it answered. A key that returns to a word the menu already gathered, or
   extends one, is answered from here and the host is not asked again. The
   copies own their bytes, since the host lends its storage only until the next
   call. The slot a base in use lives in is never reused. */
#define ITL_MENU_CACHE_MAX       8
#define ITL_MENU_CACHE_BYTES_MAX 2097152

typedef struct itl_menu_cache_entry
{
  char         *pool;
  const char  **rows;
  const char   *prefix;
  size_t        prefix_len;
  const char   *suffix;
  size_t        suffix_len;
  const char   *query;
  size_t        query_len;
  tl_completion base;
  unsigned      base_tier;
  size_t        name_width;
  size_t        tick;
} itl_menu_cache_entry;

ITL_DEF ITL_THREAD_LOCAL itl_menu_cache_entry
                                itl_g_menu_cache[ITL_MENU_CACHE_MAX];
ITL_DEF ITL_THREAD_LOCAL bool   itl_g_menu_cache_is_open = false;
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_menu_cache_tick    = 0;

ITL_DEF void
itl_menu_cache_entry_free(itl_menu_cache_entry *entry)
{
  if (entry->pool != NULL) {
    ITL_FREE(entry->pool);
  }
  if (entry->rows != NULL) {
    ITL_FREE(entry->rows);
  }

  itl_menu_index_drop(&itl_g_menu_index);
  memset(entry, 0, sizeof(*entry));
}

/* Drop every copy and stop keeping new ones. */
ITL_DEF void
itl_menu_cache_close(void)
{
  size_t index;

  for (index = 0; index < ITL_MENU_CACHE_MAX; ++index) {
    itl_menu_cache_entry_free(&itl_g_menu_cache[index]);
  }

  itl_g_menu_cache_is_open = false;
}

/* Start a menu with an empty cache. */
ITL_DEF void
itl_menu_cache_open(void)
{
  itl_menu_cache_close();
  itl_g_menu_cache_is_open = true;
}

/* Where the line splits at the token start and at the caret, in bytes. The
   line is copied into out. Returns false when the line does not fit or the
   token starts after the caret. */
ITL_DEF bool
itl_menu_cache_split(const itl_le_t *le,
                     size_t          token_start,
                     char           *out,
                     size_t          out_size,
                     size_t         *out_token_byte,
                     size_t         *out_cursor_byte)
{
  size_t token_byte  = 0;
  size_t cursor_byte = 0;
  size_t index;

  if (token_start > le->cursor_position ||
      itl_string_to_cstr(le->line, out, out_size) != TL_SUCCESS)
  {
    return false;
  }

  for (index = 0; index < le->cursor_position; ++index) {
    if (index == token_start) {
      token_byte = cursor_byte;
    }
    cursor_byte += le->line->chars[index].size;
  }
  if (token_start == le->cursor_position) {
    token_byte = cursor_byte;
  }

  *out_token_byte  = token_byte;
  *out_cursor_byte = cursor_byte;

  return true;
}

/* Keep a copy of the base the menu just adopted, with the line it answers.
   token_start is the codepoint index its token starts at. A base whose token
   does not end at the caret, one too large, and one not worth a slot are not
   kept. */
ITL_DEF void
itl_menu_cache_store(const itl_le_t              *le,
                     const itl_menu_source       *source,
                     const itl_menu_filter_state *state)
{
  const tl_completion *base = &state->base;
  char                 line[ITL_STRING_MAX_LEN];
  size_t               token_byte;
  size_t               cursor_byte;
  size_t               line_len;
  size_t               bytes;
  size_t               index;
  size_t               slot = ITL_MENU_CACHE_MAX;
  bool   has_descriptions   = base->descriptions != NULL && base->count > 0;
  bool   has_detail_keys    = base->detail_keys != NULL && base->count > 0;
  size_t pointer_count      = base->count * (has_detail_keys ? 3 : 2);
  itl_menu_cache_entry fresh;
  char                *cursor;

  if (!itl_g_menu_cache_is_open || !source->should_keep_best_tier ||
      base->token_end != le->cursor_position ||
      !itl_menu_cache_split(le, base->token_start, line, sizeof(line),
                            &token_byte, &cursor_byte))
  {
    return;
  }
  if (cursor_byte - token_byte != state->query_len ||
      memcmp(line + token_byte, state->query, state->query_len) != 0)
  {
    return;
  }

  line_len = strlen(line);
  bytes    = line_len + 3 + state->query_len;
  if (base->longest_common_prefix != NULL) {
    bytes += strlen(base->longest_common_prefix) + 1;
  }
  for (index = 0; index < base->count; ++index) {
    bytes += strlen(base->candidates[index]) + 1;
    if (has_descriptions && base->descriptions[index] != NULL) {
      bytes += strlen(base->descriptions[index]) + 1;
    }
    if (has_detail_keys && base->detail_keys[index] != NULL) {
      bytes += strlen(base->detail_keys[index]) + 1;
    }
  }
  if (bytes + pointer_count * sizeof(char *) > ITL_MENU_CACHE_BYTES_MAX) {
    return;
  }

  for (index = 0; index < ITL_MENU_CACHE_MAX; ++index) {
    itl_menu_cache_entry *entry = &itl_g_menu_cache[index];

    if (entry->pool != NULL && entry->base.token_start == base->token_start &&
        entry->prefix_len == token_byte &&
        entry->query_len == state->query_len &&
        entry->suffix_len == line_len - cursor_byte &&
        memcmp(entry->prefix, line, token_byte) == 0 &&
        memcmp(entry->query, state->query, state->query_len) == 0 &&
        memcmp(entry->suffix, line + cursor_byte, entry->suffix_len) == 0)
    {
      if (entry->base.candidates == base->candidates) {
        return;
      }
      slot = index;
      break;
    }
  }
  if (slot == ITL_MENU_CACHE_MAX) {
    size_t oldest = (size_t) -1;

    for (index = 0; index < ITL_MENU_CACHE_MAX; ++index) {
      itl_menu_cache_entry *entry = &itl_g_menu_cache[index];

      if (entry->pool == NULL) {
        slot = index;
        break;
      }
      if (entry->base.candidates != base->candidates &&
          (slot == ITL_MENU_CACHE_MAX || entry->tick < oldest))
      {
        slot   = index;
        oldest = entry->tick;
      }
    }
  }
  if (slot == ITL_MENU_CACHE_MAX) {
    return;
  }
  memset(&fresh, 0, sizeof(fresh));
  fresh.pool = (char *) itl_malloc(bytes);
  fresh.rows = (const char **) itl_malloc(
      (pointer_count > 0 ? pointer_count : 1) * sizeof(char *));
  cursor = fresh.pool;

  fresh.prefix = cursor;
  memcpy(cursor, line, token_byte);
  cursor[token_byte] = '\0';
  fresh.prefix_len   = token_byte;
  cursor += token_byte + 1;

  fresh.suffix     = cursor;
  fresh.suffix_len = line_len - cursor_byte;
  memcpy(cursor, line + cursor_byte, fresh.suffix_len);
  cursor[fresh.suffix_len] = '\0';
  cursor += fresh.suffix_len + 1;

  fresh.query     = cursor;
  fresh.query_len = state->query_len;
  memcpy(cursor, state->query, state->query_len);
  cursor[state->query_len] = '\0';
  cursor += state->query_len + 1;

  fresh.base                       = *base;
  fresh.base.longest_common_prefix = NULL;
  if (base->longest_common_prefix != NULL) {
    size_t length = strlen(base->longest_common_prefix);

    fresh.base.longest_common_prefix = cursor;
    memcpy(cursor, base->longest_common_prefix, length + 1);
    cursor += length + 1;
  }

  for (index = 0; index < base->count; ++index) {
    size_t length = strlen(base->candidates[index]);

    fresh.rows[index] = cursor;
    memcpy(cursor, base->candidates[index], length + 1);
    cursor += length + 1;
    if (has_descriptions) {
      if (base->descriptions[index] != NULL) {
        length                          = strlen(base->descriptions[index]);
        fresh.rows[base->count + index] = cursor;
        memcpy(cursor, base->descriptions[index], length + 1);
        cursor += length + 1;
      } else {
        fresh.rows[base->count + index] = NULL;
      }
    }
    if (has_detail_keys) {
      size_t key_index = 2 * base->count + index;

      if (base->detail_keys[index] != NULL) {
        length                = strlen(base->detail_keys[index]);
        fresh.rows[key_index] = cursor;
        memcpy(cursor, base->detail_keys[index], length + 1);
        cursor += length + 1;
      } else {
        fresh.rows[key_index] = NULL;
      }
    }
  }

  fresh.base.candidates   = fresh.rows;
  fresh.base.descriptions = has_descriptions ? fresh.rows + base->count : NULL;
  fresh.base.detail_keys =
      has_detail_keys ? fresh.rows + 2 * base->count : NULL;
  fresh.base_tier  = state->base_tier;
  fresh.name_width = state->name_width;
  itl_g_menu_cache_tick += 1;
  fresh.tick = itl_g_menu_cache_tick;

  itl_menu_cache_entry_free(&itl_g_menu_cache[slot]);
  itl_g_menu_cache[slot] = fresh;
}

/* Make a cached entry the base the narrowing uses and answer the typed text
   from it. Returns false when the entry has no row for the text and the source
   must be asked. */
ITL_DEF bool
itl_menu_cache_apply(const itl_le_t        *le,
                     const itl_menu_source *source,
                     itl_menu_filter_state *state,
                     tl_completion         *result,
                     itl_menu_cache_entry  *entry,
                     const char            *typed,
                     size_t                 typed_len)
{
  tl_completion answer   = entry->base;
  bool          is_exact = typed_len == entry->query_len &&
                           memcmp(typed, entry->query, typed_len) == 0;

  answer.token_end = le->cursor_position;
  if (!is_exact &&
      (entry->base.count > ITL_MENU_FILTER_SCAN_MAX ||
       !itl_menu_filter_base(source, &entry->base, entry->base_tier, typed,
                             typed_len, &answer)))
  {
    return false;
  }

  state->base           = entry->base;
  state->base.token_end = le->cursor_position;
  memcpy(state->query, entry->query, entry->query_len + 1);
  state->query_len = entry->query_len;
  state->base_tier = entry->base_tier;
  state->name_width =
      is_exact ? entry->name_width : itl_menu_name_width(&answer, false);
  state->is_regather_armed = false;
  itl_g_menu_due_ms        = 0;
  itl_g_menu_cache_tick += 1;
  entry->tick = itl_g_menu_cache_tick;
  *result     = answer;

  return true;
}

/* Answer the line as it stands from a base the menu already gathered. The base
   of the longest query the typed text extends is tried first, and a base the
   text cannot narrow gives way to the next. The bytes the text adds to a
   query must not move the token. Returns false when no base has a row for the
   line and the source must be asked. */
ITL_DEF bool
itl_menu_cache_answer(const itl_le_t        *le,
                      const itl_menu_source *source,
                      itl_menu_filter_state *state,
                      tl_completion         *result)
{
  char   line[ITL_STRING_MAX_LEN];
  bool   is_tried[ITL_MENU_CACHE_MAX] = {false};
  size_t token_byte;
  size_t cursor_byte;
  size_t line_len;
  size_t round;

  if (!itl_g_menu_cache_is_open || !source->should_keep_best_tier ||
      !itl_menu_cache_split(le, le->cursor_position, line, sizeof(line),
                            &token_byte, &cursor_byte))
  {
    return false;
  }

  line_len = strlen(line);

  for (round = 0; round < ITL_MENU_CACHE_MAX; ++round) {
    itl_menu_cache_entry *best       = NULL;
    size_t                best_index = 0;
    size_t                index;

    for (index = 0; index < ITL_MENU_CACHE_MAX; ++index) {
      itl_menu_cache_entry *entry = &itl_g_menu_cache[index];
      size_t                typed_len;
      size_t                position;
      bool                  is_moved = false;

      if (entry->pool == NULL || is_tried[index] ||
          entry->prefix_len + entry->query_len > cursor_byte ||
          entry->suffix_len != line_len - cursor_byte ||
          memcmp(line, entry->prefix, entry->prefix_len) != 0 ||
          memcmp(line + cursor_byte, entry->suffix, entry->suffix_len) != 0 ||
          (best != NULL && entry->query_len < best->query_len))
      {
        continue;
      }

      typed_len = cursor_byte - entry->prefix_len;
      if (!itl_ascii_prefix_matches_casefold(line + entry->prefix_len,
                                             entry->query, entry->query_len))
      {
        continue;
      }

      if (typed_len > entry->query_len && source->should_regather_new_words &&
          (entry->query_len == 0 ||
           (source->can_descend &&
            itl_byte_is_path_separator(
                (uint8_t) entry->query[entry->query_len - 1]))))
      {
        continue;
      }

      for (position = entry->prefix_len + entry->query_len;
           position < cursor_byte; ++position)
      {
        uint8_t byte = (uint8_t) line[position];

        if ((source->should_regather_new_words &&
             itl_menu_byte_moves_token(byte)) ||
            (source->can_descend && itl_byte_is_path_separator(byte)))
        {
          is_moved = true;
          break;
        }
      }
      if (is_moved) {
        continue;
      }

      best       = entry;
      best_index = index;
    }

    if (best == NULL) {
      break;
    }

    is_tried[best_index] = true;
    if (itl_menu_cache_apply(le, source, state, result, best,
                             line + best->prefix_len,
                             cursor_byte - best->prefix_len))
    {
      return true;
    }
  }

  return false;
}

/* Take the list the source just gave as the base the narrowing uses, together
   with the query it answered, and keep a copy of it for the keys that return
   to it. A token the line cannot hand back leaves an empty base and the next
   key reaches the source. */
ITL_DEF void
itl_menu_adopt_base(itl_le_t              *le,
                    const itl_menu_source *source,
                    itl_menu_filter_state *state,
                    const tl_completion   *result)
{
  state->base = *result;
  state->name_width =
      itl_menu_name_width(result, source->should_show_history_lines);
  state->is_regather_armed = false;
  itl_menu_index_drop(&itl_g_menu_index);

  if (source->should_regather_on_edit) {
    state->query[0]   = '\0';
    state->query_len  = 0;
    state->base_tier  = ITL_MENU_RANK_PREFIX;
    itl_g_menu_due_ms = 0;

    return;
  }

  if (!itl_menu_token_text(le, result->token_start, result->token_end,
                           state->query, sizeof(state->query),
                           &state->query_len))
  {
    state->query[0]   = '\0';
    state->query_len  = 0;
    state->base.count = 0;
  }

  state->base_tier = ITL_MENU_TIER_NONE;
  if (source->should_keep_best_tier && state->base.is_tier_ranked) {
    state->base_tier = itl_menu_best_tier(
        &state->base, ITL_MIN(state->base.count, ITL_MENU_FILTER_SCAN_MAX),
        state->query, state->query_len);
  }

  if (state->base.count > 0) {
    itl_menu_cache_store(le, source, state);
  }
}

/* Ask the source for the line as it stands with its loading frame allowed. A
   reload of an open menu repaints the line under the frame, and the gather of a
   next word anchors the frame under the word. A host with no idle hook gets the
   frame before it is asked. */
ITL_DEF bool
itl_menu_gather_framed(itl_le_t              *le,
                       const itl_menu_source *source,
                       bool                   is_reload,
                       tl_completion         *result)
{
  bool is_gathered;

  itl_g_loading_source         = source->should_show_loading ? source : NULL;
  itl_g_loading_is_menu_reload = is_reload;
  if (itl_g_loading_source != NULL && itl_g_idle_callback == NULL) {
    itl_loading_frame_draw(le);
  }

  itl_g_regather_was_abandoned = false;
  is_gathered                  = source->gather(le, result);
  itl_g_loading_source         = NULL;

  return is_gathered;
}

/* Ask the source for the line as it stands and adopt what it gives. Returns
   false when the source has nothing, and the base is emptied. */
ITL_DEF bool
itl_menu_rebase(itl_le_t              *le,
                const itl_menu_source *source,
                itl_menu_filter_state *state,
                tl_completion         *result)
{
  if (source->should_regather_on_edit) {
    bool has_rows = itl_menu_gather_framed(le, source, true, result);

    itl_menu_adopt_base(le, source, state, result);

    return has_rows;
  }

  if (result->is_path_search) {
    bool is_gathered  = source->gather(le, result);
    state->name_width = 0;
    return is_gathered;
  }

  if (!itl_menu_gather_framed(le, source, true, result)) {
    if (!itl_menu_token_text(le, result->token_start, result->token_end,
                             state->query, sizeof(state->query),
                             &state->query_len))
    {
      state->query[0]  = '\0';
      state->query_len = 0;
    }
    state->base.count        = 0;
    state->name_width        = 0;
    state->is_regather_armed = false;

    return false;
  }

  itl_menu_adopt_base(le, source, state, result);

  return true;
}

/* A key moved the token to a new word. The pause of the word before it ends,
   and the new word waits for a pause of its own. */
ITL_DEF void
itl_menu_start_word(itl_menu_filter_state *state)
{
  state->is_debounced      = false;
  state->is_regather_armed = false;
  itl_g_menu_due_ms        = 0;
}

/* Answer the line as it stands from a base the menu already gathered, and when
   none has a row for it ask the source after the typing pauses. The line is
   drawn first, the menu keeps the rows it shows, and the question is put off by
   ITL_MENU_DEBOUNCE_MS. Each key moves that moment, so the source is asked
   once, when the typing stops, and the ask is polled through the pending
   protocol so a key is served while the host works. A host with no idle delay
   is asked at once. Returns false when the source was asked and has nothing. */
ITL_DEF bool
itl_menu_regather_soon(itl_le_t              *le,
                       const itl_menu_source *source,
                       itl_menu_filter_state *state,
                       tl_completion         *result)
{
  if (source->should_regather_on_edit)
    return itl_menu_rebase(le, source, state, result);

  /* The cache splits the line at the caret, so it only answers queries
     whose replacement span also ends there. */
  if (result->token_end <= le->cursor_position &&
      itl_menu_cache_answer(le, source, state, result))
  {
    return true;
  }

  if (itl_g_idle_callback == NULL || itl_g_idle_delay_ms <= 0) {
    if (itl_menu_rebase(le, source, state, result)) {
      return true;
    }
    if (!itl_g_regather_was_abandoned) {
      return false;
    }

    itl_menu_empty_candidates(result);
    state->is_regather_armed = true;
    itl_g_menu_due_ms        = itl_monotonic_ms();

    return true;
  }

  state->is_debounced      = true;
  state->is_regather_armed = true;
  itl_g_menu_due_ms = itl_monotonic_ms() + (uint64_t) ITL_MENU_DEBOUNCE_MS;

  return true;
}

/* The moment a put off question becomes due after a key: one debounce pause
   for a word that put a question off, and at once for a question Tab asked
   that a key only interrupted. */
ITL_DEF uint64_t
itl_menu_question_due_ms(const itl_menu_filter_state *state)
{
  return itl_monotonic_ms() +
         (state->is_debounced ? (uint64_t) ITL_MENU_DEBOUNCE_MS : 0);
}

/* Answer the line as it stands from the base list, and fall back to the source
   when the base cannot answer. The base holds every row the source offered for
   a shorter query. A line that only grew is narrowed without touching the host,
   and an erase that keeps the gathered query widens it the same way. An empty
   answer stays empty until the query grows long enough to match as a
   subsequence. An erase
   below that query, a line with no local match, a source that keeps the best
   tier when the local best tier is not the one it answered with, and a base
   longer than one scan go on to the bases the menu gathered before, and then to
   the source, which a debounced menu asks once the typing pauses. Returns
   false when none has a row. */
ITL_DEF bool
itl_menu_narrow(itl_le_t              *le,
                const itl_menu_source *source,
                itl_menu_filter_state *state,
                tl_completion         *result)
{
  char   query[ITL_STRING_MAX_LEN];
  size_t query_len = 0;

  if (source->should_regather_on_edit)
    return itl_menu_rebase(le, source, state, result);

  if (state->is_regather_armed) {
    return itl_menu_regather_soon(le, source, state, result);
  }

  if (itl_menu_token_text(le, result->token_start, result->token_end, query,
                          sizeof(query), &query_len) &&
      query_len >= state->query_len &&
      itl_ascii_prefix_matches_casefold(query, state->query, state->query_len))
  {
    /* An empty answer stays empty while the query grows, unless the longer
       query is the first that may match as a subsequence. */
    if (state->base.count == 0 &&
        (itl_menu_query_allows_subsequence(state->query, state->query_len) ||
         !itl_menu_query_allows_subsequence(query, query_len)))
    {
      return false;
    }
    if (state->base.count > 0 && state->base.count <= ITL_MENU_FILTER_SCAN_MAX)
    {
      if (itl_menu_filter_base(source, &state->base, state->base_tier, query,
                               query_len, result))
      {
        state->name_width = itl_menu_name_width(result, false);

        return true;
      }

      itl_menu_empty_candidates(result);
    }
  }

  return itl_menu_regather_soon(le, source, state, result);
}

/* The pause that a put off gather waited for has come, or Tab asked for the
   rows now. The source is asked once for the line as it stands. A key that
   ended the gather before the host finished stays pending for the loop and
   moves the pause, and the host resumes its work at the next question. A
   source with nothing leaves the menu empty, and the next key that leaves the
   list is put off again. */
ITL_DEF void
itl_menu_gather_due(itl_le_t              *le,
                    const itl_menu_source *source,
                    itl_menu_filter_state *state,
                    tl_completion         *result)
{
  itl_g_menu_due_ms        = 0;
  state->is_regather_armed = false;

  if (itl_menu_rebase(le, source, state, result)) {
    return;
  }

  itl_menu_empty_candidates(result);
  if (itl_g_regather_was_abandoned) {
    state->is_regather_armed = true;
    itl_g_menu_due_ms        = itl_menu_question_due_ms(state);
  }
}

/* True when the next key starts a word or, in a list of paths, a component
   after a separator. Its first byte selects what the source lists, such as a
   dash for flags, a dollar for variables, or a dot for hidden files, so the
   list gathered before it cannot answer it. */
ITL_DEF bool
itl_menu_opens_component(const itl_le_t      *le,
                         const tl_completion *result,
                         bool                 can_descend)
{
  itl_utf8_t previous;

  if (result->token_end <= result->token_start || le->cursor_position == 0) {
    return true;
  }

  previous = le->line->chars[le->cursor_position - 1];

  return can_descend && previous.size == 1 &&
         itl_byte_is_path_separator(previous.bytes[0]);
}

typedef enum
{
  ITL_MENU_PARENT_UNUSED,
  ITL_MENU_PARENT_ROOT,
  ITL_MENU_PARENT_ASCENDED,
} itl_menu_parent_action;

/* Handle a path parent key without rewriting a root. */
ITL_DEF itl_menu_parent_action
itl_menu_parent_path(itl_le_t              *le,
                     const tl_completion *result,
                     char                *path,
                     size_t               path_length,
                     bool                 can_ascend)
{
  size_t root_start = 0;
  size_t root_end   = path_length;

  if (path_length == 0) {
    return ITL_MENU_PARENT_UNUSED;
  }

  /* A root can be typed inside a single pair of quotes. */
  if (path[0] == '\'' || path[0] == '"') {
    root_start = 1;
    if (root_end > root_start && path[root_end - 1] == path[0]) {
      --root_end;
    }
  }
  if (root_start < root_end && path[root_start] == '.') {
    ++root_start;
  }
  if (root_start < root_end) {
    size_t position = root_start;

    while (position < root_end &&
           itl_byte_is_path_separator((uint8_t) path[position]))
    {
      ++position;
    }

    if (position == root_end) {
      return ITL_MENU_PARENT_ROOT;
    }
  }

  if (!can_ascend) {
    return ITL_MENU_PARENT_UNUSED;
  }

  size_t end = itl_path_component_start(path, path_length);

#if defined ITL_WIN32
  if (path[1] == ':' && (end == 0 || (end == 3 && path[end] == '\0'))) {
    return ITL_MENU_PARENT_UNUSED;
  }
#endif

  char next = path[end];
  bool was_replaced;

  path[end] = '\0';
  itl_ghost_clear();
  itl_menu_erase();
  was_replaced = itl_completion_replace_token(le, result, path);
  path[end]    = next;

  return was_replaced ? ITL_MENU_PARENT_ASCENDED : ITL_MENU_PARENT_UNUSED;
}

/* A candidate that leaves the whole replacement span unchanged is not a
   completion for Right to chain. */
ITL_DEF bool
itl_menu_candidate_changes_token(const itl_le_t      *le,
                                 const tl_completion *result,
                                 const char          *candidate,
                                 size_t               length)
{
  size_t end = result->token_end < le->line->length ? result->token_end
                                                    : le->line->length;
  size_t position;

  for (position = result->token_start; position < end; ++position) {
    const itl_utf8_t *ch = &le->line->chars[position];

    if (length < ch->size || memcmp(candidate, ch->bytes, ch->size) != 0) {
      return true;
    }
    candidate += ch->size;
    length -= ch->size;
  }

  return length != 0;
}

/* A missing candidate falls back to row 0 and a missing detail key to the
   caller's current selection. */
ITL_DEF size_t
itl_menu_find_row(const tl_completion *result, const char *key, bool is_detail)
{
  size_t row;

  if (is_detail && result->detail_keys == NULL) return result->count;

  for (row = 0; row < result->count; ++row) {
    const char *value = is_detail ? result->detail_keys[row]
                                  : itl_menu_candidate_name(result, row);

    if (value != NULL && strcmp(value, key) == 0) break;
  }

  return is_detail ? row : (row < result->count ? row : 0);
}

ITL_DEF size_t
itl_menu_render(itl_le_t                    *le,
                const itl_menu_source       *source,
                const itl_menu_filter_state *state,
                const tl_completion         *result,
                bool                         is_path_search,
                size_t                       selected,
                size_t                       window_start,
                size_t                      *previewed)
{
  /* A resize invalidates the block the rows are measured against. */
  if (itl_g_tty_changed_size != 0) {
    itl_g_tty_should_refresh_text = true;
    itl_le_tty_refresh(le);
  }
  if (*previewed != selected) {
    itl_menu_ghost_preview(le, result, selected);
    *previewed                    = selected;
    itl_g_tty_should_refresh_text = true;
    itl_le_tty_refresh(le);
  }

  size_t tty_rows = itl_g_tty_prev_rows > 0 ? itl_g_tty_prev_rows : 24;
  itl_g_menu_anchor_column =
      !source->should_anchor_to_token ? 0
      : state->is_regather_armed
          ? itl_menu_anchor_column_of(le, itl_le_shell_word_start(le))
          : itl_menu_anchor_column_of(le, result->token_start);
  itl_g_menu_prefix_width = itl_menu_prefix_width_for(le);
  size_t name_width       = state->name_width;
  if (is_path_search && result->count > 0) {
    size_t count = ITL_MIN(result->count, ITL_MENU_MAX_ROWS);
    size_t first = ITL_MIN(window_start, result->count - count);
    name_width   = itl_menu_name_width_of(result, false, first, count);
  }
  const char *empty_text = (state->is_regather_armed || result->has_more_paths)
                               ? ITL_MENU_LOADING_TEXT
                           : result->can_search_paths && !is_path_search &&
                                   source->should_submit_on_enter
                               ? "no matches. tab to fuzzy search"
                               : ITL_MENU_EMPTY_TEXT;
  const char *help_keys = itl_menu_help_keys_of(source);
  if (source->can_descend) {
    if (is_path_search) {
      help_keys = "tab or enter to accept, esc to close, "
                  "ctrl-left/right to navigate";
    } else if (result->detail_keys != NULL || result->can_search_paths) {
      help_keys = itl_g_full_screen
                      ? "tab to accept, esc to close, ctrl-left/right to navigate"
                      : "enter to run, tab to accept, esc to close, "
                        "ctrl-left/right to navigate";
    }
  }
  const char *help_title =
      is_path_search ? "fuzzy path search" : source->help_title;
  itl_menu_geometry geometry = itl_menu_geometry_of(
      result, name_width, empty_text, help_title, help_keys);
  itl_menu_layout layout =
      itl_menu_measure_for(&geometry, tty_rows, help_title, help_keys);
  tl_completion drawn = *result;
  if (state->is_regather_armed) drawn.preview = NULL;

  return itl_menu_draw(&drawn, selected, window_start, layout, help_title,
                       help_keys, source->should_highlight,
                       source->should_show_history_lines, &geometry,
                       empty_text);
}

ITL_DEF bool
itl_menu_accept_fuzzy_path(itl_le_t      *le,
                           tl_completion *result,
                           const char    *candidate)
{
  char   query[ITL_STRING_MAX_LEN];
  size_t query_size;
  size_t start        = result->token_start;
  size_t end          = ITL_MIN(result->token_end, le->line->length);
  size_t before       = ITL_MIN(le->cursor_position, end);
  size_t query_offset = result->path_query_start - start;
  size_t suffix_count = end - before;

  if (!itl_menu_token_text(le, start, end, query, sizeof(query), &query_size) ||
      strlen(candidate) + 1 >= le->out_size - le->line->size ||
      !itl_completion_replace_token(le, result, candidate))
  {
    return false;
  }
  itl_g_undo_insert_run_open = true;
  itl_le_insert(le, itl_utf8_parse(' '));
  result->token_start = le->cursor_position;
  itl_le_insert_cstr(le, query);
  result->token_end = le->cursor_position;
  le->cursor_position -= suffix_count;
  result->path_query_start   = result->token_start + query_offset;
  itl_g_undo_insert_run_open = false;
  return true;
}

typedef enum
{
  ITL_MENU_REFILL_NARROW,
  ITL_MENU_REFILL_REGATHER,
  ITL_MENU_REFILL_REBASE,
} itl_menu_refill_kind;

ITL_DEF bool
itl_menu_refill(itl_le_t              *le,
                const itl_menu_source *source,
                itl_menu_filter_state *state,
                tl_completion         *result,
                itl_menu_refill_kind   kind)
{
  bool is_refilled = kind == ITL_MENU_REFILL_NARROW
                         ? itl_menu_narrow(le, source, state, result)
                     : kind == ITL_MENU_REFILL_REGATHER
                         ? itl_menu_regather_soon(le, source, state, result)
                         : itl_menu_rebase(le, source, state, result);

  if (!is_refilled) itl_menu_empty_candidates(result);

  return is_refilled;
}

ITL_DEF void
itl_menu_restart_rows(size_t *selected, size_t *window_start, size_t *previewed)
{
  *selected     = 0;
  *window_start = 0;
  *previewed    = (size_t) -1;
}

/* Run the candidate menu until the user accepts a candidate, dismisses it, or
   presses a key the menu does not own. The down arrow steps forward, the up
   arrow and shift tab step back, and Tab accepts. Ctrl-Enter accepts a word in
   the TAB menu and lists the resulting draft. Right opens a directory or
   chains a replacement, and otherwise moves the caret. Escape closes with the
   current edit, while ctrl-g restores the line the menu opened on. Typing and
   backspace narrow and widen the list in place, even when no rows match. Other
   keys close the menu and then do their own work on the line. The returned
   status is the one the caller must return, and it carries a
   terminating key back to the host. The source holds everything that separates
   one candidate list from another. original_line holds the line as the menu
   opened on it, for ctrl-g to restore, or NULL when no copy could be made. */
ITL_DEF tl_status_code
itl_completion_menu_loop(itl_le_t              *le,
                         const tl_completion   *initial,
                         const itl_menu_source *source,
                         const char            *original_line)
{
  tl_completion         result = *initial;
  itl_menu_filter_state state;
  size_t                selected                = 0;
  size_t                window_start            = 0;
  bool                  is_directory_navigation = false;
  size_t mouse_armed = SIZE_MAX;
  /* Only contiguous Ctrl-Right acceptances can be removed with Ctrl-Left. */
  size_t accepted_starts[ITL_UNDO_STACK_DEPTH];
  size_t accepted_count = 0;
  size_t accepted_end   = 0;

  /* The row the ghost was filled from. It starts outside the candidate range so
     the first pass fills the preview, and a regather puts it back there. */
  size_t previewed = (size_t) -1;

  /* Typing and walking into a directory both edit the line, so ctrl-g puts
     original_line back. */
  size_t original_line_size = le->line->size;
  size_t original_cursor    = le->cursor_position;
  bool   has_original_line  = original_line != NULL;
  bool   is_path_search     = false;
  bool   should_draw_menu = true;

  state.is_debounced = false;
  itl_menu_adopt_base(le, source, &state, &result);
  itl_g_tty_should_refresh_text = true;

  for (;;) {
    uint8_t          byte;
    int              key;
    tl_key_kind      kind;
    bool             is_escape;
    bool             should_continue_completion;
    bool             should_take_candidate;
    bool             should_accept_word = false;
    bool             is_directory       = false;
    bool             should_walk        = false;
    const char      *candidate          = NULL;
    itl_wait_outcome wait_outcome;

    bool search_input = is_path_search || source->should_show_history_lines;
    itl_g_menu_search_start = is_path_search ? result.path_query_start : 0;
    itl_g_menu_search_end =
        is_path_search ? result.token_end : le->line->length;
    if (search_input != itl_g_menu_search_input) {
      itl_g_menu_search_input = search_input;
      previewed               = (size_t) -1;
    }
    if (should_draw_menu) {
      window_start = itl_menu_render(le, source, &state, &result,
                                     is_path_search, selected, window_start,
                                     &previewed);
    }
    should_draw_menu = true;
    itl_frame_batch_end();
    itl_frame_batch_begin();

    if (result.has_more_paths) {
      itl_g_menu_due_ms = itl_monotonic_ms();
#if defined ITL_WIN32
      ++itl_g_menu_due_ms;
#endif
    }
    wait_outcome = itl_le_wait_for_input(le, true);
    if (wait_outcome == ITL_WAIT_FAILED) {
      return TL_ERROR;
    }
    if (wait_outcome == ITL_WAIT_REDRAW) {
      mouse_armed = SIZE_MAX;
      continue;
    }
    if (wait_outcome == ITL_WAIT_IDLE) {
      if (is_path_search && result.has_more_paths) {
        uint32_t held_id =
            result.path_row_id != NULL ? result.path_row_id(selected) : 0;
        /* A streaming search paints at most this many candidate rows. IDs
           remain valid across gathers; borrowed names do not. */
        uint32_t ids[ITL_MENU_MAX_ROWS];
        bool has_ids = result.path_row_id != NULL;
        size_t count = ITL_MIN(result.count - window_start, ITL_MENU_MAX_ROWS);
        size_t previous_flush = itl_g_flush_count;
        if (has_ids) {
          for (size_t i = 0; i < count; ++i) {
            ids[i] = result.path_row_id(window_start + i);
          }
        }
        if (!itl_menu_rebase(le, source, &state, &result)) {
          result.has_more_paths = false;
          itl_menu_empty_candidates(&result);
        }
        if (!result.has_more_paths) itl_g_menu_due_ms = 0;
        if (result.path_row_id == NULL || !has_ids ||
            result.path_row_id(selected) != held_id)
        {
          mouse_armed = SIZE_MAX;
          selected  = result.path_row_of != NULL
                          ? result.path_row_of(held_id, selected)
                          : 0;
          previewed = (size_t) -1;
        } else if (result.has_more_paths && !itl_g_tty_changed_size &&
                   previous_flush == itl_g_flush_count &&
                   window_start <= result.count &&
                   count == ITL_MIN(result.count - window_start,
                                    ITL_MENU_MAX_ROWS))
        {
          should_draw_menu = false;
          for (size_t i = 0; i < count; ++i) {
            if (result.path_row_id(window_start + i) != ids[i]) {
              should_draw_menu = true;
              break;
            }
          }
        }
        continue;
      }
      mouse_armed = SIZE_MAX;
      itl_menu_gather_due(le, source, &state, &result);
      itl_menu_restart_rows(&selected, &window_start, &previewed);
      continue;
    }

    if (!ITL_READ_BYTE(&byte)) {
      break;
    }
    if (state.is_regather_armed) {
      itl_g_menu_due_ms = itl_menu_question_due_ms(&state);
    }

    is_escape = byte == 27;
    key       = itl_esc_parse(byte);
    if (key == TL_KEY_MOUSE && !itl_g_full_screen) {
      size_t previous = selected;
      key = itl_mouse_menu_key(result.count, &selected, &mouse_armed);
      if (key == TL_KEY_MOUSE) {
        should_draw_menu = selected != previous;
        continue;
      }
    } else {
      mouse_armed = SIZE_MAX;
    }
    if (source->should_submit_on_enter &&
        (key == TL_KEY_FIND_FILE || key == (TL_KEY_TAB | TL_MOD_CTRL)))
    {
      itl_ghost_clear();
      itl_undo_close_insert_run();
      bool was_escaped = false;
      itl_menu_erase();
      itl_g_menu_search_input = false;
      itl_frame_batch_end();
      if (!itl_g_full_screen) itl_hint_release();
      itl_set_mouse_context(ITL_MOUSE_CONTEXT_OFF);
#if defined ITL_POSIX
      bool kept_modifiers = itl_g_keep_menu_modifiers;
      itl_g_keep_menu_modifiers = false;
#endif
      tl_status_code status = itl_emacs_pick_file(le, -1, &was_escaped);
#if defined ITL_POSIX
      itl_g_keep_menu_modifiers = kept_modifiers;
#endif
      if (!itl_g_full_screen) itl_hint_hold(le);
      itl_frame_batch_begin();
      if (!was_escaped) return status;
      itl_set_mouse_context(ITL_MOUSE_CONTEXT_MENU);
      previewed = (size_t) -1;
      continue;
    }
    /* In fuzzy mode plain Enter takes a candidate, never the submit path. */
    if (is_path_search && key == TL_KEY_ENTER) key = TL_KEY_TAB;
    kind = (tl_key_kind) (key & TL_MASK_KEY);
    bool is_ctrl_enter =
        source->should_submit_on_enter && key == (TL_KEY_ENTER | TL_MOD_CTRL);
    should_continue_completion =
        source->should_submit_on_enter &&
        (key == TL_KEY_RIGHT ||
         (key == (TL_KEY_RIGHT | TL_MOD_CTRL) && source->can_descend &&
          (state.is_regather_armed || is_directory_navigation ||
           result.detail_keys != NULL || result.path_row_id != NULL ||
           result.is_spec_completion)));
    should_take_candidate =
        is_ctrl_enter || kind == TL_KEY_TAB ||
        (kind == TL_KEY_ENTER && !source->should_submit_on_enter);

    /* The rows on screen while a gather is put off belong to the line before
       the last key. A key that walks or takes a row asks first for the rows
       the line has now. Tab and the walking keys stop at those rows, and a key
       that takes a row takes it from them. */
    if (state.is_regather_armed &&
        (should_take_candidate || kind == TL_KEY_DOWN || kind == TL_KEY_UP ||
         should_continue_completion))
    {
      itl_menu_gather_due(le, source, &state, &result);
      itl_menu_restart_rows(&selected, &window_start, &previewed);
      if ((kind == TL_KEY_TAB && !is_path_search) || kind == TL_KEY_DOWN ||
          kind == TL_KEY_UP)
      {
        continue;
      }
    }
    if (result.count > 0 &&
        (should_take_candidate || should_continue_completion))
    {
      size_t candidate_length;

      candidate = itl_menu_candidate_name(&result, selected);
      if (candidate == NULL) continue;
      candidate_length = strlen(candidate);
      is_directory =
          source->can_descend && candidate_length > 0 &&
          itl_byte_is_path_separator((uint8_t) candidate[candidate_length - 1]);
      should_accept_word = key == (TL_KEY_RIGHT | TL_MOD_CTRL) &&
                           result.is_spec_completion && !is_directory;
      should_walk        = should_continue_completion && is_directory &&
                           (result.path_row_id != NULL ||
                            (result.detail_keys != NULL &&
                             result.detail_keys[selected] != NULL));
      should_continue_completion =
          should_walk ||
          (should_continue_completion &&
           (key == TL_KEY_RIGHT || is_directory_navigation ||
            result.detail_keys != NULL || result.path_row_id != NULL) &&
           itl_menu_candidate_changes_token(le, &result, candidate,
                                            candidate_length));
    } else {
      should_continue_completion = false;
    }

    bool should_remove_word = key == (TL_KEY_LEFT | TL_MOD_CTRL) &&
                              accepted_count > 0 &&
                              le->cursor_position == accepted_end;

    if (!is_path_search && !should_remove_word &&
        key == (TL_KEY_LEFT | TL_MOD_CTRL) && source->can_descend)
    {
      char   exited[ITL_STRING_MAX_LEN];
      char   identity[ITL_STRING_MAX_LEN];
      size_t exited_length;

      if (!itl_menu_token_text(le, result.token_start, result.token_end, exited,
                               sizeof(exited), &exited_length))
      {
        exited_length = 0;
      }

      bool has_identity =
          exited_length != 0 && exited[0] != '\0' &&
          itl_g_directory_identity != NULL &&
          itl_g_directory_identity(exited, identity, sizeof(identity));
      itl_menu_parent_action parent = itl_menu_parent_path(
          le, &result, exited, exited_length,
          is_directory_navigation || result.detail_keys != NULL);

      if (parent == ITL_MENU_PARENT_ROOT) {
        continue;
      }

      if (parent == ITL_MENU_PARENT_ASCENDED) {
        accepted_count          = 0;
        is_directory_navigation = true;
        result.token_end        = le->cursor_position;
        itl_menu_start_word(&state);
        itl_menu_refill(le, source, &state, &result, ITL_MENU_REFILL_REBASE);
        selected = itl_menu_find_row(&result, exited, false);
        if (has_identity && result.detail_keys != NULL) {
          size_t row = itl_menu_find_row(&result, identity, true);
          if (row != result.count) selected = row;
          if (row == result.count && itl_g_same_directory_identity != NULL) {
            for (row = 0; row < result.count; ++row) {
              if (result.detail_keys[row] != NULL &&
                  itl_g_same_directory_identity(identity,
                                                result.detail_keys[row]))
              {
                selected = row;
                break;
              }
            }
          }
        }

        window_start                  = 0;
        previewed                     = (size_t) -1;
        itl_g_tty_should_refresh_text = true;
        continue;
      }
    }

    if (kind == TL_KEY_DOWN) {
      if (result.count > 0) {
        selected = selected + 1 < result.count ? selected + 1 : 0;
      }

      continue;
    }

    if (kind == TL_KEY_UP || (kind == TL_KEY_TAB && (key & TL_MOD_SHIFT) != 0))
    {
      if (result.count > 0) {
        selected = selected > 0 ? selected - 1 : result.count - 1;
      }

      continue;
    }

    if (result.count == 0 && should_take_candidate) {
      if (key == TL_KEY_TAB && result.can_search_paths && !is_path_search &&
          source->should_submit_on_enter)
      {
        itl_menu_start_word(&state);
        result.is_path_search   = true;
        result.path_query_start = 0;
        itl_menu_refill(le, source, &state, &result, ITL_MENU_REFILL_REBASE);
        is_path_search        = result.path_query_start != 0;
        result.is_path_search = is_path_search;
        selected              = 0;
        window_start          = 0;
        previewed             = (size_t) -1;
      }
      continue;
    }

    bool is_query_edit =
        is_path_search &&
        (key == TL_KEY_CHAR || kind == TL_KEY_BACKSPACE ||
         kind == TL_KEY_DELETE || kind == TL_KEY_KILL_LINE ||
         kind == TL_KEY_KILL_LINE_BEFORE || kind == TL_KEY_LEFT ||
         kind == TL_KEY_HOME || kind == TL_KEY_END);

    /* Query edits never cross into the directory being searched. */
    if (is_query_edit) {
      itl_ghost_clear();
      bool   left_fuzzy_mode = false;
      size_t before          = le->cursor_position;

      if (key == TL_KEY_CHAR) {
        if (itl_le_insert(le, itl_utf8_parse(byte))) result.token_end += 1;
      } else if (kind == TL_KEY_BACKSPACE &&
                 le->cursor_position == result.path_query_start &&
                 result.path_query_start > result.token_start)
      {
        /* The seeded root slash goes and the line keeps its dot. */
        itl_le_erase(le, 1, true);
        result.token_end--;
        result.path_query_start = 0;
        result.is_path_search   = false;
        is_path_search          = false;
        if (itl_g_close_path_search != NULL) itl_g_close_path_search();
        result.path_row_name = NULL;
        result.path_row_id   = NULL;
        result.path_row_of   = NULL;
        itl_g_menu_due_ms    = 0;
        left_fuzzy_mode      = true;
      } else if (kind == TL_KEY_KILL_LINE_BEFORE) {
        size_t start =
            before < result.path_query_start ? before : result.path_query_start;

        itl_le_erase(le, before - start, true);
        result.token_end -= before - start;
      } else if (kind == TL_KEY_KILL_LINE) {
        size_t end = before < result.token_end ? result.token_end : before;

        itl_le_erase(le, end - before, false);
        result.token_end = before;
      } else if (kind == TL_KEY_HOME) {
        le->cursor_position = result.path_query_start;
      } else if (kind == TL_KEY_END) {
        le->cursor_position = result.token_end;
      } else if (kind == TL_KEY_DELETE) {
        if (before < result.token_end) {
          size_t length = le->line->length;
          itl_le_key_handle_bounded(le, key, result.token_end - before);
          result.token_end -= length - le->line->length;
        }
      } else if (kind == TL_KEY_LEFT) {
        tl_status_code edit_code = itl_le_key_handle(le, key);

        if (edit_code != TL_SUCCESS) return edit_code;
        if (le->cursor_position < result.path_query_start)
          le->cursor_position = result.path_query_start;
      } else {
        tl_status_code edit_code = itl_le_key_handle(le, key);

        if (edit_code != TL_SUCCESS) return edit_code;
        if (le->cursor_position < before) {
          result.token_end -= before - le->cursor_position;
        }
        if (le->cursor_position < result.path_query_start)
          result.path_query_start = le->cursor_position;
      }
      if (!itl_menu_refill(le, source, &state, &result, ITL_MENU_REFILL_REBASE))
      {
        itl_g_menu_due_ms = 0;
      }
      itl_menu_restart_rows(&selected, &window_start, &previewed);
      if (left_fuzzy_mode) itl_g_tty_should_refresh_text = true;
      continue;
    }

    itl_menu_erase();
    itl_g_tty_should_refresh_text = true;
    /* The preview belongs to the rows that were just erased. No path out of
       the menu keeps it on the line. */
    itl_ghost_clear();

    if (is_path_search && !should_continue_completion &&
        (kind == TL_KEY_LEFT || kind == TL_KEY_RIGHT || kind == TL_KEY_HOME ||
         kind == TL_KEY_END))
    {
      continue;
    }
    if (source->should_submit_on_enter && !should_continue_completion &&
        !should_accept_word &&
        (kind == TL_KEY_LEFT || kind == TL_KEY_RIGHT || kind == TL_KEY_HOME ||
         kind == TL_KEY_END))
    {
      size_t         cursor_before = le->cursor_position;
      tl_status_code motion_code;

      if (should_remove_word) {
        accepted_end = accepted_starts[--accepted_count];
        itl_le_erase(le, cursor_before - accepted_end, true);
      } else {
        itl_undo_close_insert_run();
        motion_code = itl_le_key_handle(le, key);
        if (motion_code != TL_SUCCESS) {
          return motion_code;
        }
      }
      if (le->cursor_position != cursor_before) {
        itl_menu_start_word(&state);
        result.token_start = itl_le_shell_word_start(le);
        result.token_end   = le->cursor_position;
        itl_menu_refill(le, source, &state, &result, ITL_MENU_REFILL_REBASE);
        itl_menu_restart_rows(&selected, &window_start, &previewed);
      }
      itl_g_tty_should_refresh_text = true;
      continue;
    }

    if (should_take_candidate || should_continue_completion ||
        should_accept_word)
    {
      bool should_descend =
          is_directory && (should_walk || itl_g_space_after_completion !=
                                              TL_SPACE_AFTER_COMPLETION_ON);

      if (is_path_search && is_ctrl_enter) {
        if (!itl_menu_accept_fuzzy_path(le, &result, candidate)) continue;
        accepted_count                = 0;
        itl_g_tty_should_refresh_text = true;
        previewed                     = (size_t) -1;
        continue;
      }

      size_t      token_start       = result.token_start;
      const char *parent            = NULL;
      const char *path_key          = NULL;
      char       *accepted_path_key = NULL;

      if (is_ctrl_enter && !is_directory && !result.is_space_suppressed &&
          itl_g_space_after_completion != TL_SPACE_AFTER_COMPLETION_OFF &&
          result.path_parent != NULL && result.detail_keys != NULL)
      {
        path_key = result.detail_keys[selected];
        if (path_key != NULL) parent = result.path_parent(candidate);
      }

      if (!itl_completion_replace_token(le, &result, candidate)) {
        if (is_path_search && key == TL_KEY_TAB) continue;
        return TL_SUCCESS;
      }
      if (is_path_search) {
        if (key == TL_KEY_TAB) {
          if (!should_descend && !result.is_space_suppressed) {
            itl_completion_append_space(le);
          }
          return TL_SUCCESS;
        }
        if (itl_g_close_path_search != NULL) itl_g_close_path_search();
        is_path_search          = false;
        result.is_path_search   = false;
        result.path_query_start = 0;
        result.has_more_paths   = false;
        result.path_row_name    = NULL;
        result.path_row_id      = NULL;
        result.path_row_of      = NULL;
        itl_g_menu_due_ms       = 0;
      }

      if (!should_accept_word) {
        accepted_count = 0;
      }

      if (should_walk) {
        is_directory_navigation = true;
        itl_menu_start_word(&state);
        result.token_start = token_start;
        result.token_end   = le->cursor_position;
        itl_menu_refill(le, source, &state, &result, ITL_MENU_REFILL_REBASE);
        itl_menu_restart_rows(&selected, &window_start, &previewed);
        continue;
      }

      if (!is_ctrl_enter && !should_accept_word &&
          (should_continue_completion || should_descend) &&
          itl_menu_refill(le, source, &state, &result, ITL_MENU_REFILL_REBASE))
      {
        itl_menu_restart_rows(&selected, &window_start, &previewed);
        continue;
      }

      if (!is_ctrl_enter && should_descend && !source->should_stay_open) {
        itl_menu_erase();
        itl_g_tty_should_refresh_text = true;
        return TL_SUCCESS;
      }

      if (should_accept_word) {
        if (!result.is_space_suppressed) {
          itl_menu_advance_word(le, true);
        }
        if (accepted_end != token_start ||
            accepted_count == ITL_UNDO_STACK_DEPTH)
        {
          accepted_count = 0;
        }
        accepted_end = le->cursor_position;
        if (accepted_end > token_start) {
          accepted_starts[accepted_count++] = token_start;
        }
        is_directory_navigation = false;
      }
      result.should_search_siblings = false;
      if (is_ctrl_enter) {
        size_t next_word = le->cursor_position;

        if (parent != NULL &&
            strlen(parent) < le->out_size - le->line->size - 1)
        {
          size_t key_size   = strlen(path_key) + 1;
          accepted_path_key = (char *) itl_malloc(key_size);
          memcpy(accepted_path_key, path_key, key_size);
          itl_g_undo_insert_run_open = true;
          itl_le_insert(le, itl_utf8_parse(' '));
          next_word = le->cursor_position;
          itl_le_insert_cstr(le, parent);
          if (le->cursor_position < le->line->length &&
              (le->line->chars[le->cursor_position].size != 1 ||
               !ITL_CHAR_IS_SPACE(
                   le->line->chars[le->cursor_position].bytes[0])) &&
              le->line->size + 1 < le->out_size)
          {
            size_t cursor = le->cursor_position;
            itl_le_insert(le, itl_utf8_parse(' '));
            le->cursor_position = cursor;
          }
          itl_g_undo_insert_run_open    = false;
          result.should_search_siblings = true;
        }
        if (!result.should_search_siblings && !should_descend &&
            !result.is_space_suppressed)
        {
          itl_menu_advance_word(le, itl_g_space_after_completion !=
                                        TL_SPACE_AFTER_COMPLETION_OFF);
        }
        is_directory_navigation = should_descend;
        if (result.should_search_siblings) result.token_start = next_word;
      }

      if (kind == TL_KEY_TAB && !should_descend && !result.is_space_suppressed)
      {
        itl_completion_append_space(le);
      }

      /* A menu that stays open lists the word after the accepted one, or its
         no-match row when that word has no candidates, until esc closes it. */
      if (source->should_stay_open || is_ctrl_enter) {
        itl_g_tty_should_refresh_text = true;
        itl_le_tty_refresh(le);
        itl_menu_start_word(&state);
        if (!result.should_search_siblings) {
          result.token_start = le->cursor_position;
        }
        result.token_end = le->cursor_position;
        itl_menu_refill(le, source, &state, &result, ITL_MENU_REFILL_REBASE);
        itl_g_menu_is_next_word = true;
        selected                = 0;
        if (accepted_path_key != NULL) {
          size_t row = itl_menu_find_row(&result, accepted_path_key, true);
          if (row != result.count) selected = row;
          ITL_FREE(accepted_path_key);
        }
        result.should_search_siblings = false;
        window_start                  = 0;
        previewed                     = (size_t) -1;
        continue;
      }

      return TL_SUCCESS;
    }

    if (kind == TL_KEY_UNKN) {
      if ((!is_escape || source->restore_on_escape) && has_original_line) {
        itl_string_from_bytes(le->line, original_line, original_line_size);
        le->cursor_position = original_cursor <= le->line->length
                                  ? original_cursor
                                  : le->line->length;
        itl_le_tty_refresh(le);
      }

      return TL_SUCCESS;
    }

    if (kind == TL_KEY_CHAR) {
      bool should_regather =
          source->should_regather_new_words &&
          (itl_menu_opens_component(le, &result, source->can_descend) ||
           itl_menu_byte_moves_token(byte));

      accepted_count = 0;
      itl_le_insert(le, itl_utf8_parse(byte));
      if (source->should_regather_on_edit) {
        itl_menu_refill(le, source, &state, &result, ITL_MENU_REFILL_REBASE);
        itl_menu_restart_rows(&selected, &window_start, &previewed);
        continue;
      }
      result.token_end += 1;

      if ((source->should_regather_new_words &&
           itl_menu_byte_moves_token(byte)) ||
          (source->can_descend && itl_byte_is_path_separator(byte)))
      {
        itl_menu_start_word(&state);
      }

      if (should_regather ||
          (source->can_descend && itl_byte_is_path_separator(byte)))
      {
        itl_menu_refill(le, source, &state, &result, ITL_MENU_REFILL_REGATHER);
      } else {
        itl_menu_refill(le, source, &state, &result, ITL_MENU_REFILL_NARROW);
      }

      itl_menu_restart_rows(&selected, &window_start, &previewed);
      continue;
    }

    if (kind == TL_KEY_BACKSPACE) {
      size_t         cursor_before;
      size_t         erased_count;
      size_t         token_length;
      bool           did_cross_token_start;
      tl_status_code erase_code;

      if (le->cursor_position == 0) {
        previewed = (size_t) -1;
        continue;
      }

      accepted_count = 0;
      cursor_before  = le->cursor_position;
      erase_code     = itl_le_key_handle(le, key);

      if (erase_code != TL_SUCCESS) {
        return erase_code;
      }

      if (source->should_regather_on_edit) {
        itl_menu_refill(le, source, &state, &result, ITL_MENU_REFILL_REBASE);
        itl_menu_restart_rows(&selected, &window_start, &previewed);
        continue;
      }

      erased_count          = cursor_before - le->cursor_position;
      token_length          = result.token_end > result.token_start
                                  ? result.token_end - result.token_start
                                  : 0;
      did_cross_token_start = cursor_before <= result.token_start ||
                              le->cursor_position < result.token_start;

      if (did_cross_token_start) {
        itl_menu_start_word(&state);
        if (!itl_menu_regather_soon(le, source, &state, &result)) {
          itl_menu_empty_candidates(&result);
        }
      } else {
        result.token_end = erased_count >= token_length
                               ? result.token_start
                               : result.token_end - erased_count;
        if (!itl_menu_narrow(le, source, &state, &result)) {
          itl_menu_empty_candidates(&result);
        }
      }

      itl_menu_restart_rows(&selected, &window_start, &previewed);
      continue;
    }

    itl_undo_close_insert_run();
    itl_set_mouse_context(ITL_MOUSE_CONTEXT_PROMPT);
    return itl_le_key_handle(le, key);
  }

  itl_menu_erase();
  itl_g_tty_should_refresh_text = true;

  return TL_SUCCESS;
}

ITL_DEF tl_status_code
itl_completion_menu_run(itl_le_t              *le,
                        const tl_completion   *initial,
                        const itl_menu_source *source)
{
  tl_status_code status;
  char           storage[ITL_STRING_MAX_LEN];
  char          *original_line;
#if defined ITL_POSIX
  bool keep_menu_modifiers = itl_g_keep_menu_modifiers;

  itl_g_keep_menu_modifiers = source->should_submit_on_enter;
#endif

  /* A copy that cannot be allocated leaves ctrl-g to cancel in place. */
  original_line = itl_string_acquire_cstr(le->line, storage, sizeof(storage));
  itl_frame_batch_begin();
  itl_set_mouse_context(source->should_submit_on_enter ? ITL_MOUSE_CONTEXT_MENU
                                                      : ITL_MOUSE_CONTEXT_OFF);
  status = itl_completion_menu_loop(le, initial, source, original_line);
  itl_set_mouse_context(ITL_MOUSE_CONTEXT_PROMPT);
  if (itl_g_menu_search_input) {
    itl_g_menu_search_input       = false;
    itl_g_tty_should_refresh_text = true;
  }
  if (source->should_submit_on_enter && itl_g_close_path_search != NULL) {
    itl_g_close_path_search();
  }
#if defined ITL_POSIX
  itl_g_keep_menu_modifiers = keep_menu_modifiers;
#endif
  itl_frame_batch_end();
  itl_string_release_cstr(original_line, storage);

  return status;
}

/* Run the menu with the hint rows held away, so the rows it draws under the
   block never share the screen with it. */
ITL_DEF tl_status_code
itl_completion_menu(itl_le_t              *le,
                    const tl_completion   *initial,
                    const itl_menu_source *source)
{
  tl_status_code status;
  /* The full-screen menu covers the input rather than the hint rows, so the
     hints stay. */
  bool should_hold_hint = !itl_g_full_screen;

  if (should_hold_hint) {
    itl_hint_hold(le);
  }
  itl_g_menu_due_ms = 0;
  itl_menu_cache_open();
  status = itl_completion_menu_run(le, initial, source);
  itl_g_menu_is_next_word = false;
  itl_menu_cache_close();
  itl_menu_index_free(&itl_g_menu_index);
  itl_g_menu_due_ms = 0;
  if (should_hold_hint) {
    itl_hint_release();
  }

  return status;
}

/* True when the common prefix that replaced a token leaves the list the host
   gave for that token whole, so the menu can open on it without asking the
   host again. The prefix extends the replaced text byte for byte and every
   candidate opens with it, even when the token was empty: the host may have
   answered an empty line from a list that a word no longer reaches. The bytes
   the prefix adds follow the rules of typing into an open menu: a byte that
   moves the token and a path separator send the menu back to the host. */
ITL_DEF bool
itl_completion_prefix_keeps_list(const tl_completion *result,
                                 const char          *replaced,
                                 size_t               replaced_len)
{
  const char *prefix = result->longest_common_prefix;
  size_t      prefix_len;
  size_t      position;
  size_t      index;

  if (prefix == NULL || result->candidates == NULL) {
    return false;
  }

  prefix_len = strlen(prefix);
  if (prefix_len <= replaced_len || memcmp(prefix, replaced, replaced_len) != 0)
  {
    return false;
  }

  for (position = replaced_len; position < prefix_len; ++position) {
    uint8_t byte = (uint8_t) prefix[position];

    if (itl_menu_byte_moves_token(byte) || itl_byte_is_path_separator(byte)) {
      return false;
    }
  }

  for (index = 0; index < result->count; ++index) {
    if (strncmp(result->candidates[index], prefix, prefix_len) != 0) {
      return false;
    }
  }

  return true;
}

/* Gather the list that follows a token the line just completed, with the
   loading frame allowed under the new word. The line is repainted first, so the
   frame sits under the text it belongs to, and the frame is taken down again
   before the menu draws its rows. */
ITL_DEF bool
itl_completion_gather_following(itl_le_t              *le,
                                const itl_menu_source *source,
                                tl_completion         *out)
{
  bool is_framed_early =
      source->should_show_loading && itl_g_idle_callback == NULL;
  bool is_gathered;

  itl_g_tty_should_refresh_text = true;
  itl_le_tty_refresh(le);
  is_gathered = itl_menu_gather_framed(le, source, true, out);
  if (is_framed_early || itl_g_regather_is_drawn) {
    itl_menu_erase();
  }

  return is_gathered;
}

/* Handle the TAB key when a completion callback is registered. Replace the
   whole token under the cursor with the longest common prefix when that prefix
   extends the token, and when several candidates remain and the prefix did not
   grow, present them below the prompt. A single candidate replaces the token
   outright, since it is the one full replacement. Returns true when it handled
   the key, false when the host should fall back to the default TAB behavior.
   out_code receives the status the caller must return, which is TL_SUCCESS
   unless the menu re-dispatched a key that terminates the line. */
ITL_DEF void
itl_le_flash(itl_le_t *le)
{
  if (!itl_term_supports_decorations()) return;

  itl_g_tty_flash_active        = true;
  itl_g_tty_should_refresh_text = true;
  itl_le_tty_refresh(le);
  itl_flash_sleep();
  itl_g_tty_flash_active        = false;
  itl_g_tty_should_refresh_text = true;
  itl_le_tty_refresh(le);
}

ITL_DEF bool
itl_completion_handle_tab(itl_le_t *le, tl_status_code *out_code)
{
  static const itl_menu_source completion_source = {
      itl_menu_regather,
      true,
      true,
      true,
      true,
      false,
      false,
      "selecting completions",
      "enter to run, tab to accept, esc to close, ctrl-g to restore",
      "tab to accept, esc to close, ctrl-g to restore",
      true,
      true,
      true,
      false,
      false};
  char          storage[ITL_STRING_MAX_LEN];
  char         *line_cstr;
  tl_completion result;
  size_t        token_len, lcp_len;
  bool          is_loading_drawn = false;
  bool          is_abandoned;

  memset(&result, 0, sizeof(result));
  *out_code = TL_SUCCESS;

  if (itl_g_complete_callback == NULL) {
    return false;
  }
  line_cstr = itl_string_acquire_cstr(le->line, storage, sizeof(storage));
  if (line_cstr == NULL) {
    return false;
  }
  itl_g_loading_source =
      itl_g_completion_menu_enabled ? &completion_source : NULL;
  itl_g_loading_is_menu_reload = false;
  if (itl_g_loading_source != NULL && itl_g_idle_callback == NULL) {
    itl_loading_frame_draw(le);
    is_loading_drawn = true;
  }
  int itl_completion_handled = itl_complete_gather(
      le, line_cstr, &result, true, &is_abandoned, &is_loading_drawn);
  itl_string_release_cstr(line_cstr, storage);
  itl_g_loading_source = NULL;
  itl_ghost_clear();
  itl_g_ghost_sticky_target[0] = '\0';
  if (is_abandoned) {
    if (is_loading_drawn) {
      itl_menu_erase();
    }
    itl_g_tty_should_refresh_text = true;
    return true;
  }
  if (!itl_completion_handled || result.count == 0) {
    if (is_loading_drawn) {
      itl_menu_erase();
    }
    if (itl_g_completion_menu_enabled && result.can_search_paths) {
      *out_code = itl_completion_menu(le, &result, &completion_source);
      return true;
    }
    itl_le_flash(le);
    return true;
  }

  /* a lone candidate can replace the token even when it does not extend it. */
  if (result.count == 1) {
    if (result.is_initial_insert) {
      result.token_end = result.token_start;
    }
    if (is_loading_drawn) {
      itl_menu_erase();
    }
    if (!itl_completion_replace_token(le, &result, result.candidates[0])) {
      return true;
    }
    if (!result.is_space_suppressed) {
      itl_completion_append_space(le);
    }
    itl_g_tty_should_refresh_text = true;
    if (itl_g_completion_menu_enabled) {
      tl_completion following = ITL_ZERO_INIT;

      if (!itl_completion_gather_following(le, &completion_source, &following))
      {
        itl_menu_empty_candidates(&following);
        following.token_start = le->cursor_position;
        following.token_end   = le->cursor_position;
      }
      itl_g_menu_is_next_word = true;
      *out_code = itl_completion_menu(le, &following, &completion_source);
      itl_g_menu_is_next_word = false;
    }
    itl_g_tty_should_refresh_text = true;
    return true;
  }

  token_len =
      !result.is_initial_insert && result.token_end >= result.token_start
          ? result.token_end - result.token_start
          : 0;
  lcp_len = result.longest_common_prefix != NULL
                ? tl_utf8_strlen(result.longest_common_prefix)
                : 0;

  /* Replace the token with the common prefix when that prefix is longer than
     the token, which grows the token toward the candidates. The menu then
     opens on the list already gathered when the prefix only narrows it, and
     asks the host again otherwise. */
  if (lcp_len > token_len) {
    tl_completion replacement = result;
    char          replaced[ITL_STRING_MAX_LEN];
    size_t        replaced_len = 0;
    bool          is_list_kept =
        result.is_initial_insert ||
        (itl_menu_token_text(le, result.token_start, result.token_end, replaced,
                             sizeof(replaced), &replaced_len) &&
         itl_completion_prefix_keeps_list(&result, replaced, replaced_len));

    if (is_loading_drawn) {
      itl_menu_erase();
    }
    if (result.is_initial_insert) {
      replacement.token_end = replacement.token_start;
    }
    if (!itl_completion_replace_token(le, &replacement,
                                      result.longest_common_prefix))
    {
      is_list_kept = false;
    }
    itl_g_tty_should_refresh_text = true;
    if (itl_g_completion_menu_enabled) {
      tl_completion remaining = ITL_ZERO_INIT;

      if (is_list_kept) {
        remaining                   = result;
        remaining.token_end         = result.is_initial_insert
                                          ? result.token_end + lcp_len
                                          : le->cursor_position;
        remaining.is_initial_insert = false;
      } else if (!itl_completion_gather_following(le, &completion_source,
                                                  &remaining))
      {
        remaining.count = 0;
      }
      if (remaining.count > 1) {
        *out_code = itl_completion_menu(le, &remaining, &completion_source);
      }
    }
    return true;
  }

  /* The prefix did not grow the token. A second TAB presents the candidates.
     The menu owns the keys until it closes. Without it the candidates are
     printed as a static column list. */
  if (itl_g_completion_menu_enabled) {
    *out_code = itl_completion_menu(le, &result, &completion_source);
    return true;
  }

  itl_completion_print_list(&result,
                            itl_menu_anchor_column_of(le, result.token_start));
  return true;
}

/* List the history entries that match the line and let the menu keys pick one.
   The line is the search query. Typing narrows the list in place and accepting
   replaces the whole line with the entry. An empty history leaves the line
   alone, and a query nothing matches opens the menu on its no-match row, so
   an erase can still widen the search. Returns the status the caller must
   return. */
ITL_DEF tl_status_code
itl_history_menu(itl_le_t *le, tl_completion *result)
{
  static const itl_menu_source history_source = {
      itl_history_menu_gather,
      false,
      false,
      false,
      false,
      true,
      true,
      "incremental history search",
      "enter or tab to accept, esc or ctrl-g to cancel",
      "enter or tab to accept, esc or ctrl-g to cancel",
      false,
      false,
      false,
      true,
      true};

  char          original_line[ITL_STRING_MAX_LEN];
  char          resulting_line[ITL_STRING_MAX_LEN];
  size_t        original_size = le->line->size;
  bool          has_original_line =
      itl_string_to_cstr(le->line, original_line, sizeof(original_line)) ==
      TL_SUCCESS;
  tl_status_code status;

  if (result->count == 0) {
    if (le->line->length == 0 || itl_history_search_count() == 0 ||
        (!itl_g_history_search_snapshot.is_active &&
         itl_g_history_path == NULL))
    {
      return TL_SUCCESS;
    }
    itl_menu_empty_candidates(result);
    result->token_start = 0;
    result->token_end   = le->line->length;
  }

  status = itl_completion_menu(le, result, &history_source);
  if (itl_g_history_search_snapshot.is_active && has_original_line &&
      itl_string_to_cstr(le->line, resulting_line, sizeof(resulting_line)) ==
          TL_SUCCESS &&
      (le->line->size != original_size ||
       memcmp(original_line, resulting_line, original_size) != 0))
  {
    le->history_selected_index = ITL_HISTORY_NONE;
  }

  return status;
}

#define ITL_KILL_RING_SIZE 16

/* The editing command a key performed, so the next key knows whether it
   continues a kill, a yank, or a last-argument walk. */
typedef enum
{
  ITL_LE_ACTION_NONE = 0,
  ITL_LE_ACTION_KILL,
  ITL_LE_ACTION_YANK,
  ITL_LE_ACTION_LAST_ARGUMENT
} itl_le_action_kind;

/* The kill ring keeps the newest kills across lines. kill_ring_newest is the
   slot of the newest entry once kill_ring_count is nonzero. */
ITL_DEF ITL_THREAD_LOCAL itl_string_t *itl_g_kill_ring[ITL_KILL_RING_SIZE] =
    ITL_ZERO_INIT;
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_kill_ring_count  = 0;
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_kill_ring_newest = 0;
/* How many entries back from the newest the yanked text came from. */
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_kill_ring_yank_distance = 0;

ITL_DEF ITL_THREAD_LOCAL itl_le_action_kind itl_g_le_action =
    ITL_LE_ACTION_NONE;
/* The span a yank or a last-argument insertion put into the line, which the
   next Alt-Y or Alt-. replaces. */
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_le_inserted_start  = 0;
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_le_inserted_length = 0;
/* How many entries back from the newest the inserted last argument came
   from. */
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_last_argument_distance = 0;

ITL_DEF void
itl_kill_ring_free(void)
{
  size_t i;

  for (i = 0; i < ITL_KILL_RING_SIZE; ++i) {
    if (itl_g_kill_ring[i] != NULL) {
      ITL_STRING_FREE(itl_g_kill_ring[i]);
      itl_g_kill_ring[i] = NULL;
    }
  }

  itl_g_kill_ring_count         = 0;
  itl_g_kill_ring_newest        = 0;
  itl_g_kill_ring_yank_distance = 0;
  itl_g_le_action               = ITL_LE_ACTION_NONE;
}

ITL_DEF itl_string_t *
itl_kill_ring_at_distance(size_t distance)
{
  TL_ASSERT(distance < itl_g_kill_ring_count);
  return itl_g_kill_ring[(itl_g_kill_ring_newest + ITL_KILL_RING_SIZE -
                          distance) %
                         ITL_KILL_RING_SIZE];
}

/* Copies the span [from, to) of the line into the kill ring. A kill that
   follows another kill grows the newest entry, at its end for a forward kill
   and at its start for a backward one, so the entry holds the text as the line
   did. */
ITL_DEF void
itl_kill_ring_save(const itl_string_t *line,
                   size_t              from,
                   size_t              to,
                   bool                is_backward,
                   bool                should_append)
{
  itl_string_t *entry;
  size_t        i;

  if (from >= to) {
    return;
  }

  if (!should_append || itl_g_kill_ring_count == 0) {
    if (itl_g_kill_ring_count > 0) {
      itl_g_kill_ring_newest =
          (itl_g_kill_ring_newest + 1) % ITL_KILL_RING_SIZE;
    }
    if (itl_g_kill_ring_count < ITL_KILL_RING_SIZE) {
      itl_g_kill_ring_count += 1;
    }
    if (itl_g_kill_ring[itl_g_kill_ring_newest] == NULL) {
      itl_g_kill_ring[itl_g_kill_ring_newest] = itl_string_alloc();
    }
    itl_g_kill_ring[itl_g_kill_ring_newest]->length = 0;
    itl_g_kill_ring[itl_g_kill_ring_newest]->size   = 0;
  }

  entry = itl_g_kill_ring[itl_g_kill_ring_newest];
  for (i = from; i < to; ++i) {
    itl_string_insert(entry, is_backward ? i - from : entry->length,
                      line->chars[i]);
  }
}

/* Erases count characters next to the cursor and saves them in the kill ring.
   The previous action decides whether the kill grows the newest entry. */
ITL_DEF void
itl_le_kill(itl_le_t          *le,
            size_t             count,
            bool               backwards,
            itl_le_action_kind previous_action)
{
  size_t from;
  size_t to;

  if (le->cursor_position > le->line->length) {
    le->cursor_position = le->line->length;
  }

  if (backwards) {
    if (count > le->cursor_position) {
      count = le->cursor_position;
    }
    from = le->cursor_position - count;
    to   = le->cursor_position;
  } else {
    if (count > le->line->length - le->cursor_position) {
      count = le->line->length - le->cursor_position;
    }
    from = le->cursor_position;
    to   = le->cursor_position + count;
  }

  itl_kill_ring_save(le->line, from, to, backwards,
                     previous_action == ITL_LE_ACTION_KILL);
  itl_le_erase(le, count, backwards);
  itl_g_le_action = ITL_LE_ACTION_KILL;
}

/* Opens one undo step for an edit that is not a typed insertion. */
ITL_DEF void
itl_le_begin_edit(itl_le_t *le)
{
  itl_history_reset_after_edit(le);
  itl_undo_push_closed(le);
}

/* Replaces the span the previous yank or last-argument insertion put into the
   line with text, keeping as much of it as the output buffer holds. */
ITL_DEF void
itl_le_replace_inserted(itl_le_t *le, const itl_string_t *text)
{
  itl_string_t prefix = *text;

  if (itl_g_le_inserted_start > le->line->length) {
    itl_g_le_inserted_start = le->line->length;
  }
  if (itl_g_le_inserted_length > le->line->length - itl_g_le_inserted_start) {
    itl_g_le_inserted_length = le->line->length - itl_g_le_inserted_start;
  }

  itl_string_erase(le->line, itl_g_le_inserted_start, itl_g_le_inserted_length,
                   false);
  le->cursor_position      = itl_g_le_inserted_start;

  if (le->line->size >= le->out_size) {
    prefix.length = 0;
  } else if (prefix.size >= le->out_size - le->line->size) {
    size_t available = le->out_size - le->line->size - 1;
    prefix.size = 0;
    for (prefix.length = 0; prefix.length < text->length; ++prefix.length) {
      size_t size = text->chars[prefix.length].size;
      if (size > available - prefix.size) break;
      prefix.size += size;
    }
  }

  if (prefix.length != 0) {
    itl_undo_splice(le->line, le->cursor_position, 0, &prefix);
    le->cursor_position += prefix.length;
  }
  itl_g_le_inserted_length = prefix.length;
}

ITL_DEF void
itl_le_yank(itl_le_t *le)
{
  if (itl_g_kill_ring_count == 0) {
    itl_g_tty_should_refresh_text = false;
    return;
  }

  itl_le_begin_edit(le);
  itl_g_kill_ring_yank_distance = 0;
  itl_g_le_inserted_start       = le->cursor_position;
  itl_g_le_inserted_length      = 0;
  itl_le_replace_inserted(le, itl_kill_ring_at_distance(0));
  itl_g_le_action = ITL_LE_ACTION_YANK;
}

/* Alt-Y right after a yank swaps the yanked text for the next older kill and
   wraps around to the newest after the oldest. The whole yank stays one undo
   step. */
ITL_DEF void
itl_le_yank_pop(itl_le_t *le, itl_le_action_kind previous_action)
{
  if (previous_action != ITL_LE_ACTION_YANK || itl_g_kill_ring_count == 0) {
    itl_g_tty_should_refresh_text = false;
    return;
  }

  itl_g_kill_ring_yank_distance =
      (itl_g_kill_ring_yank_distance + 1) % itl_g_kill_ring_count;
  itl_le_replace_inserted(
      le, itl_kill_ring_at_distance(itl_g_kill_ring_yank_distance));
  itl_g_le_action = ITL_LE_ACTION_YANK;
}

ITL_DEF bool
itl_char_is_regional_indicator(itl_utf8_t ch)
{
  uint32_t cp;

  if (ch.size != 4) {
    return false;
  }

  cp = itl_utf8_codepoint(ch);
  return cp >= 0x1F1E6 && cp <= 0x1F1FF;
}

/* Whether the character at position draws on the cell of the one before it,
   so the two form one grapheme. That holds for a combining mark, a variation
   selector, a zero-width joiner, an emoji skin tone modifier, the character
   after a zero-width joiner, and the second regional indicator of a flag. */
ITL_DEF bool
itl_line_char_joins_previous(const itl_string_t *line, size_t position)
{
  itl_utf8_t ch              = line->chars[position];
  size_t     indicator_count = 0;

  if (position == 0 || ch.size == 1 || itl_char_has_visible_notation(ch)) {
    return false;
  }
  if (itl_char_width(ch) == 0 ||
      itl_char_is_zero_width_joiner(line->chars[position - 1]))
  {
    return true;
  }
  if (!itl_char_is_regional_indicator(ch)) {
    return false;
  }

  while (indicator_count < position &&
         itl_char_is_regional_indicator(
             line->chars[position - indicator_count - 1]))
  {
    indicator_count += 1;
  }

  return indicator_count % 2 == 1;
}

/* The start of the grapheme that holds the character at position. */
ITL_DEF size_t
itl_le_grapheme_start(const itl_string_t *line, size_t position)
{
  while (position > 0 && itl_line_char_joins_previous(line, position)) {
    position -= 1;
  }

  return position;
}

/* The end of the grapheme that starts at position. */
ITL_DEF size_t
itl_le_grapheme_end(const itl_string_t *line, size_t position)
{
  position += 1;
  while (position < line->length &&
         itl_line_char_joins_previous(line, position))
  {
    position += 1;
  }

  return position;
}

ITL_DEF void
itl_chars_reverse(itl_utf8_t *chars, size_t start, size_t end)
{
  itl_utf8_t held;

  while (start + 1 < end) {
    end -= 1;
    held         = chars[start];
    chars[start] = chars[end];
    chars[end]   = held;
    start += 1;
  }
}

/* Swaps the grapheme before the cursor with the one under it and steps past
   both, so a combining mark stays on its base character. At the end of the
   line the last two graphemes are swapped. */
ITL_DEF void
itl_le_transpose_chars(itl_le_t *le)
{
  itl_utf8_t *chars = le->line->chars;
  size_t      at    = le->cursor_position;
  size_t      first_start, second_start, second_end;

  if (le->line->length < 2 || at == 0) {
    itl_g_tty_should_refresh_text = false;
    return;
  }
  if (at >= le->line->length) {
    at = le->line->length - 1;
  }

  second_start = itl_le_grapheme_start(le->line, at);
  if (second_start == 0) {
    itl_g_tty_should_refresh_text = false;
    return;
  }
  second_end  = itl_le_grapheme_end(le->line, second_start);
  first_start = itl_le_grapheme_start(le->line, second_start - 1);

  itl_le_begin_edit(le);
  itl_chars_reverse(chars, first_start, second_start);
  itl_chars_reverse(chars, second_start, second_end);
  itl_chars_reverse(chars, first_start, second_end);
  le->cursor_position = second_end;
}

#define ITL_LE_IS_WORD_CHAR(ch) ((ch).size > 1 || isalnum((ch).bytes[0]))

ITL_DEF size_t
itl_le_word_end_from(const itl_string_t *line, size_t i)
{
  while (i < line->length && !ITL_LE_IS_WORD_CHAR(line->chars[i])) {
    i += 1;
  }
  while (i < line->length && ITL_LE_IS_WORD_CHAR(line->chars[i])) {
    i += 1;
  }

  return i;
}

ITL_DEF size_t
itl_le_word_start_from(const itl_string_t *line, size_t i)
{
  while (i > 0 && !ITL_LE_IS_WORD_CHAR(line->chars[i - 1])) {
    i -= 1;
  }
  while (i > 0 && ITL_LE_IS_WORD_CHAR(line->chars[i - 1])) {
    i -= 1;
  }

  return i;
}

/* Swaps the word before the cursor with the word after it and leaves the
   cursor after both. At the end of the line the last two words are swapped
   and trailing blanks stay where they are. */
ITL_DEF void
itl_le_transpose_words(itl_le_t *le)
{
  itl_string_t *line         = le->line;
  size_t        second_start = itl_le_word_start_from(
      line, itl_le_word_end_from(line, le->cursor_position));
  size_t second_end  = itl_le_word_end_from(line, second_start);
  size_t first_start = itl_le_word_start_from(line, second_start);
  size_t first_end   = itl_le_word_end_from(line, first_start);
  size_t second_length;
  size_t gap_end;

  if (first_start == second_start || second_start < first_end) {
    itl_g_tty_should_refresh_text = false;
    return;
  }

  /* Reversing the whole span and then each of its three parts swaps the
     words around the gap. */
  second_length = second_end - second_start;
  gap_end       = first_start + second_length + (second_start - first_end);
  itl_le_begin_edit(le);
  itl_chars_reverse(line->chars, first_start, second_end);
  itl_chars_reverse(line->chars, first_start, first_start + second_length);
  itl_chars_reverse(line->chars, first_start + second_length, gap_end);
  itl_chars_reverse(line->chars, gap_end, second_end);
  le->cursor_position = second_end;
}

/* Finds the last word of a history entry. Quotes and backslashes keep their
   blanks inside the word, so a quoted argument comes back whole. */
ITL_DEF bool
itl_last_word_span(const char *text,
                   size_t      size,
                   size_t     *out_start,
                   size_t     *out_end)
{
  size_t i;
  size_t word_start = 0;
  bool   is_in_word = false;
  bool   has_word   = false;
  char   quote      = 0;

  for (i = 0; i < size; ++i) {
    char ch       = text[i];
    bool is_blank = ch == ' ' || ch == '\t' || ch == '\n';

    if (!is_in_word) {
      if (is_blank) {
        continue;
      }
      is_in_word = true;
      word_start = i;
    }

    if (quote != 0) {
      if (ch == quote) {
        quote = 0;
      } else if (ch == '\\' && quote == '"' && i + 1 < size) {
        i += 1;
      }
      continue;
    }

    if (ch == '\\') {
      if (i + 1 < size) {
        i += 1;
      }
      continue;
    }
    if (ch == '\'' || ch == '"') {
      quote = ch;
      continue;
    }
    if (is_blank) {
      *out_start = word_start;
      *out_end   = i;
      has_word   = true;
      is_in_word = false;
    }
  }

  if (is_in_word) {
    *out_start = word_start;
    *out_end   = size;
    has_word   = true;
  }

  return has_word;
}

/* Forget the span the last yank or last-argument insertion put into the line,
   so no later Alt-Y or Alt-. replaces text it did not insert. */
ITL_DEF void
itl_le_end_insertion_walk(void)
{
  itl_g_le_action          = ITL_LE_ACTION_NONE;
  itl_g_le_inserted_start  = 0;
  itl_g_le_inserted_length = 0;
}

/* Alt-. inserts the last word of the newest history entry. Pressed again right
   away, it replaces that word with the last word of the entry before, and an
   entry with no word or with a word that is not UTF-8 is skipped. Past the
   oldest entry the line stays and the walk stays open. */
ITL_DEF void
itl_le_insert_last_argument(itl_le_t *le, itl_le_action_kind previous_action)
{
  char         decoded[ITL_STRING_MAX_LEN + 1];
  size_t       decoded_size = 0;
  size_t       word_start   = 0;
  size_t       word_end     = 0;
  size_t       distance     = 0;
  bool         is_repeat    = previous_action == ITL_LE_ACTION_LAST_ARGUMENT;
  bool         has_word     = false;
  itl_string_t word;

  if (is_repeat) {
    itl_g_le_action = ITL_LE_ACTION_LAST_ARGUMENT;
    distance        = itl_g_last_argument_distance + 1;
  }

  if (!itl_history_ensure_read_buffer()) {
    itl_g_tty_should_refresh_text = false;
    return;
  }

  itl_string_init(&word);
  for (; distance < itl_g_history_count; ++distance) {
    size_t offset =
        itl_history_index_to_offset(itl_g_history_count - 1 - distance);
    if (itl_history_decode_entry_buffered(offset, decoded, sizeof(decoded),
                                          &decoded_size) &&
        itl_last_word_span(decoded, decoded_size, &word_start, &word_end) &&
        itl_string_from_bytes(&word, decoded + word_start,
                              word_end - word_start))
    {
      has_word = true;
      break;
    }
  }

  if (!has_word) {
    ITL_FREE(word.chars);
    itl_g_tty_should_refresh_text = false;
    return;
  }

  itl_g_le_action = ITL_LE_ACTION_LAST_ARGUMENT;
  if (!is_repeat) {
    itl_le_begin_edit(le);
    itl_g_le_inserted_start  = le->cursor_position;
    itl_g_le_inserted_length = 0;
  }
  itl_g_last_argument_distance = distance;
  itl_le_replace_inserted(le, &word);
  ITL_FREE(word.chars);
}

/* Copies the line into the host's output buffer, false when it does not fit. */
ITL_DEF bool
itl_le_copy_out(itl_le_t *le)
{
  return itl_string_to_cstr(le->line, le->out_buf, le->out_size) == TL_SUCCESS;
}

/* Ctrl-X Ctrl-E hands the line to the host's editor. The edited text replaces
   the whole line as one undo step, and text that is not UTF-8 or does not fit
   the output buffer leaves the line alone. */
ITL_DEF void
itl_le_edit_external(itl_le_t *le)
{
  const char  *edited = NULL;
  size_t       edited_size;
  itl_string_t replacement;
  bool         is_edited;

  if (itl_g_edit_callback == NULL) {
    itl_g_tty_should_refresh_text = false;
    return;
  }
  if (!itl_le_copy_out(le)) {
    return;
  }

  itl_hint_hold(le);
  /* The full-screen layout runs on the alternate screen, which an editor that
     takes the alternate screen itself would leave on its way out, so the
     editor runs from the main screen and the layout returns afterwards. */
  if (itl_g_full_screen) {
    itl_tty_write_mouse_mode(false);
    ITL_TRY(itl_tty_write("\x1b[?1049l", 8) != -1, {});
  }
  is_edited = itl_g_edit_callback(le->out_buf, &edited) > 0 && edited != NULL;
  if (itl_g_full_screen) {
    ITL_TRY(itl_tty_write("\x1b[?1049h", 8) != -1, {});
    itl_tty_write_mouse_mode(true);
    itl_le_invalidate_prev_frame();
  }
  itl_hint_release();
  if (!is_edited) {
    return;
  }

  edited_size = strlen(edited);
  itl_string_init(&replacement);
  if (edited_size < le->out_size &&
      itl_string_from_bytes(&replacement, edited, edited_size))
  {
    itl_le_begin_edit(le);
    itl_string_copy(le->line, &replacement);
    le->cursor_position = le->line->length;
  } else {
    strcpy(itl_g_editor_message,
           "the edited text is too long or not valid UTF-8");
  }
  ITL_FREE(replacement.chars);
}

/* Whether the buffer differs from the text of tl_set_saved_text. */
ITL_DEF bool
itl_le_is_unsaved(const itl_le_t *le)
{
  return itl_g_saved_text != NULL &&
         !itl_string_equal_bytes(le->line, itl_g_saved_text,
                                 strlen(itl_g_saved_text));
}

/* An edited buffer of several lines, none of them joined by a backslash, is
   easy to lose, so leaving it for history or submitting it takes a second
   press. A recalled entry left as it was takes one. A file host's buffer
   takes a second press whenever it differs from the saved text. */
ITL_DEF bool
itl_le_should_confirm(const itl_le_t *le)
{
  bool   has_line_break = false;
  size_t i;

  if (itl_g_saved_text != NULL) {
    return itl_le_is_unsaved(le);
  }
  if (le->history_selected_index != ITL_HISTORY_NONE) {
    return false;
  }
  for (i = 0; i < le->line->length; ++i) {
    if (le->line->chars[i].size != 1 || le->line->chars[i].bytes[0] != '\n') {
      continue;
    }
    if (i > 0 && ITL_LE_IS_BACKSLASH(le->line->chars[i - 1])) {
      return false;
    }
    has_line_break = true;
  }

  return has_line_break;
}

/* Returns true when the previous key was kind. Otherwise kind waits and
   message shows on the hint rows. */
ITL_DEF bool
itl_le_confirm_press(int kind, const char *message)
{
  if (itl_g_confirm_key == kind && itl_g_confirm_serial + 1 == itl_g_key_serial)
  {
    itl_g_confirm_key = 0;
    return true;
  }
  itl_g_confirm_key    = kind;
  itl_g_confirm_serial = itl_g_key_serial;
  strncpy(itl_g_editor_message, message, sizeof(itl_g_editor_message) - 1);
  itl_g_tty_should_refresh_text = true;

  return false;
}

/* Returns true when kind may act, either because the buffer needs no second
   press or because the previous key was the same one. */
ITL_DEF bool
itl_le_confirm(const itl_le_t *le, int kind, const char *message)
{
  return !itl_le_should_confirm(le) || itl_le_confirm_press(kind, message);
}

/* Returns true when kind may leave the buffer, either because it holds the
   saved text or because the previous key was the same one. key_label is how
   the hint spells kind. */
ITL_DEF bool
itl_le_confirm_discard(const itl_le_t *le, int kind, const char *key_label)
{
  char message[96];

  if (!itl_le_is_unsaved(le)) {
    return true;
  }
  strcpy(message, "unsaved changes\n");
  strncat(message, key_label, sizeof(message) - strlen(message) - 24);
  strcat(message, " again to discard them");

  return itl_le_confirm_press(kind, message);
}

/* Hands the buffer to the save callback and shows the message it leaves.
   Returns whether the save succeeded. */
ITL_DEF bool
itl_le_save(const itl_le_t *le)
{
  char       *text    = (char *) itl_malloc(le->line->size + 1);
  const char *message = NULL;
  bool        is_saved;

  itl_string_to_cstr(le->line, text, le->line->size + 1);
  is_saved = itl_g_save_callback(text, &message) != 0;
  ITL_FREE(text);
  if (message != NULL && strchr(message, '\n') == NULL) {
    strncpy(itl_g_save_message, message, sizeof(itl_g_save_message) - 1);
    itl_g_save_message[sizeof(itl_g_save_message) - 1] = '\0';
  } else if (message != NULL) {
    strncpy(itl_g_editor_message, message, sizeof(itl_g_editor_message) - 1);
    itl_g_editor_message[sizeof(itl_g_editor_message) - 1] = '\0';
  }
  itl_g_tty_should_refresh_text = true;

  return is_saved;
}

typedef enum
{
  ITL_CASE_UPPER,
  ITL_CASE_LOWER,
  ITL_CASE_CAPITAL,
} itl_case_change;

/* Changes the case of the ASCII letters from the cursor to the end of the
   next word, as one undo step, and leaves the cursor after the word. With
   ITL_CASE_CAPITAL the first letter is raised and the others lowered. */
ITL_DEF void
itl_le_change_word_case(itl_le_t *le, itl_case_change change)
{
  /* As in emacs, the word starts at the first word character after the
     cursor and ends where the word characters do. */
  size_t end             = itl_le_word_end_from(le->line, le->cursor_position);
  bool   is_first_letter = true;
  size_t i;

  if (end == le->cursor_position) {
    return;
  }
  itl_le_begin_edit(le);
  for (i = le->cursor_position; i < end; ++i) {
    itl_utf8_t *ch = &le->line->chars[i];

    if (ch->size != 1 || !isalpha(ch->bytes[0])) {
      continue;
    }
    if (change == ITL_CASE_UPPER ||
        (change == ITL_CASE_CAPITAL && is_first_letter))
    {
      ch->bytes[0] = (uint8_t) toupper(ch->bytes[0]);
    } else {
      ch->bytes[0] = (uint8_t) tolower(ch->bytes[0]);
    }
    is_first_letter = false;
  }
  le->cursor_position           = end;
  itl_g_tty_should_refresh_text = true;
}

/* Deletes the spaces and tabs on both sides of the cursor as one undo
   step. */
ITL_DEF void
itl_le_delete_spaces(itl_le_t *le)
{
  size_t start = le->cursor_position;
  size_t end   = le->cursor_position;

  while (start > 0 && ITL_LE_IS_BLANK(le->line->chars[start - 1])) {
    start -= 1;
  }
  while (end < le->line->length && ITL_LE_IS_BLANK(le->line->chars[end])) {
    end += 1;
  }
  if (start == end) {
    return;
  }
  le->cursor_position = start;
  itl_le_erase(le, end - start, false);
}

/* Scrolls the window of the full-screen layout three rows for a wheel report,
   and moves the caret only as far as it takes to stay inside the window. Any
   other report is left to the caller. */
ITL_DEF bool
itl_le_mouse_scroll(itl_le_t *le)
{
  size_t           cols = itl_g_tty_prev_cols > 0 ? itl_g_tty_prev_cols : 80;
  itl_le_metrics_t m;
  size_t           view_rows, last_top, view_top, row;

  if (!itl_g_full_screen || (itl_g_mouse_button & 64u) == 0) {
    return false;
  }

  m         = itl_le_compute_metrics(le, cols);
  view_rows = itl_le_view_rows(itl_g_tty_prev_rows);
  last_top  = m.total_rows > view_rows ? m.total_rows - view_rows : 0;
  view_top  = itl_g_view_top_row;

  if ((itl_g_mouse_button & 1u) != 0) {
    view_top = view_top + 3 < last_top ? view_top + 3 : last_top;
  } else {
    view_top = view_top > 3 ? view_top - 3 : 0;
  }
  itl_g_view_top_row            = view_top;
  itl_g_tty_should_refresh_text = true;
  if (m.cursor_row >= view_top && m.cursor_row < view_top + view_rows) {
    return true;
  }
  row = m.cursor_row < view_top ? view_top : view_top + view_rows - 1;
  if (row < le->prompt_rows) {
    row = le->prompt_rows;
  }
  if (row >= m.total_rows) {
    row = m.total_rows - 1;
  }
  le->cursor_position = itl_le_index_at_visual(le, cols, row, m.cursor_col);

  return true;
}

/* A prompt maps absolute mouse rows through its reported caret position;
   the full-screen layout starts below a fixed title. */
ITL_DEF bool
itl_le_mouse_index(itl_le_t *le, size_t *index)
{
  size_t cols = itl_g_tty_prev_cols > 0 ? itl_g_tty_prev_cols : 80;
  size_t row, column;

  if (!itl_g_mouse_is_press || (itl_g_mouse_button & (3u | 64u)) != 0) {
    return false;
  }
  if (itl_g_full_screen) {
    size_t top = 1 + itl_full_screen_title_rows();
    if (itl_g_mouse_row < top ||
        itl_g_mouse_row - top >= itl_le_view_rows(itl_g_tty_prev_rows)) {
      return false;
    }
    itl_le_metrics_t m = itl_le_compute_metrics(le, cols);
    row = itl_g_view_top_row + (itl_g_mouse_row - top);
    row = ITL_MAX(row, le->prompt_rows);
    row = ITL_MIN(row, m.total_rows - 1);
  } else {
#if defined ITL_POSIX
    if (itl_g_mouse_context != ITL_MOUSE_CONTEXT_PROMPT ||
        itl_g_tty_did_skip_frame || itl_g_tty_changed_size) {
      return false;
    }
    row = itl_mouse_target();
    if (row == SIZE_MAX) return false;
#else
    return false;
#endif
  }
  column = itl_g_mouse_column > 0 ? itl_g_mouse_column - 1 : 0;
  *index = itl_le_index_at_visual(le, cols, row, column);

  return true;
}

/* Whether the last mouse report is a drag of the first button. */
#define ITL_MOUSE_IS_DRAG() ((itl_g_mouse_button & 32u) != 0)

/* Move to a click, or extend it into the current edit mode's selection.
   Only the full-screen layout also scrolls its viewport on wheel events. */
ITL_DEF tl_status_code
itl_le_mouse(itl_le_t *le)
{
  size_t index;

  itl_g_tty_should_refresh_text = false;
  if (!itl_g_mouse_is_press) {
    itl_g_mouse_anchor = SIZE_MAX;
    return TL_SUCCESS;
  }
  if (itl_le_mouse_scroll(le)) {
    return TL_SUCCESS;
  }
  if (!itl_le_mouse_index(le, &index)) {
    /* A press outside the input leaves no anchor for a later drag. */
    if (!ITL_MOUSE_IS_DRAG()) {
      itl_g_mouse_anchor = (size_t) -1;
    }
    return TL_SUCCESS;
  }

  if (ITL_MOUSE_IS_DRAG() && itl_g_mouse_anchor > le->line->length) {
    return TL_SUCCESS;
  }
  le->cursor_position = index;
  if (!ITL_MOUSE_IS_DRAG()) {
    itl_g_mouse_anchor = index;
    return TL_SUCCESS;
  }
  if (index == itl_g_mouse_anchor) {
    return TL_SUCCESS;
  }

  itl_g_tty_should_refresh_text = true;
  if (itl_g_edit_mode == TL_EDIT_MODE_EMACS) {
    return itl_emacs_selection_loop(le, itl_g_mouse_anchor);
  }
  if (itl_g_edit_mode == TL_EDIT_MODE_VI_INSERT) {
    itl_undo_close_insert_run();
    itl_g_vi_is_recording_insert = false;
  }

  return itl_vi_visual_loop(le, false, itl_g_mouse_anchor);
}

/* Whether a key of this kind moves the caret between rows, so the next such
   move aims at the same column. */
ITL_DEF bool
itl_key_is_vertical(int kind)
{
  return kind == TL_KEY_UP || kind == TL_KEY_DOWN || kind == TL_KEY_PAGE_UP ||
         kind == TL_KEY_PAGE_DOWN;
}

ITL_DEF tl_status_code
itl_le_key_handle(itl_le_t *le, int esc)
{
  return itl_le_key_handle_bounded(le, esc, SIZE_MAX);
}

ITL_DEF tl_status_code
itl_le_key_handle_bounded(itl_le_t *le, int esc, size_t delete_limit)
{
  int                prev_control    = itl_g_last_control;
  itl_le_action_kind previous_action = itl_g_le_action;

  /* A key continues a kill, a yank, or a last-argument walk only when it
     directly follows one. */
  itl_g_le_action = ITL_LE_ACTION_NONE;

  /* Remember the last control sequence. */
  itl_g_last_control = esc;

  /* Refresh text by default, avoid if we are only moving the cursor. */
  itl_g_tty_should_refresh_text = true;

  switch (esc & TL_MASK_KEY) {
  case TL_KEY_TAB: {
    tl_status_code completion_code = TL_SUCCESS;

    if (itl_g_full_screen) {
      if ((esc & (TL_MOD_SHIFT | TL_MOD_CTRL)) != 0) {
        itl_g_tty_should_refresh_text = false;
        break;
      }
      itl_le_insert_cstr(le, "\t");
      break;
    }
    /* A registered completion callback handles TAB in place, inserting the
       common prefix, opening the menu, or listing the candidates. With no
       callback, TAB keeps its old contract of returning to the host. */
    if (itl_completion_handle_tab(le, &completion_code)) {
      return completion_code;
    }
    ITL_TRY(itl_le_copy_out(le), return TL_ERROR_SIZE);
    return TL_PRESSED_TAB;
  } break;

  case TL_KEY_PAGE_UP:
  case TL_KEY_PAGE_DOWN: {
    itl_le_metrics_t m;
    bool             is_up = (esc & TL_MASK_KEY) == TL_KEY_PAGE_UP;
    size_t           step  = itl_le_view_rows(itl_g_tty_prev_rows);
    size_t           target_row;

    /* A page keeps one row of the previous window in view and the column the
       last vertical move aimed at. */
    itl_g_is_line_still = true;
    m                   = itl_le_compute_metrics(le, itl_g_tty_prev_cols);
    step                = step > 1 ? step - 1 : 1;
    if (!itl_key_is_vertical(prev_control & TL_MASK_KEY)) {
      le->goal_column = m.cursor_col;
    }
    if (is_up) {
      target_row = m.cursor_row > le->prompt_rows + step ? m.cursor_row - step
                                                         : le->prompt_rows;
    } else {
      target_row = ITL_MIN(m.cursor_row + step, m.total_rows - 1);
    }
    le->cursor_position = itl_le_index_at_visual(le, itl_g_tty_prev_cols,
                                                 target_row, le->goal_column);
    itl_g_is_line_still = false;
    itl_g_tty_should_refresh_text = false;
  } break;

  case TL_KEY_UP:
  case TL_KEY_DOWN: {
    itl_le_metrics_t m;
    bool             is_up = (esc & TL_MASK_KEY) == TL_KEY_UP;
    bool was_vertical      = itl_key_is_vertical(prev_control & TL_MASK_KEY);

    /* Ctrl-Up and Ctrl-Down move by paragraph, as vi { and } do. */
    if ((esc & TL_MOD_CTRL) != 0) {
      itl_vi_move_paragraph(le, !is_up);
      itl_g_tty_should_refresh_text = false;
      break;
    }

    /* Move a visual row while inside a multiline or wrapped buffer. The input's
       first row sits at prompt_rows in the metrics, since a multi-row prompt
       offsets the rows, so history is recalled there rather than at row zero,
       which would be inside the prompt. */
    itl_g_is_line_still = true;
    m                   = itl_le_compute_metrics(le, itl_g_tty_prev_cols);
    if (is_up ? m.cursor_row > le->prompt_rows
              : m.cursor_row + 1 < m.total_rows)
    {
      if (!was_vertical) {
        le->goal_column = m.cursor_col;
      }
      le->cursor_position = itl_le_index_at_visual(
          le, itl_g_tty_prev_cols, is_up ? m.cursor_row - 1 : m.cursor_row + 1,
          le->goal_column);
      itl_g_is_line_still           = false;
      itl_g_tty_should_refresh_text = false;
      break;
    }
    itl_g_is_line_still = false;

    /* A non-empty line on its last visual row recalls only entries that begin
       with the typed text when prefix search is on. The draft line is saved
       inside get_prev on the first step up. */
    if (is_up && itl_g_saved_text == NULL &&
        !itl_le_confirm(le, TL_KEY_UP,
                        "edited buffer\nup again to leave it for history"))
    {
      break;
    }
    if (is_up) {
      if (itl_g_history_prefix_search_enabled &&
          m.cursor_row + 1 >= m.total_rows && itl_g_history_prefix_get_prev(le))
      {
        break;
      }
      itl_g_history_get_prev(le);
    } else {
      if (itl_g_history_prefix_search_enabled &&
          itl_g_history_prefix_get_next(le))
      {
        break;
      }
      itl_g_history_get_next(le);
    }
  } break;

  case TL_KEY_RIGHT: {
    bool cursor_was_on_space;
    /* At the end of the line, a Right with ghost text accepts the suggestion by
       inserting it, rather than moving the cursor nowhere. */
    if (le->cursor_position == le->line->length && itl_g_ghost_len > 0) {
      /* Ctrl-Right and Alt-F accept only the next word of the suggestion. */
      if (esc & (TL_MOD_CTRL | TL_MOD_ALT)) {
        itl_ghost_accept_bytes(le, itl_ghost_word_length());
      } else {
        itl_ghost_accept(le);
      }
      itl_ghost_clear();
      itl_g_tty_should_refresh_text = true;
      break;
    }
    if (le->cursor_position < le->line->length) {
      if (esc & (TL_MOD_CTRL | TL_MOD_ALT)) {
        cursor_was_on_space = ITL_LE_CURSOR_IS_ON_SPACE(le);
        itl_le_move_right(le, ITL_LE_STEPS_TO_TOKEN_FORWARD(le));
        if (cursor_was_on_space) {
          itl_le_move_right(le, ITL_LE_STEPS_TO_TOKEN_FORWARD(le));
        }
      } else {
        itl_le_move_right(le,
                          itl_le_grapheme_end(le->line, le->cursor_position) -
                              le->cursor_position);
      }
    }
    itl_g_tty_should_refresh_text = false;
  } break;
  case TL_KEY_LEFT: {
    if (le->cursor_position > 0 && le->cursor_position <= le->line->length) {
      if (esc & (TL_MOD_CTRL | TL_MOD_ALT)) {
        /* The blanks before the caret are crossed, then the token before
           them, so the caret lands at the start of that token. */
        if (ITL_CHAR_IS_SPACE(
                le->line->chars[le->cursor_position - 1].bytes[0]))
        {
          itl_le_move_left(le, ITL_LE_STEPS_TO_TOKEN_BACKWARD(le) - 1);
        }
        if (le->cursor_position > 0) {
          itl_le_move_left(le, ITL_LE_STEPS_TO_TOKEN_BACKWARD(le) - 1);
        }
      } else {
        itl_le_move_left(
            le, le->cursor_position -
                    itl_le_grapheme_start(le->line, le->cursor_position - 1));
      }
    }
    itl_g_tty_should_refresh_text = false;
  } break;

  case TL_KEY_END: {
    /* Ctrl-End goes to the end of the buffer. */
    size_t line_end = (esc & TL_MOD_CTRL) != 0
                          ? le->line->length
                          : itl_le_line_end_of(le, le->cursor_position);
    /* At the end of the line, End accepts the ghost suggestion the same way
       Right does. */
    if (le->cursor_position == le->line->length && itl_g_ghost_len > 0) {
      itl_ghost_accept(le);
      itl_ghost_clear();
      itl_g_tty_should_refresh_text = true;
      break;
    }
    itl_le_move_right(le, line_end - le->cursor_position);
    itl_g_tty_should_refresh_text = false;
  } break;

  case TL_KEY_HOME: {
    /* Ctrl-Home goes to the start of the buffer. */
    size_t line_start = (esc & TL_MOD_CTRL) != 0
                            ? 0
                            : itl_le_line_start_of(le, le->cursor_position);
    itl_le_move_left(le, le->cursor_position - line_start);
    itl_g_tty_should_refresh_text = false;
  } break;
  case TL_KEY_ENTER: {
    bool should_insert_newline =
        (esc & TL_MOD_ALT) != 0 || itl_g_save_callback != NULL;

    /* A file host saves with its own keys, so Enter starts a new line, and
       in vi normal mode it moves down a line. */
    if (itl_g_save_callback != NULL &&
        itl_g_edit_mode == TL_EDIT_MODE_VI_COMMAND)
    {
      tl_status_code code;

      /* Enter steps down as j does, keeping the goal column of the keys
         before it. */
      itl_vi_reset_pending();
      itl_g_last_control = prev_control;
      code               = itl_le_key_handle(le, TL_KEY_DOWN);
      itl_vi_clamp_command_cursor(le);
      return code;
    }

    /* A trailing backslash at the end of the line continues it. A backslash
       with text after it submits the line instead, and so does an even run,
       where the last backslash is itself escaped. */
    if (!should_insert_newline && le->cursor_position == le->line->length) {
      size_t backslash_count = 0;

      while (backslash_count < le->cursor_position &&
             ITL_LE_IS_BACKSLASH(
                 le->line->chars[le->cursor_position - backslash_count - 1]))
      {
        backslash_count += 1;
      }
      should_insert_newline = backslash_count % 2 == 1;
    }
    /* A bare newline always submits. Real pastes arrive inside the bracketed
       paste markers requested at raw enter, and a terminal without them
       degrades to one submit per pasted line. A pending-input heuristic here
       would instead merge typed-ahead commands, tmux send-keys of "su user"
       then "cd dir", into one multiline buffer, running the second line in
       the outer shell after the first returns. */
    if (should_insert_newline) {
      itl_le_insert(le, itl_newline_char);
      break;
    }

    if (!itl_le_confirm(le, TL_KEY_ENTER,
                        "edited buffer\nenter again to run it"))
    {
      break;
    }

    /* Submit the line as typed. The shell joins backslash continuations
       itself, and only where they are not quoted, so history keeps the
       physical lines. */
    ITL_TRY(itl_le_copy_out(le), return TL_ERROR_SIZE);
    /* Persist the accepted command and return to the draft state. */
    itl_g_last_history_event_number = 0;
    if (itl_g_history_enabled) {
      itl_history_append_to_file(le->line, true, false);
    }
    if (itl_g_history_draft != NULL) {
      itl_string_clear(itl_g_history_draft);
    }
    le->history_selected_index = ITL_HISTORY_NONE;
    return TL_PRESSED_ENTER;
  } break;

  case TL_KEY_BACKSPACE: {
    size_t steps;
    if (esc & TL_MOD_CTRL && le->line->length > 0) {
      steps = ITL_LE_STEPS_TO_TOKEN_BACKWARD(le);
      if (steps > 0) {
        itl_le_kill(le, steps - 1, true, previous_action);
      }
    } else if (le->cursor_position > 0) {
      ITL_LE_ERASE_BACKWARD(
          le, le->cursor_position -
                  itl_le_grapheme_start(le->line, le->cursor_position - 1));
    }
  } break;

  case TL_KEY_DELETE: {
    if (le->cursor_position >= le->line->length) break;
    size_t count = (esc & TL_MOD_CTRL) ? ITL_LE_STEPS_TO_TOKEN_FORWARD(le)
        : itl_le_grapheme_end(le->line, le->cursor_position) - le->cursor_position;
    count = ITL_MIN(count, delete_limit);
    if (esc & TL_MOD_CTRL) {
      itl_le_kill(le, count, false, previous_action);
    } else {
      ITL_LE_ERASE_FORWARD(le, count);
    }
  } break;

  case TL_KEY_KILL_LINE: {
    size_t line_start    = itl_le_line_start_of(le, le->cursor_position);
    size_t line_end      = itl_le_line_end_of(le, le->cursor_position);
    bool   is_empty_line = line_start == line_end;

    if (is_empty_line && line_end < le->line->length) {
      itl_le_kill(le, 1, false, previous_action);
    } else if (is_empty_line && line_start > 0) {
      ITL_LE_ERASE_BACKWARD(le, 1);
    } else {
      itl_le_kill(le, line_end - le->cursor_position, false, previous_action);
    }
  } break;

  case TL_KEY_KILL_LINE_BEFORE: {
    size_t line_start = itl_le_line_start_of(le, le->cursor_position);
    itl_le_kill(le, le->cursor_position - line_start, true, previous_action);
  } break;

  case TL_KEY_YANK: itl_le_yank(le); break;

  case TL_KEY_YANK_POP: itl_le_yank_pop(le, previous_action); break;

  case TL_KEY_TRANSPOSE: {
    if (esc & TL_MOD_ALT) {
      itl_le_transpose_words(le);
    } else {
      itl_le_transpose_chars(le);
    }
  } break;

  case TL_KEY_LAST_ARGUMENT:
    itl_le_insert_last_argument(le, previous_action);
    break;

  case TL_KEY_EDIT_EXTERNAL: itl_le_edit_external(le); break;
  case TL_KEY_FIND_FILE:     return itl_emacs_pick_file(le, -1, NULL);

  case TL_KEY_SUSPEND: {
#if defined ITL_SUSPEND
    itl_raise_suspend();
#else
    if (!itl_le_confirm_discard(le, TL_KEY_SUSPEND, "ctrl-z")) {
      break;
    }
    (void) itl_le_copy_out(le);
    return TL_PRESSED_SUSPEND;
#endif /* ITL_SUSPEND */
  } break;

  case TL_KEY_EOF: {
    if (le->line->length > 0) {
      ITL_LE_ERASE_FORWARD(le, 1);
    } else if (itl_le_confirm_discard(le, TL_KEY_EOF, "ctrl-d")) {
      (void) itl_le_copy_out(le);
      return TL_PRESSED_EOF;
    }
  } break;

  case TL_KEY_INTERRUPT: {
    if (!itl_le_confirm_discard(le, TL_KEY_INTERRUPT, "ctrl-c")) {
      break;
    }
    (void) itl_le_copy_out(le);
    return TL_PRESSED_INTERRUPT;
  } break;

  case TL_KEY_CLEAR: {
    itl_char_buf_t *b = &itl_g_char_buffer;
    itl_mouse_forget_frame();
    ITL_TTY_GOTO_HOME(b);
    ITL_TTY_ERASE_SCREEN(b);
    ITL_CHAR_BUF_DUMP(b);
    ITL_CHAR_BUF_CLEAR(b);
  } break;

  case TL_KEY_HISTORY_END:
  case TL_KEY_HISTORY_BEGINNING: {
    /* The full-screen layout edits a file, so M-< and M-> go to the start and
       the end of the buffer. Otherwise they jump to the oldest or the most
       recent navigable entry. */
    if (itl_g_full_screen) {
      if ((esc & TL_MASK_KEY) == TL_KEY_HISTORY_END) {
        itl_le_move_right(le, le->line->length - le->cursor_position);
      } else {
        itl_le_move_left(le, le->cursor_position);
      }
    } else if (itl_g_history_count > 0) {
      itl_history_save_draft(le);
      le->history_selected_index = ((esc & TL_MASK_KEY) == TL_KEY_HISTORY_END)
                                       ? itl_g_history_count - 1
                                       : 0;
      itl_history_show_selected(le);
    }
  } break;

  case TL_KEY_UNDO: {
    itl_undo_close_insert_run();
    if (!itl_undo_pop(le)) {
      itl_g_tty_should_refresh_text = false;
    }
  } break;

  case TL_KEY_REDO: {
    if (!itl_redo(le)) {
      itl_g_tty_should_refresh_text = false;
    }
  } break;

  case TL_KEY_FIND:
    itl_le_find(le, false, false, "Find: ", ITL_FIND_EMACS_HINT);
    break;

  case TL_KEY_HISTORY_SEARCH:
    if (!itl_g_full_screen) {
      itl_g_tty_should_refresh_text = false;
      break;
    }
    /* fallthrough */
  case TL_KEY_FIND_BACKWARD:
    itl_le_find(le, true, false, "Find backward: ", ITL_FIND_EMACS_HINT);
    break;

  case TL_KEY_EXECUTE_COMMAND:
    if (itl_g_edit_mode == TL_EDIT_MODE_EMACS) {
      return itl_emacs_execute_command(le);
    }
    itl_g_tty_should_refresh_text = false;
    break;

  case TL_KEY_REPEAT:
    if (itl_g_edit_mode == TL_EDIT_MODE_EMACS) {
      return itl_emacs_repeat(le);
    }
    itl_g_tty_should_refresh_text = false;
    break;

  case TL_KEY_QUIT:
    if (itl_g_edit_mode != TL_EDIT_MODE_EMACS) {
      itl_g_tty_should_refresh_text = false;
      break;
    }
    if (itl_le_confirm_discard(le, TL_KEY_QUIT, "ctrl-x ctrl-c")) {
      ITL_TRY(itl_le_copy_out(le), return TL_ERROR_SIZE);
      return TL_PRESSED_QUIT;
    }
    break;

  case TL_KEY_UPCASE_WORD:   itl_le_change_word_case(le, ITL_CASE_UPPER); break;
  case TL_KEY_DOWNCASE_WORD: itl_le_change_word_case(le, ITL_CASE_LOWER); break;
  case TL_KEY_CAPITALIZE_WORD:
    itl_le_change_word_case(le, ITL_CASE_CAPITAL);
    break;
  case TL_KEY_DELETE_SPACES: itl_le_delete_spaces(le); break;

  /* An unbound key changes nothing. */
  case TL_KEY_UNKN:
  case TL_KEY_HOVER: itl_g_tty_should_refresh_text = false; break;

  case TL_KEY_MOUSE: return itl_le_mouse(le);

  /* Alt-W copies only while the emacs selection is open. */
  case TL_KEY_COPY_REGION: itl_g_tty_should_refresh_text = false; break;

  case TL_KEY_FILL: itl_le_fill_paragraph(le); break;

  case TL_KEY_SAVE:
    if (itl_g_edit_mode == TL_EDIT_MODE_EMACS && itl_g_save_callback != NULL) {
      itl_le_save(le);
      break;
    }
    itl_g_tty_should_refresh_text = false;
    break;
  }

  return TL_SUCCESS;
}

/* Whether the last pasted byte was a carriage return. */
ITL_DEF ITL_THREAD_LOCAL bool itl_g_paste_was_cr = false;

/* Inserts one byte of pasted content, turning a line break into a newline
   char, dropping other control bytes, and assembling a UTF-8 sequence from a
   lead byte. A carriage return, a line feed, and the pair of both are each one
   line break, since some terminals paste line breaks as carriage returns. */
ITL_DEF void
itl_le_paste_insert_byte(itl_le_t *le, uint8_t byte)
{
  bool was_cr = itl_g_paste_was_cr;

  itl_g_paste_was_cr = byte == '\r';
  if (byte == '\n' && was_cr) {
    return;
  }
  if (byte == '\r' || byte == '\n') {
    itl_le_insert(le, itl_newline_char);
    return;
  }
  if (byte != '\t' && (byte < 0x20 || byte == 0x7F)) {
    return; /* Drop other control bytes. */
  }
  itl_le_insert(le, itl_utf8_parse(byte));
}

/* Takes a bracketed paste body up to the ESC [ 201 ~ terminator, inserting its
   content into the line. Multibyte characters are assembled from their own
   bytes instead of `itl_utf8_parse`, so a truncated sequence right before the
   terminator cannot swallow the terminator's ESC and hang. The terminator bytes
   are all ASCII, so they never collide with UTF-8 continuation bytes. */
ITL_DEF void
itl_le_read_paste(itl_le_t *le)
{
  static const char end_sequence[] = {0x1B, '[', '2', '0', '1', '~'};
  size_t            match          = 0;
  uint8_t           byte;
  bool              has_byte = false;

  itl_g_paste_was_cr = false;
  while (true) {
    if (!has_byte && !ITL_READ_BYTE(&byte)) {
      return; /* A read error or EOF ends the paste. */
    }
    has_byte = false;

    if (byte == (uint8_t) end_sequence[match]) {
      match += 1;
      if (match == ITL_COUNTOF(end_sequence)) {
        return;
      }
      continue;
    }

    /* The partial match was ordinary content after all. */
    {
      size_t k;
      for (k = 0; k < match; ++k) {
        itl_le_paste_insert_byte(le, (uint8_t) end_sequence[k]);
      }
    }
    match = 0;

    if (byte == (uint8_t) end_sequence[0]) {
      match = 1;
      continue;
    }

    {
      uint8_t    rune_width = itl_utf8_width(byte);
      itl_utf8_t ch;
      uint8_t    k;

      if (rune_width <= 1) {
        itl_le_paste_insert_byte(le, byte);
        continue;
      }

      /* Take the continuation bytes here. A byte that is not a continuation is
         left for the next iteration so the terminator is never lost. */
      itl_g_paste_was_cr = false;
      ch.bytes[0]        = byte;
      for (k = 1; k < rune_width; ++k) {
        if (!ITL_READ_BYTE(&byte)) {
          return;
        }
        if ((byte & 0xC0) != 0x80) {
          has_byte = true;
          break;
        }
        ch.bytes[k] = byte;
      }
      if (k == rune_width) {
        ch.size = rune_width;
        /* Reject UTF-16 surrogates, matching itl_utf8_parse. */
        if (ITL_UTF8_IS_SURROGATE(ch.bytes[0], ch.bytes[1])) {
          itl_le_insert(le, itl_replacement_character);
        } else {
          itl_le_insert(le, ch);
        }
      }
    }
  }
}

TL_DEF tl_status_code
tl_init(void)
{
#if defined ITL_POSIX
  bool did_enter_raw_mode = false;
#endif

  TL_ASSERT(!(TL_HISTORY_MAX_SIZE & (TL_HISTORY_MAX_SIZE - 1)) &&
            "History size must be a power of 2");
  TL_ASSERT(TL_HISTORY_MAX_SIZE >= 0 && "History size must be positive");

  if (itl_g_is_active) {
    return TL_SUCCESS;
  }

  if (!itl_g_entered_raw_mode) {
    ITL_TRY(ITL_TTY_IS_TTY(), return TL_ERROR);
    ITL_TRY(tl_enter_raw_mode() == TL_SUCCESS, return TL_ERROR);
#if defined ITL_POSIX
    did_enter_raw_mode = true;
#endif
  }

#if defined ITL_POSIX
  if (!itl_install_sigwinch_handler()) {
    if (did_enter_raw_mode) {
      tl_exit_raw_mode();
    }
    return TL_ERROR;
  }
#endif

  itl_string_init(&itl_g_line_buffer);
  itl_char_buf_init(&itl_g_char_buffer);
  itl_char_buf_init(&itl_g_view_discard);
  itl_g_view_top_row   = 0;
  itl_g_view_is_active = false;

  itl_g_is_active = true;

  return TL_SUCCESS;
}

TL_DEF tl_status_code
tl_exit(void)
{
  TL_ASSERT(itl_g_is_active && "tl_init() should be called");

  /* Restore the terminal before freeing, mirroring tl_init which enters raw
     mode before allocating. A failed restore leaves all state intact and
     tl_exit stays retryable, so a second call never frees the same block. */
  if (itl_g_entered_raw_mode) {
    ITL_TRY(tl_exit_raw_mode() == TL_SUCCESS, return TL_ERROR);
  }

#if defined ITL_POSIX
  ITL_TRY(itl_restore_sigwinch_handler(), return TL_ERROR);
#endif

  if (itl_g_emacs_last_path != NULL) ITL_FREE(itl_g_emacs_last_path);
  itl_g_emacs_last_path    = NULL;
  itl_g_emacs_last_command = -1;
  itl_g_history_free();
  itl_vi_free();
  itl_kill_ring_free();
  itl_line_buffer_release(&itl_g_serialized_line,
                          &itl_g_serialized_line_capacity);
  itl_line_buffer_release(&itl_g_le_prev_render,
                          &itl_g_le_prev_render_capacity);
  itl_g_serialized_line_ready = false;
  itl_g_le_prev_render_len    = 0;
  ITL_FREE(itl_g_line_buffer.chars);
  itl_char_buf_release(&itl_g_char_buffer);
  itl_char_buf_release(&itl_g_view_discard);
  itl_char_buf_release(&itl_g_row_cache);
  itl_g_row_cache_count = 0;
  itl_char_buf_release(&itl_g_row_index_text);
  itl_char_buf_release(&itl_g_row_index_lines);
  itl_g_row_index_is_valid = false;
  itl_char_buf_release(&itl_g_frame_batch);

  ITL_TRACELN("Exited, alloc count: %zu\n", itl_g_alloc_count);
  TL_ASSERT(itl_g_alloc_count == 0);

  itl_g_is_active = false;

  return TL_SUCCESS;
}

/* Decodes the entry at index and reports whether its bytes hold the query with
   ASCII letters folded. The match is converted into out only after the bytes
   match, so a rejected candidate costs one decode and one byte scan. An entry
   that is not valid UTF-8 is rejected. */
ITL_DEF bool
itl_history_candidate_matches(size_t        index,
                              const char   *query,
                              size_t        query_size,
                              itl_string_t *out)
{
  char   decoded[ITL_STRING_MAX_LEN + 1];
  size_t decoded_size;

#if !defined NDEBUG
  itl_g_debug_history_candidate_count += 1;
#endif

  if (!itl_history_search_decode_entry(
          itl_history_search_index_to_offset(index), decoded, sizeof(decoded),
          &decoded_size))
  {
    return false;
  }

  if (!itl_ascii_contains_casefold(decoded, decoded_size, query, query_size, 0))
  {
    return false;
  }

  return itl_string_from_bytes(out, decoded, decoded_size);
}

/* Walks history from start_index toward older entries, or toward newer ones
   when is_forward is set, returning the index of the first that contains query
   as a substring or ITL_HISTORY_NONE when none match. The matched entry is
   written into out. */
ITL_DEF size_t
itl_history_scan_match(const char   *query,
                       size_t        query_size,
                       size_t        start_index,
                       bool          is_forward,
                       itl_string_t *out)
{
  size_t count = itl_history_search_count();
  size_t i;

  if (count == 0 || start_index == ITL_HISTORY_NONE ||
      (is_forward && start_index >= count) ||
      (!itl_g_history_search_snapshot.is_active && itl_g_history_path == NULL))
  {
    return ITL_HISTORY_NONE;
  }

  TL_ASSERT(is_forward || start_index < count);

  /* One search keystroke can walk every navigable entry, decoded from the
     in-memory file buffer rather than a read per entry. */
  if (!itl_history_search_prepare()) {
    return ITL_HISTORY_NONE;
  }

  if (is_forward) {
    for (i = start_index; i < count; ++i) {
      if (itl_history_candidate_matches(i, query, query_size, out)) {
        return i;
      }
    }
    return ITL_HISTORY_NONE;
  }

  /* Count down from start_index to zero inclusive without underflowing. */
  for (i = start_index + 1; i-- > 0;) {
    if (itl_history_candidate_matches(i, query, query_size, out)) {
      return i;
    }
  }

  return ITL_HISTORY_NONE;
}

ITL_DEF size_t
itl_history_find_match(const char   *query,
                       size_t        query_size,
                       size_t        start_index,
                       itl_string_t *out)
{
  return itl_history_scan_match(query, query_size, start_index, false, out);
}

/* The newest navigable entry index, or ITL_HISTORY_NONE when history is empty.
 */
#define ITL_HISTORY_NEWEST()                                                   \
  (itl_history_search_count() > 0 ? itl_history_search_count() - 1             \
                                  : ITL_HISTORY_NONE)

/* An entry rejected by the shorter query cannot hold its extension, so a
   narrowed match only has to test itself and the entries below it. A narrowed
   miss stays a miss and needs no scan at all. */
ITL_DEF size_t
itl_history_narrow_match(const char   *query,
                         size_t        query_size,
                         size_t        match,
                         bool          is_narrowable,
                         itl_string_t *out)
{
  size_t from;

  if (!is_narrowable) {
    return itl_history_find_match(query, query_size, ITL_HISTORY_NEWEST(), out);
  }

  if (match == ITL_HISTORY_NONE) {
    return ITL_HISTORY_NONE;
  }

  if (!itl_history_search_prepare()) {
    return ITL_HISTORY_NONE;
  }

  if (itl_history_candidate_matches(match, query, query_size, out)) {
    return match;
  }

  from = (match > 0) ? match - 1 : ITL_HISTORY_NONE;

  return itl_history_find_match(query, query_size, from, out);
}

#define ITL_SEARCH_SGR_GREEN "\x1b[32m"
#define ITL_SEARCH_SGR_BOLD  "\x1b[1m"

/* Records one highlight span for the reverse search block, dropped once the
   span array is full. The start and end are codepoint indices into the display
   buffer, and the sgr is a static escape so the pointer stays valid until the
   refresh draws it. */
ITL_DEF void
itl_search_push_span(size_t start, size_t end, const char *sgr)
{
  if (!itl_g_colors_enabled) {
    return;
  }

  if (start < end && itl_g_search_span_count < ITL_HIGHLIGHT_MAX_SPANS) {
    itl_search_span_add(start, end, sgr);
  }
}

/* Appends a guide segment to the status buffer and bolds a key token. Returns
   the codepoint position past the segment. The guide is ASCII, so a byte is one
   codepoint. */
ITL_DEF size_t
itl_search_append_guide(itl_char_buf_t *status,
                        size_t          position,
                        const char     *text,
                        bool            is_key)
{
  size_t text_length = strlen(text);

  itl_char_buf_append_cstr(status, text);
  if (is_key) {
    itl_search_push_span(position, position + text_length, ITL_SEARCH_SGR_BOLD);
  }

  return position + text_length;
}

/* The hint row of the search block, with its key tokens bolded. */
typedef struct
{
  const char *text;
  bool        is_key;
} itl_search_guide_part;

ITL_DEF const itl_search_guide_part itl_search_guide[] = {
    {"up",           true },
    {"/",            false},
    {"down",         true },
    {" to move, ",   false},
    {"enter",        true },
    {"/",            false},
    {"tab",          true },
    {" to accept, ", false},
    {"esc",          true },
    {"/",            false},
    {"ctrl-g",       true },
    {" to cancel",   false},
};

/* Flattens the query runes into bytes so one scan can match on bytes. A rune
   that would not fit is dropped whole, keeping the result valid UTF-8. Returns
   the byte count written, and the result is always terminated. */
ITL_DEF size_t
itl_search_query_bytes(const itl_string_t *query, char *out, size_t capacity)
{
  size_t size = 0;
  size_t i;

  for (i = 0; i < query->length; ++i) {
    itl_utf8_t ch = query->chars[i];

    if (size + ch.size >= capacity) {
      break;
    }

    memcpy(out + size, ch.bytes, ch.size);
    size += ch.size;
  }

  out[size] = '\0';

  return size;
}

/* Follows the search term while no entry holds it. */
#define ITL_SEARCH_NO_MATCH        " no match"
#define ITL_SEARCH_NO_MATCH_LENGTH 9

/* Runs a reverse incremental history search. The live prompt stays on screen
   and the matched entry, the search term, and the hint are drawn below it as
   one multiline buffer swapped into the line editor. The block carries its own
   highlight spans. Returns the control key that ended the search so the caller
   can re-dispatch it, or TL_KEY_UNKN when the search was cancelled or accepted
   with no further action. */
ITL_DEF int
itl_history_search(itl_le_t *le)
{
  itl_string_t   query;
  itl_string_t   display;
  itl_string_t   match_str;
  itl_char_buf_t status;

  /* The draft the search started on. The editor points le->line at the search
     block for the whole loop, so the draft stays untouched in the line
     buffer. */
  const itl_string_t *draft = &itl_g_line_buffer;

  /* Index of the matched entry, ITL_HISTORY_NONE while nothing matches. The
     matched entry text is kept in match_str for the preview. */
  size_t match = ITL_HISTORY_NONE;

  /* The query flattened to bytes, refreshed once for each query change so a
     scan never re-serializes it per candidate. */
  char   query_bytes[ITL_STRING_MAX_LEN + 1];
  size_t query_size = 0;

  /* True while the current match is the newest entry holding the query, which
     is what lets a longer query resume from the match instead of the newest
     entry. Any directional key moves off the newest match and clears it. */
  bool is_narrowable = false;

  /* Reuse the clipped preview while the match and terminal width stay put. */
  char   match_render[ITL_STRING_MAX_LEN];
  size_t match_bytes          = 0;
  size_t match_length         = 0;
  size_t rendered_match       = ITL_HISTORY_NONE;
  size_t rendered_cols        = 0;
  bool   has_rendered_preview = false;

  size_t saved_prompt_width = le->prompt_width;
  size_t original_cursor    = le->cursor_position;
  bool   did_replace        = false;

  int  result       = TL_KEY_UNKN;
  bool was_accepted = false;
  /* When search starts on the draft, the current line is the user's draft and
     must be saved so a later step past the newest entry can restore it. */
  bool    was_on_draft = (le->history_selected_index == ITL_HISTORY_NONE);
  uint8_t byte;

  itl_string_init(&query);
  itl_string_init(&display);
  itl_string_init(&match_str);
  itl_char_buf_init(&status);

  query_bytes[0] = '\0';

  /* A draft already typed becomes the initial query, so it moves into the
     search term instead of staying on the prompt line. */
  if (itl_history_query_text(le, query_bytes, sizeof(query_bytes),
                             &query_size) &&
      query_size > 0 && itl_string_from_bytes(&query, query_bytes, query_size))
  {
    match         = itl_history_find_match(query_bytes, query_size,
                                           ITL_HISTORY_NEWEST(), &match_str);
    is_narrowable = true;
  }

  while (true) {
    /* The matched entry shares line one with the live prompt, then the search
       term and the hint follow on their own rows. The whole block is one
       multiline buffer drawn through the normal refresh. */
    size_t tty_cols = ITL_MAX(itl_g_tty_prev_cols, 1);
    size_t line2_start, query_start, line3_start, guide_position;
    size_t s;

    if (!has_rendered_preview || rendered_match != match ||
        rendered_cols != tty_cols)
    {
      const itl_string_t *preview =
          (match != ITL_HISTORY_NONE) ? &match_str : draft;
      size_t budget      = (tty_cols > saved_prompt_width + 1)
                               ? tty_cols - saved_prompt_width - 1
                               : tty_cols;
      size_t match_width = 0;
      size_t full_width  = 0;
      size_t pi, pj;
      bool   is_cut;

      match_bytes  = 0;
      match_length = 0;

      for (pi = 0; pi < preview->length; ++pi) {
        full_width += ITL_LE_IS_NEWLINE(preview->chars[pi])
                          ? 1
                          : itl_line_char_width(preview->chars, pi);
      }
      is_cut = full_width > budget && budget > ITL_MENU_CUT_MARK_WIDTH;
      if (is_cut) {
        budget -= ITL_MENU_CUT_MARK_WIDTH;
      }

      /* Flatten newlines to spaces and clip to the prompt's row remainder so
         the match never wraps under the prompt. A clipped match ends in an
         ellipsis. */
      for (pi = 0; pi < preview->length; ++pi) {
        itl_utf8_t pch        = preview->chars[pi];
        bool       is_newline = ITL_LE_IS_NEWLINE(pch);
        size_t     char_width =
            is_newline ? 1 : itl_line_char_width(preview->chars, pi);

        if (match_width + char_width > budget) {
          break;
        }
        if (match_bytes + pch.size >= ITL_STRING_MAX_LEN) {
          break;
        }

        if (is_newline) {
          match_render[match_bytes++] = ' ';
        } else {
          for (pj = 0; pj < pch.size; ++pj) {
            match_render[match_bytes++] = (char) pch.bytes[pj];
          }
        }

        match_length += 1;
        match_width += char_width;
      }

      match_render[match_bytes] = '\0';

      if (is_cut && match_bytes + ITL_MENU_CUT_MARK_WIDTH < ITL_STRING_MAX_LEN)
      {
        memcpy(match_render + match_bytes, ITL_MENU_CUT_MARK,
               ITL_MENU_CUT_MARK_WIDTH + 1);
        match_bytes += ITL_MENU_CUT_MARK_WIDTH;
        match_length += ITL_MENU_CUT_MARK_WIDTH;
      }

      rendered_match       = match;
      rendered_cols        = tty_cols;
      has_rendered_preview = true;
    }

    itl_g_search_span_count = 0;

    if (itl_g_colors_enabled)
      itl_search_push_span(0, match_length, ITL_MINIBUFFER_SGR);

    ITL_CHAR_BUF_CLEAR(&status);
    itl_char_buf_append_cstr(&status, match_render);
    itl_char_buf_append_byte(&status, '\n');

    /* The label `(incremental search)` is 20 codepoints and ` '` adds two. */
    line2_start = match_length + 1;
    itl_char_buf_append_cstr(&status, "(incremental search) '");
    itl_search_push_span(line2_start, line2_start + 20, ITL_SEARCH_SGR_GREEN);
    query_start = line2_start + 22;
    if (query.length > 0) {
      itl_char_buf_append_string(&status, &query);
      if (itl_g_colors_enabled)
        itl_search_push_span(query_start, query_start + query.length,
                             ITL_MINIBUFFER_SGR);
    }
    itl_char_buf_append_byte(&status, '\'');
    line3_start = query_start + query.length + 2;
    if (query.length > 0 && match == ITL_HISTORY_NONE) {
      itl_char_buf_append_cstr(&status, ITL_SEARCH_NO_MATCH);
      line3_start += ITL_SEARCH_NO_MATCH_LENGTH;
    }
    itl_char_buf_append_byte(&status, '\n');

    /* Line three, the hint with its key tokens bolded. */
    guide_position = line3_start;
    for (s = 0; s < ITL_COUNTOF(itl_search_guide); ++s) {
      guide_position = itl_search_append_guide(&status, guide_position,
                                               itl_search_guide[s].text,
                                               itl_search_guide[s].is_key);
    }

    itl_string_from_bytes(&display, status.data, status.size);

    /* The prompt stays drawn with its rows counted, so the block row math
       starts from the prompt's trailing row exactly as the normal render path.
       Only the width is zeroed so the indent is zero and the term and hint rows
       sit flush left under the prompt. */
    le->prompt_width              = 0;
    le->line                      = &display;
    le->cursor_position           = query_start + query.length;
    itl_g_right_prompt_is_held    = true;
    itl_g_search_spans_active     = true;
    itl_g_tty_should_refresh_text = true;
    itl_le_tty_refresh(le);

    if (!ITL_READ_BYTE(&byte)) {
      break;
    }

    {
      int  key          = itl_esc_parse(byte);
      int  kind         = key & TL_MASK_KEY;
      bool is_newer_key = (byte == 6) || (kind == TL_KEY_UP) ||
                          (kind == TL_KEY_TAB && (key & TL_MOD_SHIFT) != 0);
      bool is_older_key =
          (kind == TL_KEY_HISTORY_SEARCH) || (kind == TL_KEY_DOWN);

      if (is_newer_key || is_older_key) {
        size_t from;
        size_t next;

        if (is_newer_key) {
          from = (match != ITL_HISTORY_NONE) ? match + 1 : 0;
        } else if (match != ITL_HISTORY_NONE) {
          from = (match > 0) ? match - 1 : ITL_HISTORY_NONE;
        } else {
          from = ITL_HISTORY_NEWEST();
        }
        next = itl_history_scan_match(query_bytes, query_size, from,
                                      is_newer_key, &match_str);

        /* A step off the newest match leaves entries above it unexamined for
           the next longer query, so the narrowed scan is no longer valid. */
        is_narrowable = false;

        if (next != ITL_HISTORY_NONE) {
          match = next;
        }
      } else if (kind == TL_KEY_CHAR) {
        itl_string_insert(&query, query.length, itl_utf8_parse(byte));
        query_size =
            itl_search_query_bytes(&query, query_bytes, sizeof(query_bytes));

        match         = itl_history_narrow_match(query_bytes, query_size, match,
                                                 is_narrowable, &match_str);
        is_narrowable = true;
      } else if (kind == TL_KEY_BACKSPACE) {
        if (query.length > 0) {
          itl_string_erase(&query, query.length, 1, true);
          query_size =
              itl_search_query_bytes(&query, query_bytes, sizeof(query_bytes));

          /* A shorter query can match entries its longer form rejected, so the
             scan restarts from the newest entry. */
          if (query.length > 0) {
            match = itl_history_find_match(query_bytes, query_size,
                                           ITL_HISTORY_NEWEST(), &match_str);
            is_narrowable = true;
          } else {
            match         = ITL_HISTORY_NONE;
            is_narrowable = false;
          }
        }
      } else if (kind == TL_KEY_UNKN || kind == TL_KEY_INTERRUPT ||
                 kind == TL_KEY_EOF || kind == TL_KEY_SUSPEND)
      {
        /* Ctrl-G, escape, and the interrupt keys cancel and restore the
           original line. The interrupt keys are still re-dispatched so they act
           on that line rather than on the matched entry. */
        if (kind != TL_KEY_UNKN) {
          result = key;
        }
        break;
      } else {
        was_accepted = true;
        result =
            (kind == TL_KEY_ENTER || kind == TL_KEY_TAB) ? TL_KEY_UNKN : key;
        break;
      }
    }
  }

  /* Restore the real prompt width and line editor buffer, and stop drawing the
     search spans so the next refresh highlights the line as a command again. */
  itl_g_search_spans_active  = false;
  itl_g_right_prompt_is_held = false;
  le->prompt_width           = saved_prompt_width;
  le->line                   = &itl_g_line_buffer;

  /* The draft was never written while the search block was displayed, so a
     cancelled search needs no restoring copy. */
  if (was_accepted && match != ITL_HISTORY_NONE) {
    /* Preserve the pre-search draft so stepping down past the newest entry
       restores it rather than a stale draft. */
    if (was_on_draft) {
      if (itl_g_history_draft == NULL) {
        itl_g_history_draft = itl_string_alloc();
      }

      itl_string_copy(itl_g_history_draft, draft);
    }

    /* A match longer than the host buffer would fail itl_string_to_cstr on
       submit and abort the read, so the pre-search line is kept when the match
       does not fit. The size plus the null terminator must stay within
       out_size. */
    if (match_str.size + 1 <= le->out_size) {
      itl_string_copy(le->line, &match_str);
      did_replace = true;
      le->history_selected_index =
          itl_g_history_search_snapshot.is_active ? ITL_HISTORY_NONE : match;
    }
  }

  le->cursor_position = did_replace ? le->line->length : original_cursor;

  ITL_FREE(query.chars);
  ITL_FREE(display.chars);
  ITL_FREE(match_str.chars);
  ITL_FREE(status.data);

  return result;
}

/* Reach history through whichever selector is configured. The host is asked
   first, since its own program runs outside the editor. The menu lists the
   matching entries under the prompt when it is enabled, and the incremental
   block runs when neither is. Returns the key that ended the search for the
   caller to dispatch, and writes the status the caller must return. */
ITL_DEF int
itl_history_select(itl_le_t *le, tl_status_code *out_code)
{
  int result = TL_KEY_UNKN;
  tl_completion entries;

  *out_code = TL_SUCCESS;
  itl_hint_hold(le);
  itl_history_search_snapshot_begin();

  if (itl_g_history_select_callback != NULL || itl_g_completion_menu_enabled) {
    const char   *chosen = NULL;

    if (itl_history_menu_gather(le, &entries) &&
        itl_g_history_select_callback != NULL) {
      int host_result = itl_g_history_select_callback(entries.candidates,
                                                      entries.count, &chosen);

      if (host_result != 0) {
        if (host_result > 0 && chosen != NULL &&
            itl_completion_replace_token(le, &entries, chosen) &&
            itl_g_history_search_snapshot.is_active)
        {
          le->history_selected_index = ITL_HISTORY_NONE;
        }

        itl_g_tty_should_refresh_text = true;
        goto done;
      }
    }
  }

  if (itl_g_completion_menu_enabled) {
    *out_code = itl_history_menu(le, &entries);
    goto done;
  }

  result = itl_history_search(le);

done:
  itl_menu_cache_close();
  itl_menu_index_free(&itl_g_menu_index);
  itl_history_search_snapshot_end();
  itl_hint_release();
  return result;
}

ITL_DEF size_t
itl_vi_register_index(char name)
{
  if (name >= 'a' && name <= 'z') {
    return (size_t) (name - 'a');
  }
  if (name >= 'A' && name <= 'Z') {
    return (size_t) (name - 'A');
  }

  return ITL_VI_REGISTER_UNNAMED;
}

ITL_DEF itl_string_t *
itl_vi_register_at(size_t index)
{
  if (itl_g_vi_registers[index] == NULL) {
    itl_g_vi_registers[index] = itl_string_alloc();
  }

  return itl_g_vi_registers[index];
}

ITL_DEF void
itl_vi_register_set_span(itl_string_t       *reg,
                         const itl_string_t *src,
                         size_t              from,
                         size_t              to)
{
  size_t i;

  itl_string_clear(reg);
  for (i = from; i < to && i < src->length; ++i) {
    itl_string_insert(reg, reg->length, src->chars[i]);
  }
}

/* Stores a yanked or deleted span in the pending register and, when a
   register was selected, in the unnamed register too. A linewise span ends
   with a newline. */
ITL_DEF void
itl_vi_register_store(const itl_string_t *src,
                      size_t              from,
                      size_t              to,
                      bool                is_linewise)
{
  size_t indices[2];
  size_t target_count = (itl_g_vi_pending_register != 0) ? 2 : 1;
  size_t i;

  indices[0] = itl_vi_register_index(itl_g_vi_pending_register);
  indices[1] = ITL_VI_REGISTER_UNNAMED;

  for (i = 0; i < target_count; ++i) {
    itl_string_t *reg = itl_vi_register_at(indices[i]);

    itl_vi_register_set_span(reg, src, from, to);
    if (is_linewise) {
      itl_string_insert(reg, reg->length, itl_newline_char);
    }
    itl_g_vi_register_is_linewise[indices[i]] = is_linewise;
  }
}

ITL_DEF int
itl_vi_char_class(itl_utf8_t ch, bool is_big_word)
{
  uint8_t b = ch.bytes[0];

  if (ch.size == 1 && isspace(b)) {
    return 0;
  }
  if (is_big_word) {
    return 1;
  }
  if (ch.size > 1 || isalnum(b) || b == '_') {
    return 1;
  }

  return 2;
}

ITL_DEF size_t
itl_vi_word_forward(const itl_string_t *str, size_t from, bool is_big_word)
{
  size_t i = from;
  int    start_class;

  if (i >= str->length) {
    return str->length;
  }

  start_class = itl_vi_char_class(str->chars[i], is_big_word);

  if (start_class != 0) {
    while (i < str->length &&
           itl_vi_char_class(str->chars[i], is_big_word) == start_class)
    {
      i += 1;
    }
  }

  while (i < str->length && itl_vi_char_class(str->chars[i], is_big_word) == 0)
  {
    i += 1;
  }

  return i;
}

ITL_DEF size_t
itl_vi_word_end(const itl_string_t *str, size_t from, bool is_big_word)
{
  size_t i = from;
  int    cls;

  if (str->length == 0) {
    return 0;
  }
  if (i >= str->length - 1) {
    return str->length - 1;
  }

  i += 1;
  while (i < str->length && itl_vi_char_class(str->chars[i], is_big_word) == 0)
  {
    i += 1;
  }
  if (i >= str->length) {
    return str->length - 1;
  }

  cls = itl_vi_char_class(str->chars[i], is_big_word);
  while (i + 1 < str->length &&
         itl_vi_char_class(str->chars[i + 1], is_big_word) == cls)
  {
    i += 1;
  }

  return i;
}

ITL_DEF size_t
itl_vi_word_back(const itl_string_t *str, size_t from, bool is_big_word)
{
  size_t i = from;
  int    cls;

  if (i == 0) {
    return 0;
  }

  i -= 1;
  while (i > 0 && itl_vi_char_class(str->chars[i], is_big_word) == 0) {
    i -= 1;
  }
  if (itl_vi_char_class(str->chars[i], is_big_word) == 0) {
    return i;
  }

  cls = itl_vi_char_class(str->chars[i], is_big_word);
  while (i > 0 && itl_vi_char_class(str->chars[i - 1], is_big_word) == cls) {
    i -= 1;
  }

  return i;
}

ITL_DEF size_t
itl_vi_find_char(const itl_string_t *str,
                 size_t              from,
                 itl_utf8_t          target,
                 bool                is_forward,
                 bool                is_till,
                 size_t              count,
                 bool               *is_found)
{
  size_t i         = from;
  size_t remaining = count;

  ITL_PTR_ASSIGN(is_found, false);

  while (remaining > 0) {
    if (is_forward) {
      i += 1;
      while (i < str->length && !itl_utf8_equal(str->chars[i], target)) {
        i += 1;
      }
      if (i >= str->length) {
        return from;
      }
    } else {
      if (i == 0) {
        return from;
      }
      i -= 1;
      while (i > 0 && !itl_utf8_equal(str->chars[i], target)) {
        i -= 1;
      }
      if (!itl_utf8_equal(str->chars[i], target)) {
        return from;
      }
    }
    remaining -= 1;
  }

  ITL_PTR_ASSIGN(is_found, true);

  if (is_till) {
    i = is_forward ? i - 1 : i + 1;
  }

  return i;
}

ITL_DEF void
itl_vi_clamp_command_cursor(itl_le_t *le)
{
  if (itl_g_edit_mode == TL_EDIT_MODE_VI_COMMAND && le->line->length > 0 &&
      le->cursor_position >= le->line->length)
  {
    le->cursor_position = le->line->length - 1;
  }
}

/* Moves to the previous empty line, or the next one with is_forward, or to
   the start or the end of the buffer when there is none. */
ITL_DEF void
itl_vi_move_paragraph(itl_le_t *le, bool is_forward)
{
  size_t position = le->cursor_position;

  if (is_forward) {
    position = itl_le_line_end_of(le, position);
    while (position < le->line->length) {
      position += 1;
      if (itl_le_line_end_of(le, position) == position) {
        break;
      }
      position = itl_le_line_end_of(le, position);
    }
  } else {
    position = itl_le_line_start_of(le, position);
    while (position > 0) {
      position = itl_le_line_start_of(le, position - 1);
      if (itl_le_line_end_of(le, position) == position) {
        break;
      }
    }
  }
  le->cursor_position = position;
}

ITL_DEF size_t
itl_vi_resolve_motion(itl_le_t  *le,
                      int        motion_key,
                      itl_utf8_t find_char,
                      size_t     count,
                      bool       is_for_operator,
                      bool      *is_inclusive,
                      bool      *is_valid)
{
  itl_string_t *line   = le->line;
  size_t        pos    = le->cursor_position;
  size_t        target = pos;
  size_t        k;
  bool          is_found;

  ITL_PTR_ASSIGN(is_inclusive, false);
  ITL_PTR_ASSIGN(is_valid, true);

  switch (motion_key) {
  case 'h': target = (count <= pos) ? pos - count : 0; break;

  case 'l':
  case ' ':
    target = pos + count;
    if (target > line->length) {
      target = line->length;
    }
    if (!is_for_operator && line->length > 0 && target >= line->length) {
      target = line->length - 1;
    }
    break;

  case '0': target = itl_le_line_start_of(le, le->cursor_position); break;

  case '{':
  case '}': {
    size_t saved_position = le->cursor_position;
    size_t step;

    for (step = 0; step < count; ++step) {
      itl_vi_move_paragraph(le, motion_key == '}');
    }
    target              = le->cursor_position;
    le->cursor_position = saved_position;
  } break;

  case '$': {
    size_t line_start = itl_le_line_start_of(le, le->cursor_position);
    target            = itl_le_line_end_of(le, le->cursor_position);
    if (!is_for_operator && target > line_start) {
      target -= 1;
    }
  } break;

  case '^': {
    size_t i = itl_le_line_start_of(le, le->cursor_position);
    while (i < line->length && !ITL_LE_IS_NEWLINE(line->chars[i]) &&
           itl_vi_char_class(line->chars[i], false) == 0)
    {
      i += 1;
    }
    target = i;
  } break;

  case 'w':
  case 'W':
    target = pos;
    for (k = 0; k < count; ++k) {
      target = itl_vi_word_forward(line, target, motion_key == 'W');
    }
    break;

  case 'b':
  case 'B':
    target = pos;
    for (k = 0; k < count; ++k) {
      target = itl_vi_word_back(line, target, motion_key == 'B');
    }
    break;

  case 'e':
  case 'E':
    target = pos;
    for (k = 0; k < count; ++k) {
      target = itl_vi_word_end(line, target, motion_key == 'E');
    }
    ITL_PTR_ASSIGN(is_inclusive, true);
    break;

  case 'f':
  case 'F':
  case 't':
  case 'T': {
    bool is_forward = (motion_key == 'f' || motion_key == 't');
    bool is_till    = (motion_key == 't' || motion_key == 'T');

    target = itl_vi_find_char(line, pos, find_char, is_forward, is_till, count,
                              &is_found);
    if (!is_found) {
      ITL_PTR_ASSIGN(is_valid, false);
    } else if (is_forward) {
      ITL_PTR_ASSIGN(is_inclusive, true);
    }

    itl_g_vi_find.target_char = find_char;
    itl_g_vi_find.is_forward  = is_forward;
    itl_g_vi_find.is_till     = is_till;
    itl_g_vi_find.has_pending = true;
  } break;

  case ';':
  case ',': {
    bool is_forward;

    if (!itl_g_vi_find.has_pending) {
      ITL_PTR_ASSIGN(is_valid, false);
      break;
    }

    is_forward = itl_g_vi_find.is_forward;
    if (motion_key == ',') {
      is_forward = !is_forward;
    }

    target = itl_vi_find_char(line, pos, itl_g_vi_find.target_char, is_forward,
                              itl_g_vi_find.is_till, count, &is_found);
    if (!is_found) {
      ITL_PTR_ASSIGN(is_valid, false);
    } else if (is_forward) {
      ITL_PTR_ASSIGN(is_inclusive, true);
    }
  } break;

  default: ITL_PTR_ASSIGN(is_valid, false); break;
  }

  return target;
}

/* The column at which gq, Alt-Q, and M-x fill-paragraph wrap the lines. */
ITL_DEF ITL_THREAD_LOCAL size_t itl_g_wrap_width = 80;

TL_DEF void
tl_set_wrap_width(size_t column_count)
{
  itl_g_wrap_width = column_count;
}

/* Whether the line that starts at line_start holds only blanks. */
ITL_DEF bool
itl_le_line_is_blank(const itl_le_t *le, size_t line_start)
{
  size_t i;

  for (i = line_start;
       i < le->line->length && !ITL_LE_IS_NEWLINE(le->line->chars[i]); ++i)
  {
    if (!ITL_LE_IS_BLANK(le->line->chars[i])) {
      return false;
    }
  }

  return true;
}

/* Wraps the lines from the one that holds first to the one that holds last
   at itl_g_wrap_width columns, as one undo step. Blank lines separate the
   paragraphs and are left empty, and each line of a paragraph starts with the
   leading blanks of its first line. A word wider than the width
   keeps a line of its own. The caret moves to the start of the last wrapped
   line. */
ITL_DEF void
itl_le_wrap_lines(itl_le_t *le, size_t first, size_t last)
{
  itl_char_buf_t *out          = itl_char_buf_alloc();
  itl_string_t   *changed      = itl_string_alloc();
  size_t          start        = itl_le_line_start_of(le, first);
  size_t          stop         = itl_le_line_end_of(le, last);
  size_t          indent_start = 0, indent_end = 0, indent_width = 0;
  size_t          column = 0, written_count = 0, last_row_start = start;
  bool            has_row = false, is_in_paragraph = false;
  size_t          i, j, k;

  for (i = 0; i < start; ++i) {
    itl_char_buf_append_bytes(out, (const char *) le->line->chars[i].bytes,
                              le->line->chars[i].size);
  }

  i = start;
  for (;;) {
    size_t line_end   = itl_le_line_end_of(le, i);
    size_t text_start = i;

    while (text_start < line_end &&
           ITL_LE_IS_BLANK(le->line->chars[text_start]))
    {
      text_start += 1;
    }

    if (text_start == line_end) {
      if (has_row) {
        itl_char_buf_append_byte(out, '\n');
        written_count += 1;
      }
      last_row_start  = start + written_count;
      has_row         = true;
      is_in_paragraph = false;
    } else if (!is_in_paragraph) {
      is_in_paragraph = true;
      indent_start    = i;
      indent_end      = text_start;
      indent_width    = 0;

      for (k = indent_start; k < indent_end; ++k) {
        indent_width += itl_line_char_width(le->line->chars, k);
      }

      column = (size_t) -1;
    }

    for (j = text_start; j < line_end;) {
      size_t word_start, word_width = 0;

      while (j < line_end && ITL_LE_IS_BLANK(le->line->chars[j])) {
        j += 1;
      }

      if (j == line_end) {
        break;
      }

      word_start = j;
      while (j < line_end && !ITL_LE_IS_BLANK(le->line->chars[j])) {
        word_width += itl_line_char_width(le->line->chars, j);
        j += 1;
      }

      if (column == (size_t) -1 || column + 1 + word_width > itl_g_wrap_width) {
        if (has_row) {
          itl_char_buf_append_byte(out, '\n');
          written_count += 1;
        }
        last_row_start = start + written_count;
        has_row        = true;

        for (k = indent_start; k < indent_end; ++k) {
          itl_char_buf_append_bytes(out,
                                    (const char *) le->line->chars[k].bytes,
                                    le->line->chars[k].size);
        }

        written_count += indent_end - indent_start;
        column = indent_width;
      } else {
        itl_char_buf_append_byte(out, ' ');
        written_count += 1;
        column += 1;
      }

      for (k = word_start; k < j; ++k) {
        itl_char_buf_append_bytes(out, (const char *) le->line->chars[k].bytes,
                                  le->line->chars[k].size);
      }

      written_count += j - word_start;
      column += word_width;
    }

    if (line_end >= stop) {
      break;
    }
    i = line_end + 1;
  }

  for (i = stop; i < le->line->length; ++i) {
    itl_char_buf_append_bytes(out, (const char *) le->line->chars[i].bytes,
                              le->line->chars[i].size);
  }

  if (out->size < le->out_size && out->size <= itl_g_line_max &&
      !itl_string_equal_bytes(le->line, out->data, out->size) &&
      itl_string_from_bytes(changed, out->data, out->size))
  {
    itl_le_begin_edit(le);
    itl_string_copy(le->line, changed);
    le->cursor_position           = last_row_start;
    itl_g_tty_should_refresh_text = true;
  }
  itl_vi_clamp_command_cursor(le);
  ITL_STRING_FREE(changed);
  ITL_CHAR_BUF_FREE(out);
}

/* Wraps the paragraph that holds the caret, the lines around it up to a blank
   line or an end of the buffer. */
ITL_DEF void
itl_le_fill_paragraph(itl_le_t *le)
{
  size_t first = itl_le_line_start_of(le, le->cursor_position);
  size_t last  = itl_le_line_end_of(le, le->cursor_position);

  if (itl_le_line_is_blank(le, first)) {
    return;
  }

  while (first > 0) {
    size_t previous_start = itl_le_line_start_of(le, first - 1);

    if (itl_le_line_is_blank(le, previous_start)) {
      break;
    }
    first = previous_start;
  }

  while (last < le->line->length && !itl_le_line_is_blank(le, last + 1)) {
    last = itl_le_line_end_of(le, last + 1);
  }

  itl_le_wrap_lines(le, first, last);
}

ITL_DEF void
itl_vi_apply_operator(itl_le_t            *le,
                      itl_vi_operator_kind op,
                      size_t               from,
                      size_t               to,
                      bool                 is_inclusive)
{
  size_t start = (from <= to) ? from : to;
  size_t end   = (from <= to) ? to : from;
  size_t span_count;

  if (is_inclusive && end < le->line->length) {
    end += 1;
  }

  if (op == ITL_VI_OP_WRAP) {
    itl_le_wrap_lines(le, start, end > start ? end - 1 : start);
    return;
  }

  if (start == end) {
    if (op == ITL_VI_OP_CHANGE) {
      itl_g_edit_mode = TL_EDIT_MODE_VI_INSERT;
    }
    return;
  }

  itl_vi_register_store(le->line, start, end, false);

  span_count          = end - start;
  le->cursor_position = start;

  if (op == ITL_VI_OP_YANK) {
    return;
  }

  ITL_LE_ERASE_FORWARD(le, span_count);

  if (op == ITL_VI_OP_CHANGE) {
    itl_g_edit_mode = TL_EDIT_MODE_VI_INSERT;
  }
}

/* A yank changes nothing, so the dot command keeps repeating the change
   before it, as in vi. */
ITL_DEF void
itl_vi_record_operator(itl_vi_operator_kind op,
                       int                  motion_key,
                       itl_utf8_t           find_char,
                       size_t               count)
{
  if (op == ITL_VI_OP_YANK) {
    return;
  }

  itl_g_vi_last_change.kind             = ITL_VI_CHANGE_OPERATOR;
  itl_g_vi_last_change.operator_kind    = op;
  itl_g_vi_last_change.motion_key       = motion_key;
  itl_g_vi_last_change.find_char        = find_char;
  itl_g_vi_last_change.repeat_count     = count;
  itl_g_vi_last_change.did_enter_insert = (op == ITL_VI_OP_CHANGE);

  if (op != ITL_VI_OP_CHANGE && itl_g_vi_last_change.inserted_text != NULL) {
    itl_string_clear(itl_g_vi_last_change.inserted_text);
  }
}

ITL_DEF void
itl_vi_start_insert_recording(void)
{
  if (itl_g_vi_last_change.inserted_text == NULL) {
    itl_g_vi_last_change.inserted_text = itl_string_alloc();
  } else {
    itl_string_clear(itl_g_vi_last_change.inserted_text);
  }

  itl_g_vi_is_recording_insert = true;
  itl_g_undo_insert_run_open   = false;
}

ITL_DEF void
itl_vi_begin_insert(bool should_record, int entry_key)
{
  itl_g_edit_mode            = TL_EDIT_MODE_VI_INSERT;
  itl_g_undo_insert_run_open = false;

  if (should_record) {
    itl_g_vi_last_change.kind             = ITL_VI_CHANGE_INSERT;
    itl_g_vi_last_change.motion_key       = entry_key;
    itl_g_vi_last_change.repeat_count     = 1;
    itl_g_vi_last_change.did_enter_insert = true;
    itl_vi_start_insert_recording();
  }
}

ITL_DEF void
itl_vi_operator_motion(itl_le_t            *le,
                       itl_vi_operator_kind op,
                       int                  motion_key,
                       itl_utf8_t           find_char,
                       size_t               count)
{
  bool   is_inclusive, is_valid;
  size_t target;

  if (op == ITL_VI_OP_CHANGE && le->cursor_position < le->line->length &&
      itl_vi_char_class(le->line->chars[le->cursor_position], false) != 0)
  {
    if (motion_key == 'w') {
      motion_key = 'e';
    } else if (motion_key == 'W') {
      motion_key = 'E';
    }
  }

  target = itl_vi_resolve_motion(le, motion_key, find_char, count, true,
                                 &is_inclusive, &is_valid);

  if (!is_valid) {
    return;
  }

  itl_vi_record_operator(op, motion_key, find_char, count);
  itl_vi_apply_operator(le, op, le->cursor_position, target, is_inclusive);

  if (op == ITL_VI_OP_CHANGE) {
    itl_vi_start_insert_recording();
  }
}

ITL_DEF void
itl_vi_operator_line(itl_le_t            *le,
                     itl_vi_operator_kind op,
                     int                  doubled_key,
                     size_t               count,
                     bool                 should_record)
{
  itl_utf8_t none  = ITL_ZERO_INIT;
  size_t     start = itl_le_line_start_of(le, le->cursor_position);
  size_t     end   = itl_le_line_end_of(le, le->cursor_position);
  size_t     i;

  for (i = 1; i < count; ++i) {
    if (end >= le->line->length) {
      break;
    }
    end = itl_le_line_end_of(le, end + 1);
  }

  if (should_record) itl_vi_record_operator(op, doubled_key, none, count);

  if (op == ITL_VI_OP_WRAP) {
    itl_le_wrap_lines(le, start, end);
    return;
  }

  itl_vi_register_store(le->line, start, end, true);

  if (op == ITL_VI_OP_YANK) {
    le->cursor_position = start;
    itl_vi_clamp_command_cursor(le);
    return;
  }

  if (op == ITL_VI_OP_CHANGE) {
    le->cursor_position = start;
    ITL_LE_ERASE_FORWARD(le, end - start);
    itl_g_edit_mode = TL_EDIT_MODE_VI_INSERT;
    if (should_record) itl_vi_start_insert_recording();
    return;
  }

  {
    size_t erase_start = start;
    size_t erase_end   = end;

    if (end < le->line->length && ITL_LE_IS_NEWLINE(le->line->chars[end])) {
      erase_end = end + 1;
    } else if (start > 0 && ITL_LE_IS_NEWLINE(le->line->chars[start - 1])) {
      erase_start = start - 1;
    }

    le->cursor_position = erase_start;
    ITL_LE_ERASE_FORWARD(le, erase_end - erase_start);
    itl_vi_clamp_command_cursor(le);
  }
}

ITL_DEF void
itl_vi_apply_bare_motion(itl_le_t  *le,
                         int        motion_key,
                         itl_utf8_t find_char,
                         size_t     count)
{
  bool   is_inclusive, is_valid;
  size_t target = itl_vi_resolve_motion(le, motion_key, find_char, count, false,
                                        &is_inclusive, &is_valid);

  if (is_valid) {
    le->cursor_position = target;
  }

  itl_vi_clamp_command_cursor(le);
}

ITL_DEF void
itl_vi_do_replace(itl_le_t *le, itl_utf8_t ch, size_t count)
{
  bool is_changed = false;
  size_t i;
  size_t new_size = le->line->size;

  if (count == 0 || le->cursor_position + count > le->line->length) {
    return;
  }

  /* A wider replacement can grow the line past the output buffer. */
  for (i = 0; i < count; ++i) {
    if (!itl_utf8_equal(le->line->chars[le->cursor_position + i], ch))
      is_changed = true;
    new_size =
        new_size - le->line->chars[le->cursor_position + i].size + ch.size;
  }
  if (new_size >= le->out_size) {
    return;
  }

  if (!is_changed) {
    le->cursor_position += count - 1;
    return;
  }
  itl_le_begin_edit(le);

  for (i = 0; i < count; ++i) {
    le->line->chars[le->cursor_position + i] = ch;
  }
  le->line->size = new_size;

  le->cursor_position += count - 1;
}

ITL_DEF void
itl_vi_do_tilde(itl_le_t *le, size_t count)
{
  size_t start = le->cursor_position;
  size_t end = start + ITL_MIN(count, le->line->length - start);
  bool did_begin = false;

  for (size_t i = start; i < end; ++i) {
    itl_utf8_t *ch = &le->line->chars[i];
    uint8_t b = ch->bytes[0];
    if (ch->size != 1 || !(isupper(b) || islower(b))) continue;
    if (!did_begin) {
      itl_le_begin_edit(le);
      did_begin = true;
    }
    ch->bytes[0] = (uint8_t) (isupper(b) ? tolower(b) : toupper(b));
  }
  le->cursor_position = end;
  itl_vi_clamp_command_cursor(le);
}

ITL_DEF void
itl_vi_insert_repeated(itl_le_t *le, const char *text, size_t count)
{
  size_t i;

  for (i = 0; i < count; ++i) {
    itl_le_insert_cstr(le, text);
  }
}

ITL_DEF void
itl_vi_paste_lines(itl_le_t   *le,
                   const char *line_text,
                   bool        is_before,
                   size_t      count)
{
  size_t line_end           = itl_le_line_end_of(le, le->cursor_position);
  bool   is_after_last_line = !is_before && line_end >= le->line->length;
  size_t first;

  if (is_before) {
    first = itl_le_line_start_of(le, le->cursor_position);
  } else if (!is_after_last_line) {
    first = line_end + 1;
  } else {
    le->cursor_position = line_end;
    itl_le_insert_cstr(le, "\n");
    first = le->cursor_position;
  }

  le->cursor_position = first;
  itl_vi_insert_repeated(le, line_text, count);
  if (is_after_last_line && le->line->length > 0 &&
      ITL_LE_IS_NEWLINE(le->line->chars[le->line->length - 1]))
  {
    itl_string_erase(le->line, le->line->length, 1, true);
  }
  le->cursor_position = first;
}

ITL_DEF void
itl_vi_do_paste(itl_le_t *le, bool is_before, size_t count)
{
  size_t        reg_index   = itl_vi_register_index(itl_g_vi_pending_register);
  itl_string_t *reg         = itl_vi_register_at(reg_index);
  bool          is_linewise = itl_g_vi_register_is_linewise[reg_index];
  char         *text;

  if (reg->length == 0) {
    return;
  }

  text = (char *) itl_malloc(reg->size + 1);
  if (itl_string_to_cstr(reg, text, reg->size + 1) != TL_SUCCESS) {
    ITL_FREE(text);
    return;
  }

  itl_undo_push_closed(le);

  if (is_linewise) {
    itl_vi_paste_lines(le, text, is_before, count);
    ITL_FREE(text);
    return;
  }

  if (!is_before && le->line->length > 0) {
    itl_le_move_right(le, 1);
  }

  itl_vi_insert_repeated(le, text, count);
  ITL_FREE(text);

  if (le->cursor_position > 0) {
    le->cursor_position -= 1;
  }
}

ITL_DEF tl_status_code
itl_vi_repeat_last_change(itl_le_t *le)
{
  itl_vi_change_kind kind  = itl_g_vi_last_change.kind;
  size_t             count = (itl_g_vi_last_change.repeat_count == 0)
                                 ? 1
                                 : itl_g_vi_last_change.repeat_count;
  char               text[ITL_STRING_MAX_LEN];

  itl_g_vi_is_recording_insert = false;

  switch (kind) {
  case ITL_VI_CHANGE_INSERT:
    switch (itl_g_vi_last_change.motion_key) {
    case 'a':
      if (le->line->length > 0) {
        itl_le_move_right(le, 1);
      }
      break;
    case 'A':
      le->cursor_position = itl_le_line_end_of(le, le->cursor_position);
      break;
    case 'o':
    case 'O':
      itl_vi_open_line(le, itl_g_vi_last_change.motion_key == 'O');
      break;
    case 'I': {
      itl_utf8_t none = ITL_ZERO_INIT;
      bool       is_inclusive, is_valid;
      le->cursor_position = itl_vi_resolve_motion(le, '^', none, 1, false,
                                                  &is_inclusive, &is_valid);
    } break;
    default: break;
    }

    if (itl_g_vi_last_change.inserted_text != NULL &&
        itl_string_to_cstr(itl_g_vi_last_change.inserted_text, text,
                           sizeof(text)) == TL_SUCCESS)
    {
      itl_le_insert_cstr(le, text);
    }
    break;

  case ITL_VI_CHANGE_OPERATOR: {
    itl_vi_operator_kind op =
        (itl_vi_operator_kind) itl_g_vi_last_change.operator_kind;
    int  motion_key = itl_g_vi_last_change.motion_key;
    bool is_doubled = (motion_key == 'd' || motion_key == 'c' ||
                       motion_key == 'y' || motion_key == 'q');
    bool did_apply  = false;
    const itl_string_t *inserted = itl_g_vi_last_change.did_enter_insert
        ? itl_g_vi_last_change.inserted_text : NULL;

    itl_g_vi_pending_register = 0;

    if (is_doubled) {
      itl_vi_operator_line(le, op, motion_key, count, false);
      did_apply = true;
    } else {
      bool   is_inclusive, is_valid;
      size_t target =
          itl_vi_resolve_motion(le, motion_key, itl_g_vi_last_change.find_char,
                                count, true, &is_inclusive, &is_valid);
      if (is_valid) {
        itl_vi_apply_operator(le, op, le->cursor_position, target,
                              is_inclusive);
        did_apply = true;
      }
    }

    itl_g_vi_is_recording_insert = false;

    if (did_apply && inserted != NULL) {
      size_t i;
      for (i = 0; i < inserted->length; ++i) {
        if (!itl_le_insert(le, inserted->chars[i])) break;
      }
    }
    if (did_apply && itl_g_vi_last_change.did_enter_insert) {
      itl_g_edit_mode = TL_EDIT_MODE_VI_COMMAND;
    }
  } break;

  case ITL_VI_CHANGE_REPLACE:
    itl_vi_do_replace(le, itl_g_vi_last_change.replace_char, count);
    break;

  case ITL_VI_CHANGE_TILDE: itl_vi_do_tilde(le, count); break;

  case ITL_VI_CHANGE_PASTE:
    itl_g_vi_pending_register = 0;
    itl_vi_do_paste(le, itl_g_vi_last_change.is_paste_before, count);
    break;

  default: break;
  }

  itl_vi_clamp_command_cursor(le);
  return TL_SUCCESS;
}

/* Takes the target of an f, F, t or T motion. Any other key, or a find the
   terminal never completes, yields the zero character. */
ITL_DEF itl_utf8_t
itl_vi_read_find_char(itl_le_t *le, uint8_t motion_byte)
{
  itl_utf8_t find_char = ITL_ZERO_INIT;
  uint8_t    target_byte;

  if (motion_byte != 'f' && motion_byte != 'F' && motion_byte != 't' &&
      motion_byte != 'T')
  {
    return find_char;
  }
  if (itl_le_await_chord(le, ITL_PREFIX_VI_FIND, motion_byte) &&
      ITL_READ_BYTE(&target_byte))
  {
    find_char = itl_utf8_parse(target_byte);
  }

  return find_char;
}

/* Takes the next key of a selection loop. A false result ends the loop: the
   input ended, a bare escape arrived, or the key is unknown. */
ITL_DEF bool
itl_modal_read_key(uint8_t *byte, int *key)
{
  if (!ITL_READ_BYTE(byte)) {
    return false;
  }
  if (*byte == 27 && !itl_input_is_pending()) {
    return false;
  }

  *key = itl_esc_parse(*byte);

  return (*key & TL_MASK_KEY) != TL_KEY_UNKN;
}

/* Hands a selection loop's screen state back to the caller's edit mode. */
ITL_DEF void
itl_modal_leave(itl_le_t *le, int mode, bool should_clamp)
{
  itl_search_spans_clear();
  itl_g_edit_mode = mode;
  if (should_clamp) {
    itl_vi_clamp_command_cursor(le);
  }
  itl_g_tty_should_refresh_text = true;
}

ITL_DEF void
itl_vi_step_visual_row(itl_le_t *le, bool is_up)
{
  itl_le_metrics_t m = itl_le_compute_metrics(le, itl_g_tty_prev_cols);

  if (is_up && m.cursor_row > le->prompt_rows) {
    le->cursor_position = itl_le_index_at_visual(
        le, itl_g_tty_prev_cols, m.cursor_row - 1, m.cursor_col);
  } else if (!is_up && m.cursor_row + 1 < m.total_rows) {
    le->cursor_position = itl_le_index_at_visual(
        le, itl_g_tty_prev_cols, m.cursor_row + 1, m.cursor_col);
  }
}

ITL_DEF tl_status_code
itl_vi_visual_loop(itl_le_t *le, bool is_linewise, size_t anchor)
{
  uint8_t byte;

  itl_g_vi_visual_anchor = anchor;
  itl_g_edit_mode        = TL_EDIT_MODE_VI_VISUAL;

  while (true) {
    size_t selection_start =
        ITL_MIN(itl_g_vi_visual_anchor, le->cursor_position);
    size_t selection_end = ITL_MAX(itl_g_vi_visual_anchor, le->cursor_position);
    int    key, kind;

    itl_g_search_span_count = 0;
    if (le->line->length > 0) {
      size_t span_start = selection_start;
      size_t span_end;

      if (is_linewise) {
        span_start = itl_le_line_start_of(le, selection_start);
        span_end   = itl_le_line_end_of(le, selection_end);
      } else {
        span_end = selection_end + 1;
        if (span_end > le->line->length) {
          span_end = le->line->length;
        }
      }
      itl_search_span_add(span_start, span_end, ITL_VI_SGR_SELECT);
    }
    itl_g_search_spans_active     = true;
    itl_g_tty_should_refresh_text = true;
    itl_le_tty_refresh(le);

    if (!itl_modal_read_key(&byte, &key) || byte == 'v') {
      break;
    }
    kind = key & TL_MASK_KEY;

    switch (kind) {
    case TL_KEY_ENTER:
    case TL_KEY_EOF:
    case TL_KEY_INTERRUPT:
    case TL_KEY_SUSPEND:
      itl_modal_leave(le, TL_EDIT_MODE_VI_COMMAND, true);
      itl_le_tty_refresh(le);
      return itl_le_key_handle(le, key);

    case TL_KEY_LEFT:
    case TL_KEY_RIGHT:
    case TL_KEY_HOME:
    case TL_KEY_END:   itl_le_key_handle(le, key); continue;

    case TL_KEY_UP:
    case TL_KEY_DOWN: itl_vi_step_visual_row(le, kind == TL_KEY_UP); continue;

    /* A drag moves the caret, and a press leaves the selection where it
       lands. */
    case TL_KEY_MOUSE: {
      size_t index;

      if (itl_le_mouse_scroll(le) || !itl_le_mouse_index(le, &index)) {
        continue;
      }
      if (ITL_MOUSE_IS_DRAG()) {
        le->cursor_position = index;
        continue;
      }
      itl_modal_leave(le, TL_EDIT_MODE_VI_COMMAND, false);
      itl_g_mouse_anchor = le->cursor_position = index;
      itl_vi_clamp_command_cursor(le);
      return TL_SUCCESS;
    }

    default: break;
    }

    if (byte == 'j' || byte == 'k') {
      itl_vi_step_visual_row(le, byte == 'k');
      continue;
    }

    /* A colon command acts on the selected lines, as :'<,'> does in vi. */
    if (byte == ':') {
      itl_g_vi_ex_range_start = itl_le_line_start_of(le, selection_start);
      itl_g_vi_ex_range_end   = itl_le_line_end_of(le, selection_end);
      itl_g_vi_ex_has_range   = true;
      itl_modal_leave(le, TL_EDIT_MODE_VI_COMMAND, true);
      le->cursor_position = itl_g_vi_ex_range_start;

      return itl_vi_ex_command(le);
    }

    if (byte == 'g') {
      uint8_t second_byte;

      if (!ITL_READ_BYTE(&second_byte)) {
        break;
      }
      if (second_byte == 'q') {
        size_t top_line    = itl_le_line_index_of(le, selection_start);
        size_t bottom_line = itl_le_line_index_of(le, selection_end);

        /* The wrap goes through the doubled operator, so . wraps as many
           lines again. */
        itl_search_spans_clear();
        le->cursor_position = itl_le_line_start_at_index(le, top_line);
        itl_vi_operator_line(le, ITL_VI_OP_WRAP, 'q',
                             bottom_line - top_line + 1, true);
        itl_g_edit_mode               = TL_EDIT_MODE_VI_COMMAND;
        itl_g_tty_should_refresh_text = true;
        itl_vi_clamp_command_cursor(le);
        return TL_SUCCESS;
      }
      if (second_byte == 27) {
        (void) itl_esc_parse(second_byte);
      }
      continue;
    }

    if (byte == 'd' || byte == 'x' || byte == 'c' || byte == 'y') {
      itl_vi_operator_kind op =
          (byte == 'y') ? ITL_VI_OP_YANK
                        : ((byte == 'c') ? ITL_VI_OP_CHANGE : ITL_VI_OP_DELETE);

      itl_search_spans_clear();

      if (is_linewise) {
        size_t top_line     = itl_le_line_index_of(le, selection_start);
        size_t bottom_line  = itl_le_line_index_of(le, selection_end);
        le->cursor_position = itl_le_line_start_at_index(le, top_line);
        itl_vi_operator_line(le, op, (int) byte, bottom_line - top_line + 1, true);

        if (op != ITL_VI_OP_CHANGE) {
          itl_g_edit_mode = TL_EDIT_MODE_VI_COMMAND;
        }
      } else {
        itl_vi_apply_operator(le, op, selection_start, selection_end, true);

        if (op == ITL_VI_OP_CHANGE) {
          itl_g_vi_last_change.kind = ITL_VI_CHANGE_NONE;
          itl_vi_start_insert_recording();
        } else {
          itl_g_edit_mode = TL_EDIT_MODE_VI_COMMAND;
          itl_vi_clamp_command_cursor(le);
        }
      }

      itl_g_tty_should_refresh_text = true;
      return TL_SUCCESS;
    }

    {
      itl_utf8_t find_char = itl_vi_read_find_char(le, byte);
      bool       is_inclusive, is_valid;
      size_t     target;

      target = itl_vi_resolve_motion(le, (int) byte, find_char, 1, false,
                                     &is_inclusive, &is_valid);
      if (is_valid) {
        le->cursor_position = target;
      }
    }
  }

  itl_modal_leave(le, TL_EDIT_MODE_VI_COMMAND, true);
  itl_le_tty_refresh(le);

  return TL_SUCCESS;
}

ITL_DEF void
itl_vi_block_insert_apply(itl_le_t *le)
{
  char   text[ITL_STRING_MAX_LEN];
  size_t row;
  size_t top_start;

  itl_g_vi_block_insert_active = false;

  if (itl_g_vi_last_change.inserted_text == NULL ||
      itl_g_vi_last_change.inserted_text->length == 0)
  {
    return;
  }
  if (itl_string_to_cstr(itl_g_vi_last_change.inserted_text, text,
                         sizeof(text)) != TL_SUCCESS)
  {
    return;
  }

  if (strchr(text, '\n') != NULL) {
    return;
  }

  itl_g_undo_insert_run_open = true;

  for (row = 1; row < itl_g_vi_block_insert_row_count; ++row) {
    size_t line_start =
        itl_le_line_start_at_index(le, itl_g_vi_block_insert_top_line + row);
    size_t line_end = itl_le_line_end_of(le, line_start);

    if (line_end - line_start < itl_g_vi_block_insert_column) {
      continue;
    }

    le->cursor_position = line_start + itl_g_vi_block_insert_column;
    itl_le_insert_cstr(le, text);
  }

  top_start = itl_le_line_start_at_index(le, itl_g_vi_block_insert_top_line);
  le->cursor_position = top_start + itl_g_vi_block_insert_column;
  if (le->cursor_position > le->line->length) {
    le->cursor_position = le->line->length;
  }
}

ITL_DEF tl_status_code
itl_vi_block_loop(itl_le_t *le, int return_mode)
{
  uint8_t byte;

  bool was_vertical = false;

  itl_g_vi_block_anchor      = le->cursor_position;
  itl_g_vi_block_return_mode = return_mode;
  itl_g_edit_mode            = TL_EDIT_MODE_VI_VISUAL;

  while (true) {
    size_t anchor_line = itl_le_line_index_of(le, itl_g_vi_block_anchor);
    size_t cursor_line = itl_le_line_index_of(le, le->cursor_position);
    size_t anchor_column =
        itl_g_vi_block_anchor - itl_le_line_start_of(le, itl_g_vi_block_anchor);
    size_t cursor_column =
        le->cursor_position - itl_le_line_start_of(le, le->cursor_position);
    size_t top_line     = ITL_MIN(anchor_line, cursor_line);
    size_t bottom_line  = ITL_MAX(anchor_line, cursor_line);
    size_t left_column  = ITL_MIN(anchor_column, cursor_column);
    size_t right_column = ITL_MAX(anchor_column, cursor_column);
    int    key, kind;
    size_t row;

    itl_g_search_span_count = 0;
    for (row = top_line; row <= bottom_line &&
                         itl_g_search_span_count < ITL_HIGHLIGHT_MAX_SPANS;
         ++row)
    {
      size_t line_start = itl_le_line_start_at_index(le, row);
      size_t line_end   = itl_le_line_end_of(le, line_start);
      size_t span_start = ITL_MIN(line_start + left_column, line_end);
      size_t span_end   = ITL_MIN(line_start + right_column + 1, line_end);

      if (span_start < span_end) {
        itl_search_span_add(span_start, span_end, ITL_VI_SGR_SELECT);
      } else if (line_end < le->line->length) {
        /* The block covers no column on this line, an empty line or one shorter
           than the left edge. A one-cell span on its newline draws a reversed
           space there so the selection and the mock cursor still show. */
        itl_search_span_add(line_end, line_end + 1, ITL_VI_SGR_SELECT);
      }
    }
    itl_g_search_spans_active     = true;
    itl_g_tty_should_refresh_text = true;
    itl_le_tty_refresh(le);

    if (!itl_modal_read_key(&byte, &key) || byte == 22) {
      break;
    }
    kind = key & TL_MASK_KEY;

    switch (kind) {
    case TL_KEY_ENTER:
    case TL_KEY_EOF:
    case TL_KEY_INTERRUPT:
    case TL_KEY_SUSPEND:
      itl_modal_leave(le, return_mode, false);
      itl_le_tty_refresh(le);
      return itl_le_key_handle(le, key);

    case TL_KEY_LEFT:
    case TL_KEY_RIGHT:
    case TL_KEY_HOME:
    case TL_KEY_END:
      was_vertical = false;
      itl_le_key_handle(le, key);
      continue;

    default: break;
    }

    if (kind == TL_KEY_UP || kind == TL_KEY_DOWN || byte == 'j' || byte == 'k')
    {
      itl_le_metrics_t m     = itl_le_compute_metrics(le, itl_g_tty_prev_cols);
      bool             is_up = (kind == TL_KEY_UP || byte == 'k');
      if (!was_vertical) {
        le->goal_column = m.cursor_col;
      }
      if (is_up && m.cursor_row > le->prompt_rows) {
        le->cursor_position = itl_le_index_at_visual(
            le, itl_g_tty_prev_cols, m.cursor_row - 1, le->goal_column);
      } else if (!is_up && m.cursor_row + 1 < m.total_rows) {
        le->cursor_position = itl_le_index_at_visual(
            le, itl_g_tty_prev_cols, m.cursor_row + 1, le->goal_column);
      }
      was_vertical = true;
      continue;
    }

    if (byte == 'd' || byte == 'x') {
      itl_undo_push_closed(le);

      row = bottom_line + 1;
      while (row > top_line) {
        size_t line_start, line_end, span_start, span_end;
        row -= 1;
        line_start = itl_le_line_start_at_index(le, row);
        line_end   = itl_le_line_end_of(le, line_start);
        span_start = ITL_MIN(line_start + left_column, line_end);
        span_end   = ITL_MIN(line_start + right_column + 1, line_end);
        if (span_start < span_end) {
          itl_string_erase(le->line, span_end, span_end - span_start, true);
        }
      }

      le->cursor_position =
          itl_le_line_start_at_index(le, top_line) + left_column;
      itl_modal_leave(le, return_mode, return_mode == TL_EDIT_MODE_VI_COMMAND);
      return TL_SUCCESS;
    }

    if (byte == 'I' || byte == 'c' || byte == 'C') {
      size_t top_start    = itl_le_line_start_at_index(le, top_line);
      size_t top_length   = itl_le_line_end_of(le, top_start) - top_start;
      size_t enter_column = ITL_MIN(left_column, top_length);

      itl_search_spans_clear();
      itl_g_vi_block_insert_active    = true;
      itl_g_vi_block_insert_top_line  = top_line;
      itl_g_vi_block_insert_row_count = bottom_line - top_line + 1;
      itl_g_vi_block_insert_column    = left_column;
      le->cursor_position             = top_start + enter_column;
      itl_vi_begin_insert(true, 'i');
      itl_g_tty_should_refresh_text = true;
      return TL_SUCCESS;
    }

    {
      itl_utf8_t find_char = itl_vi_read_find_char(le, byte);
      bool       is_inclusive, is_valid;
      size_t     target;

      target = itl_vi_resolve_motion(le, (int) byte, find_char, 1, false,
                                     &is_inclusive, &is_valid);
      if (is_valid) {
        size_t line_start   = itl_le_line_start_of(le, le->cursor_position);
        size_t line_end     = itl_le_line_end_of(le, line_start);
        le->cursor_position = ITL_MIN(ITL_MAX(target, line_start), line_end);
      }
      was_vertical = false;
    }
  }

  itl_modal_leave(le, return_mode, return_mode == TL_EDIT_MODE_VI_COMMAND);
  itl_le_tty_refresh(le);

  return TL_SUCCESS;
}

/* Whether the key is a Shift-modified caret move, which opens or grows the
   emacs selection of the full-screen layout. */
ITL_DEF bool
itl_key_is_shift_motion(int key)
{
  int kind = key & TL_MASK_KEY;

  return (key & TL_MOD_SHIFT) != 0 &&
         (kind == TL_KEY_LEFT || kind == TL_KEY_RIGHT || kind == TL_KEY_UP ||
          kind == TL_KEY_DOWN || kind == TL_KEY_HOME || kind == TL_KEY_END ||
          kind == TL_KEY_PAGE_UP || kind == TL_KEY_PAGE_DOWN);
}

/* Moves the caret for a caret move with or without Shift. Up and Down step a
   visual row and never recall history, and with Ctrl they move by paragraph. */
ITL_DEF void
itl_emacs_selection_move(itl_le_t *le, int key)
{
  int kind = key & TL_MASK_KEY;

  if ((kind == TL_KEY_UP || kind == TL_KEY_DOWN) && (key & TL_MOD_CTRL) == 0) {
    itl_vi_step_visual_row(le, kind == TL_KEY_UP);
    return;
  }
  (void) itl_le_key_handle(le, key & ~TL_MOD_SHIFT);
}

/* Erases the selection [start, end) as one undo step and leaves the caret at
   its start. */
ITL_DEF void
itl_le_erase_selection(itl_le_t *le, size_t start, size_t end)
{
  le->cursor_position = start;
  itl_le_erase(le, end - start, false);
}

/* The emacs selection of the full-screen layout, from anchor to the caret.
   Shift with a caret move and a drag of the first button grow it. Backspace
   and Delete erase it, Ctrl-W kills it, Alt-W copies it, Alt-Q wraps its
   lines, and typed text replaces it. Ctrl-G, a bare escape, or a caret move
   without Shift leaves it, and any other key leaves it and runs. */
ITL_DEF tl_status_code
itl_emacs_selection_loop(itl_le_t *le, size_t anchor)
{
  uint8_t byte;
  bool    is_key;

  itl_ghost_clear();
  itl_g_emacs_selection_active = true;

  while (true) {
    size_t start = ITL_MIN(anchor, le->cursor_position);
    size_t end   = ITL_MAX(anchor, le->cursor_position);
    int    key, kind;

    itl_g_search_span_count = 0;
    if (start < end) {
      itl_search_span_add(start, end, ITL_VI_SGR_SELECT);
    }
    itl_g_search_spans_active     = true;
    itl_g_tty_should_refresh_text = true;
    itl_le_tty_refresh(le);

    byte   = 0;
    is_key = itl_modal_read_key(&byte, &key);

    /* Ctrl-V, which parses to no key, carries the selected text into
       multi-cursor mode, where each added cursor gets a new row holding a
       copy of it. */
    if (byte == 22) {
      itl_string_t  *paste = itl_string_alloc();
      tl_status_code code;
      size_t         index;

      for (index = start; index < end; ++index) {
        itl_string_insert(paste, paste->length, le->line->chars[index]);
      }
      itl_g_emacs_selection_active = false;
      itl_search_spans_clear();
      code = itl_emacs_multicursor_loop(le, paste->length > 0 ? paste : NULL);
      ITL_STRING_FREE(paste);

      return code;
    }

    if (!is_key || byte == 7) {
      break;
    }
    kind = key & TL_MASK_KEY;

    if (itl_key_is_shift_motion(key)) {
      itl_emacs_selection_move(le, key);
      continue;
    }

    if (kind == TL_KEY_MOUSE) {
      size_t index;

      if (itl_le_mouse_scroll(le) || !itl_le_mouse_index(le, &index)) {
        continue;
      }
      if (ITL_MOUSE_IS_DRAG()) {
        le->cursor_position = index;
        continue;
      }
      itl_g_emacs_selection_active = false;
      itl_search_spans_clear();
      itl_g_mouse_anchor = le->cursor_position = index;
      itl_g_tty_should_refresh_text = true;
      return TL_SUCCESS;
    }

    itl_g_emacs_selection_active = false;
    itl_search_spans_clear();
    itl_g_tty_should_refresh_text = true;

    if (byte == 23 || kind == TL_KEY_COPY_REGION) {
      itl_kill_ring_save(le->line, start, end, false, false);
      if (byte == 23) {
        itl_le_erase_selection(le, start, end);
      }
      itl_g_le_action = ITL_LE_ACTION_KILL;
      itl_le_tty_refresh(le);
      return TL_SUCCESS;
    }

    if (key == TL_KEY_BACKSPACE || key == TL_KEY_DELETE) {
      itl_le_erase_selection(le, start, end);
      itl_le_tty_refresh(le);
      return TL_SUCCESS;
    }

    if (kind == TL_KEY_FILL) {
      itl_le_wrap_lines(le, start, end > start ? end - 1 : end);
      itl_le_tty_refresh(le);
      return TL_SUCCESS;
    }

    /* An Alt-modified key arrives with its escape byte, which is not text. */
    if (key == TL_KEY_CHAR) {
      itl_le_erase_selection(le, start, end);
      (void) itl_le_insert(le, itl_utf8_parse(byte));
      itl_le_tty_refresh(le);
      return TL_SUCCESS;
    }

    if (kind == TL_KEY_PASTE_BEGIN) {
      itl_le_erase_selection(le, start, end);
      itl_g_is_reading_paste = true;
      itl_le_read_paste(le);
      itl_g_is_reading_paste = false;
      itl_le_tty_refresh(le);
      return TL_SUCCESS;
    }

    itl_le_tty_refresh(le);
    if (kind == TL_KEY_UP || kind == TL_KEY_DOWN) {
      size_t position_before_move = le->cursor_position;

      itl_emacs_selection_move(le, key);
      /* At the prompt, an Up or Down that cannot move the caret acts as the
         key alone and recalls history. */
      if (!itl_g_full_screen && le->cursor_position == position_before_move) {
        return itl_le_key_handle(le, key);
      }
      return TL_SUCCESS;
    }

    if (kind == TL_KEY_EXECUTE_COMMAND) {
      tl_status_code code;

      itl_g_emacs_has_region   = start < end;
      itl_g_emacs_region_start = start;
      itl_g_emacs_region_end   = end;
      code                     = itl_le_key_handle(le, key);
      itl_g_emacs_has_region   = false;

      return code;
    }

    return itl_le_key_handle(le, key);
  }

  itl_g_emacs_selection_active = false;
  itl_search_spans_clear();
  if (itl_g_open_file_callback != NULL && itl_g_full_screen) {
    itl_le_invalidate_prev_frame();
  }
  itl_g_tty_should_refresh_text = true;
  itl_le_tty_refresh(le);

  return TL_SUCCESS;
}

/* The emacs multi-cursor mode. Up and Down add a cursor on the row above or
   below. With paste, they add a new row holding paste above the top row or
   below the bottom row instead, and put a cursor on it. */
ITL_DEF tl_status_code
itl_emacs_multicursor_loop(itl_le_t *le, const itl_string_t *paste)
{
  uint8_t byte;
  size_t  anchor_line = itl_le_line_index_of(le, le->cursor_position);
  size_t  active_line = anchor_line;
  size_t  column =
      le->cursor_position - itl_le_line_start_of(le, le->cursor_position);
  bool did_push_undo = false;

  itl_g_multicursor_active = true;

  while (true) {
    size_t total_lines  = itl_le_line_index_of(le, le->line->length) + 1;
    size_t top_line     = ITL_MIN(anchor_line, active_line);
    size_t bottom_line  = ITL_MAX(anchor_line, active_line);
    size_t active_start = itl_le_line_start_at_index(le, active_line);
    size_t active_end   = itl_le_line_end_of(le, active_start);
    int    key, kind;
    size_t row;

    itl_g_search_span_count = 0;
    for (row = top_line; row <= bottom_line &&
                         itl_g_search_span_count < ITL_HIGHLIGHT_MAX_SPANS;
         ++row)
    {
      size_t line_start = itl_le_line_start_at_index(le, row);
      size_t line_end   = itl_le_line_end_of(le, line_start);
      size_t marker     = line_start + column;

      if (marker > line_end) {
        marker = line_end;
      }
      if (row != active_line && marker < line_end) {
        itl_search_span_add(marker, marker + 1, ITL_VI_SGR_SELECT);
      } else if (row != active_line && line_end < le->line->length) {
        /* The line has no character under the marker, an empty line or one
           shorter than the column. A one-cell span on its newline draws a
           reversed space there to stand in for the mock cursor. */
        itl_search_span_add(line_end, line_end + 1, ITL_VI_SGR_SELECT);
      }
    }
    itl_g_search_spans_active = true;

    le->cursor_position           = (column < active_end - active_start)
                                        ? active_start + column
                                        : active_end;
    itl_g_tty_should_refresh_text = true;
    itl_le_tty_refresh(le);

    if (!itl_modal_read_key(&byte, &key) || byte == 7) {
      break;
    }
    kind = key & TL_MASK_KEY;

    if (kind == TL_KEY_ENTER || kind == TL_KEY_EOF ||
        kind == TL_KEY_INTERRUPT || kind == TL_KEY_SUSPEND)
    {
      itl_search_spans_clear();
      itl_g_multicursor_active      = false;
      itl_g_tty_should_refresh_text = true;
      itl_le_tty_refresh(le);
      return itl_le_key_handle(le, key);
    }

    if ((kind == TL_KEY_UP || kind == TL_KEY_DOWN) && paste != NULL) {
      itl_utf8_t newline   = itl_utf8_new((const uint8_t *) "\n", 1);
      size_t     row_count = 1;
      size_t     at, index;

      if (le->line->size + paste->size + 1 >= le->out_size) {
        continue;
      }
      for (index = 0; index < paste->length; ++index) {
        if (paste->chars[index].size == 1 &&
            paste->chars[index].bytes[0] == '\n')
        {
          row_count += 1;
        }
      }
      if (!did_push_undo) {
        itl_undo_push(le);
        did_push_undo = true;
      }
      if (kind == TL_KEY_UP) {
        at = itl_le_line_start_at_index(le, top_line);
        itl_string_insert(le->line, at, newline);
      } else {
        at = itl_le_line_start_at_index(le, bottom_line);
        at = itl_le_line_end_of(le, at);
      }
      for (index = paste->length; index > 0; --index) {
        itl_string_insert(le->line, at, paste->chars[index - 1]);
      }
      if (kind == TL_KEY_UP) {
        anchor_line = bottom_line + row_count;
        active_line = top_line;
      } else {
        itl_string_insert(le->line, at, newline);
        anchor_line = top_line;
        active_line = bottom_line + row_count;
      }
      continue;
    }

    if (kind == TL_KEY_UP) {
      if (active_line > 0) {
        active_line -= 1;
      }
      continue;
    }
    if (kind == TL_KEY_DOWN) {
      if (active_line + 1 < total_lines) {
        active_line += 1;
      }
      continue;
    }

    if (kind == TL_KEY_LEFT || kind == TL_KEY_RIGHT || kind == TL_KEY_HOME ||
        kind == TL_KEY_END)
    {
      itl_le_key_handle(le, key);
      if (le->cursor_position < active_start) {
        le->cursor_position = active_start;
      }
      if (le->cursor_position > active_end) {
        le->cursor_position = active_end;
      }
      column = le->cursor_position - active_start;
      continue;
    }

    if (kind == TL_KEY_BACKSPACE) {
      if (column > 0) {
        if (!did_push_undo) {
          itl_undo_push(le);
          did_push_undo = true;
        }
        row = bottom_line + 1;
        while (row > top_line) {
          size_t line_start, line_end, at;
          row -= 1;
          line_start = itl_le_line_start_at_index(le, row);
          line_end   = itl_le_line_end_of(le, line_start);
          at         = line_start + column;
          if (at > line_end) at = line_end;
          if (at > line_start) {
            itl_string_erase(le->line, at, 1, true);
          }
        }
        column -= 1;
      }
      continue;
    }

    /* An Alt-modified key arrives with its escape byte, which is not text. */
    if (key == TL_KEY_CHAR) {
      itl_utf8_t ch        = itl_utf8_parse(byte);
      size_t     row_count = bottom_line - top_line + 1;

      if (le->line->size + ch.size * row_count >= le->out_size) {
        continue;
      }
      if (!did_push_undo) {
        itl_undo_push(le);
        did_push_undo = true;
      }
      row = bottom_line + 1;
      while (row > top_line) {
        size_t line_start, line_end, at;
        row -= 1;
        line_start = itl_le_line_start_at_index(le, row);
        line_end   = itl_le_line_end_of(le, line_start);
        at         = line_start + column;
        if (at > line_end) {
          at = line_end;
        }
        itl_string_insert(le->line, at, ch);
      }
      column += 1;
      continue;
    }
  }

  itl_search_spans_clear();
  itl_g_multicursor_active = false;

  {
    size_t active_start = itl_le_line_start_at_index(le, active_line);
    size_t active_end   = itl_le_line_end_of(le, active_start);
    le->cursor_position = active_start + column;
    if (le->cursor_position > active_end) {
      le->cursor_position = active_end;
    }
  }
  itl_g_tty_should_refresh_text = true;
  itl_le_tty_refresh(le);

  return TL_SUCCESS;
}

ITL_DEF bool
itl_vi_ex_is_line_number(const char *command)
{
  size_t i;

  for (i = 0; command[i] != '\0'; ++i) {
    if (command[i] < '0' || command[i] > '9') {
      return false;
    }
  }

  return i > 0;
}

ITL_DEF bool
itl_vi_ex_is_quit(const char *command)
{
  return strcmp(command, "q") == 0 || strcmp(command, "q!") == 0 ||
         strcmp(command, "quit") == 0;
}

ITL_DEF bool
itl_vi_ex_is_write(const char *command)
{
  return strcmp(command, "w") == 0 || strcmp(command, "write") == 0;
}

ITL_DEF bool
itl_vi_ex_is_write_quit(const char *command)
{
  return strcmp(command, "wq") == 0 || strcmp(command, "wq!") == 0 ||
         strcmp(command, "wqa") == 0 || strcmp(command, "wqa!") == 0 ||
         strcmp(command, "x") == 0;
}

/* Parses one field of an ex substitution up to an unescaped delimiter into
   field, where a backslash before the delimiter keeps it literal. Returns the
   position past the field, or NULL when field_size is too small. */
ITL_DEF const char *
itl_vi_ex_substitute_field(const char *at,
                           char        delimiter,
                           char       *field,
                           size_t      field_size,
                           size_t     *field_len)
{
  size_t len = 0;

  while (*at != '\0' && *at != delimiter) {
    if (at[0] == '\\' && at[1] == delimiter) {
      at += 1;
    }
    if (len + 1 >= field_size) {
      return NULL;
    }
    field[len++] = *at++;
  }
  field[len] = '\0';
  *field_len = len;

  return at;
}

/* One substitution: the text to find and its replacement. is_regex matches a
   POSIX basic regular expression when regex support is built in. The vi
   replacement takes & as the match, and with is_emacs_syntax the replacement
   takes \& as the match instead, as replace-regexp does. In both, \1 through
   \9 stand for the groups. */
typedef struct
{
  char   old_text[64];
  size_t old_len;
  char   new_text[64];
  size_t new_len;
  bool   is_whole;
  bool   is_global;
  bool   is_regex;
  bool   is_emacs_syntax;
} itl_substitution;

/* The last substitution of the colon command line, for & and &&. */
ITL_DEF ITL_THREAD_LOCAL itl_substitution itl_g_vi_last_substitution;
ITL_DEF ITL_THREAD_LOCAL bool itl_g_vi_has_last_substitution = false;

/* Finds the first match of substitution in the first length bytes of text,
   which end with a NUL byte. pattern is the compiled regular expression of a
   regex substitution. Returns false when nothing matches. */
ITL_DEF bool
itl_substitution_find(const itl_substitution *substitution,
                      const void             *pattern,
                      const char             *text,
                      size_t                  length,
                      bool                    is_line_start,
                      size_t                  groups[10][2])
{
  size_t i;

#if defined ITL_HAS_REGEX
  if (substitution->is_regex) {
    regmatch_t matches[10];

    if (regexec((const regex_t *) pattern, text, 10, matches,
                is_line_start ? 0 : REG_NOTBOL) != 0)
    {
      return false;
    }
    for (i = 0; i < 10; ++i) {
      groups[i][0] = matches[i].rm_so < 0 ? 0 : (size_t) matches[i].rm_so;
      groups[i][1] = matches[i].rm_so < 0 ? 0 : (size_t) matches[i].rm_eo;
    }

    return true;
  }
#endif
  (void) pattern;
  (void) is_line_start;
  for (i = 0; i + substitution->old_len <= length; ++i) {
    if (memcmp(text + i, substitution->old_text, substitution->old_len) == 0) {
      memset(groups, 0, sizeof(size_t) * 20);
      groups[0][0] = i;
      groups[0][1] = i + substitution->old_len;
      return true;
    }
  }

  return false;
}

/* Appends the replacement of one match to out. The replacement of a literal
   substitution is literal, and a backslash before any other byte keeps that
   byte. */
ITL_DEF void
itl_substitution_append(itl_char_buf_t         *out,
                        const itl_substitution *substitution,
                        const char             *text,
                        size_t                  groups[10][2])
{
  const char *replacement = substitution->new_text;
  size_t      i;

  if (!substitution->is_regex) {
    itl_char_buf_append_bytes(out, replacement, substitution->new_len);
    return;
  }
  for (i = 0; i < substitution->new_len; ++i) {
    char c = replacement[i];

    if (c == '&' && !substitution->is_emacs_syntax) {
      itl_char_buf_append_bytes(out, text + groups[0][0],
                                groups[0][1] - groups[0][0]);
    } else if (c == '\\' && i + 1 < substitution->new_len) {
      char next = replacement[++i];

      if (next >= '1' && next <= '9') {
        size_t group = (size_t) (next - '0');

        itl_char_buf_append_bytes(out, text + groups[group][0],
                                  groups[group][1] - groups[group][0]);
      } else if (next == '&' && substitution->is_emacs_syntax) {
        itl_char_buf_append_bytes(out, text + groups[0][0],
                                  groups[0][1] - groups[0][0]);
      } else {
        itl_char_buf_append_byte(out, (uint8_t) next);
      }
    } else {
      itl_char_buf_append_byte(out, (uint8_t) c);
    }
  }
}

/* Applies substitution to line. Without is_whole it acts on the row of the
   buffer that holds cursor, and with it on every row. Without is_global only
   the first match of each row is replaced. Returns false when nothing is
   replaced, the pattern does not compile, or the result would not fit. */
ITL_DEF bool
itl_substitution_apply(const itl_le_t         *le,
                       itl_string_t           *line,
                       size_t                  cursor,
                       const itl_substitution *substitution)
{
  char           *text;
  char           *row;
  itl_char_buf_t *out;
  size_t          begin, end, cursor_byte, match_count = 0;
  size_t          row_start, row_end;
  size_t          groups[10][2];
  bool            is_ok;
#if defined ITL_HAS_REGEX
  regex_t compiled;

  if (substitution->is_regex && regcomp(&compiled, substitution->old_text, 0)) {
    return false;
  }
#else
  int compiled = 0;
#endif

  text = (char *) itl_malloc(line->size + 1);
  out  = itl_char_buf_alloc();
  itl_string_to_cstr(line, text, line->size + 1);
  cursor_byte = itl_string_byte_offset(line, cursor);

  begin = 0;
  end   = line->size;
  if (itl_g_vi_ex_has_range) {
    begin = itl_string_byte_offset(line, itl_g_vi_ex_range_start);
    end   = itl_string_byte_offset(line, itl_g_vi_ex_range_end);
  } else if (!substitution->is_whole) {
    for (begin = cursor_byte; begin > 0 && text[begin - 1] != '\n'; --begin) {}
    for (end = cursor_byte; end < line->size && text[end] != '\n'; ++end) {}
  }

  itl_char_buf_append_bytes(out, text, begin);
  for (row_start = begin;; row_start = row_end + 1) {
    size_t row_len, position = 0;
    char   delimiter;

    for (row_end = row_start; row_end < end && text[row_end] != '\n'; ++row_end)
    {}
    row_len = row_end - row_start;
    row = text + row_start;
    delimiter = row[row_len];
    row[row_len] = '\0';

    while (position <= row_len) {
      size_t match_start, match_end;

      if (!itl_substitution_find(substitution, &compiled, row + position,
                                 row_len - position, position == 0, groups))
      {
        break;
      }
      match_start = groups[0][0];
      match_end   = groups[0][1];
      itl_char_buf_append_bytes(out, row + position, match_start);
      itl_substitution_append(out, substitution, row + position, groups);
      match_count += 1;
      position += match_end;
      if (match_end == match_start) {
        size_t next = position;
        if (position == row_len) break;
        do { ++next; } while (next < row_len && (row[next] & 0xC0) == 0x80);
        itl_char_buf_append_bytes(out, row + position, next - position);
        position = next;
      }
      if (!substitution->is_global) {
        break;
      }
    }
    if (position < row_len) {
      itl_char_buf_append_bytes(out, row + position, row_len - position);
    }
    row[row_len] = delimiter;
    if (row_end >= end) {
      break;
    }
    itl_char_buf_append_byte(out, '\n');
  }
  itl_char_buf_append_bytes(out, text + end, line->size - end);

  is_ok = match_count > 0 && out->size < le->out_size &&
          out->size <= itl_g_line_max;
  if (is_ok) {
    is_ok = itl_string_from_bytes(line, out->data, out->size);
  }

#if defined ITL_HAS_REGEX
  if (substitution->is_regex) {
    regfree(&compiled);
  }
#endif
  ITL_CHAR_BUF_FREE(out);
  ITL_FREE(text);

  return is_ok;
}

/* Applies substitution to the buffer of le as one undo step. */
ITL_DEF bool
itl_le_substitute(itl_le_t *le, const itl_substitution *substitution)
{
  itl_string_t *changed = itl_string_alloc();
  bool          is_changed;

  itl_string_copy(changed, le->line);
  is_changed =
      itl_substitution_apply(le, changed, le->cursor_position, substitution);
  if (is_changed) {
    itl_le_begin_edit(le);
    itl_string_copy(le->line, changed);
    if (le->cursor_position > le->line->length) {
      le->cursor_position = le->line->length;
    }
    itl_g_tty_should_refresh_text = true;
  }
  ITL_STRING_FREE(changed);

  return is_changed;
}

/* Formats the row of the buffer that holds the caret, or the whole buffer
   with is_whole, through the host, as one undo step. A failure shows its line
   on the hint rows under header. */
ITL_DEF void
itl_le_format(itl_le_t *le, bool is_whole, const char *header)
{
  char           *text;
  char           *range;
  const char     *formatted = NULL;
  itl_char_buf_t *out;
  itl_string_t   *changed;
  size_t          begin = 0, end, cursor_byte, formatted_length;

  if (itl_g_format_callback == NULL) {
    return;
  }
  text = (char *) itl_malloc(le->line->size + 1);
  itl_string_to_cstr(le->line, text, le->line->size + 1);
  cursor_byte = itl_string_byte_offset(le->line, le->cursor_position);
  end         = le->line->size;
  if (itl_g_vi_ex_has_range) {
    begin = itl_string_byte_offset(le->line, itl_g_vi_ex_range_start);
    end   = itl_string_byte_offset(le->line, itl_g_vi_ex_range_end);
  } else if (!is_whole) {
    for (begin = cursor_byte; begin > 0 && text[begin - 1] != '\n'; --begin) {}
    for (end = cursor_byte; end < le->line->size && text[end] != '\n'; ++end) {}
  }

  range = (char *) itl_malloc(end - begin + 1);
  memcpy(range, text + begin, end - begin);
  range[end - begin] = '\0';
  if (!itl_g_format_callback(range, &formatted) || formatted == NULL) {
    size_t used = strlen(header);

    if (formatted != NULL && used + 2 < sizeof(itl_g_editor_message)) {
      memcpy(itl_g_editor_message, header, used);
      itl_g_editor_message[used++] = '\n';
      strncpy(itl_g_editor_message + used, formatted,
              sizeof(itl_g_editor_message) - used - 1);
      itl_g_editor_message[sizeof(itl_g_editor_message) - 1] = '\0';
    }
    ITL_FREE(range);
    ITL_FREE(text);
    return;
  }

  formatted_length = strlen(formatted);
  while (formatted_length > 0 && formatted[formatted_length - 1] == '\n') {
    formatted_length -= 1;
  }
  out = itl_char_buf_alloc();
  itl_char_buf_append_bytes(out, text, begin);
  itl_char_buf_append_bytes(out, formatted, formatted_length);
  itl_char_buf_append_bytes(out, text + end, le->line->size - end);

  changed = itl_string_alloc();
  if (out->size == le->line->size && memcmp(out->data, text, out->size) == 0) {
    /* The text is already formatted. */
  } else if (out->size < le->out_size && out->size <= itl_g_line_max &&
             itl_string_from_bytes(changed, out->data, out->size))
  {
    itl_le_begin_edit(le);
    itl_string_copy(le->line, changed);
    if (le->cursor_position > le->line->length) {
      le->cursor_position = le->line->length;
    }
    itl_g_tty_should_refresh_text = true;
  } else {
    strcpy(itl_g_editor_message,
           "the formatted text is too long or not valid UTF-8");
  }
  ITL_STRING_FREE(changed);
  ITL_CHAR_BUF_FREE(out);
  ITL_FREE(range);
  ITL_FREE(text);
}

/* Parses a colon substitution into substitution: [%]s/old/new/[g], where the
   delimiter is any punctuation byte after 's', and [%]& or [%]&&, which repeat
   the last substitution without or with its g flag. A bare s repeats it as &
   does. Returns -1 when command is not a substitution, 0 when it is malformed
   or has nothing to repeat, and 1 when substitution holds it. */
ITL_DEF int
itl_vi_ex_parse_substitute(const char *command, itl_substitution *substitution)
{
  bool        is_whole = false;
  char        delimiter;
  const char *at = command;

  if (*at == '%') {
    is_whole = true;
    at += 1;
  }
  if (*at == '&' || strcmp(at, "s") == 0) {
    bool is_flag_kept = at[0] == '&' && at[1] == '&';

    if (strcmp(at, "&") != 0 && strcmp(at, "&&") != 0 && strcmp(at, "s") != 0) {
      return 0;
    }
    if (!itl_g_vi_has_last_substitution) {
      return 0;
    }
    *substitution          = itl_g_vi_last_substitution;
    substitution->is_whole = is_whole;
    if (!is_flag_kept) {
      substitution->is_global = false;
    }
    return 1;
  }
  if (*at != 's') {
    return -1;
  }
  at += 1;
  delimiter = *at;
  if (delimiter == '\0' || isalnum((uint8_t) delimiter) ||
      isspace((uint8_t) delimiter) || delimiter == '\\')
  {
    return 0;
  }
  memset(substitution, 0, sizeof(*substitution));
  at = itl_vi_ex_substitute_field(at + 1, delimiter, substitution->old_text,
                                  sizeof(substitution->old_text),
                                  &substitution->old_len);
  if (at == NULL || *at != delimiter || substitution->old_len == 0) {
    return 0;
  }
  at = itl_vi_ex_substitute_field(at + 1, delimiter, substitution->new_text,
                                  sizeof(substitution->new_text),
                                  &substitution->new_len);
  if (at == NULL) {
    return 0;
  }
  if (*at == delimiter) {
    at += 1;
  }
  if (*at == 'g') {
    substitution->is_global = true;
    at += 1;
  }
  if (*at != '\0') {
    return 0;
  }
#if defined ITL_HAS_REGEX
  substitution->is_regex = true;
#endif
  substitution->is_whole         = is_whole;
  itl_g_vi_last_substitution     = *substitution;
  itl_g_vi_has_last_substitution = true;

  return 1;
}

/* Applies the colon substitution command to line. Returns -1 when command is
   not a substitution, 0 when nothing is replaced, and 1 when line changed. */
ITL_DEF int
itl_vi_ex_substitute(const itl_le_t *le,
                     itl_string_t   *line,
                     size_t          cursor,
                     const char     *command)
{
  itl_substitution substitution;
  int              parsed = itl_vi_ex_parse_substitute(command, &substitution);

  if (parsed <= 0) {
    return parsed;
  }

  return itl_substitution_apply(le, line, cursor, &substitution) ? 1 : 0;
}

/* Completes text to the longest prefix that every M-x command starting with
   it shares. Returns the length of text. */
ITL_DEF size_t
itl_emacs_complete(char *text, size_t text_size)
{
  size_t      text_length   = strlen(text);
  size_t      common_length = 0;
  const char *first         = NULL;
  size_t      i, j;

  for (i = 0; i < ITL_COUNTOF(itl_emacs_commands); ++i) {
    const char *name = itl_emacs_commands[i].name;

    if (strncmp(name, text, text_length) != 0) continue;
    if (first == NULL) {
      first         = name;
      common_length = strlen(name);
      continue;
    }
    for (j = text_length; j < common_length && name[j] == first[j]; ++j) {}
    common_length = j;
  }
  if (first != NULL && common_length < text_size) {
    memcpy(text, first, common_length);
    text[common_length] = '\0';
    text_length         = common_length;
  }

  return text_length;
}

/* The variables below hold the position an open find searches from, the
   match it shows, its direction, and its hint. The last accepted text stays
   for the next find and for vi n and N. */
ITL_DEF ITL_THREAD_LOCAL bool        itl_g_find_is_backward = false;
ITL_DEF ITL_THREAD_LOCAL bool        itl_g_find_has_match   = false;
ITL_DEF ITL_THREAD_LOCAL size_t      itl_g_find_origin      = 0;
ITL_DEF ITL_THREAD_LOCAL size_t      itl_g_find_match_start = 0;
ITL_DEF ITL_THREAD_LOCAL size_t      itl_g_find_match_end   = 0;
ITL_DEF ITL_THREAD_LOCAL const char *itl_g_find_hint        = "";
ITL_DEF ITL_THREAD_LOCAL char        itl_g_find_text[64]    = {0};

#define ITL_FIND_SGR "\x1b[7m"
#define ITL_FIND_NO_MATCH_HINT                                                 \
  "find\nno match, backspace to change the text, escape to go back"

/* Whether query starts at index at of line, ignoring the case of ASCII
   letters with is_case_folded. Sets out_end past the match. */
ITL_DEF bool
itl_find_matches_at(const itl_string_t *line,
                    size_t              at,
                    const char         *query,
                    bool                is_case_folded,
                    size_t             *out_end)
{
  size_t query_size = strlen(query);
  size_t offset     = 0;

  while (offset < query_size) {
    itl_utf8_t ch;
    size_t     k;

    if (at >= line->length) {
      return false;
    }
    ch = line->chars[at];
    if (offset + ch.size > query_size) {
      return false;
    }
    for (k = 0; k < ch.size; ++k) {
      int line_byte  = ch.bytes[k];
      int query_byte = (unsigned char) query[offset + k];

      if (is_case_folded && ch.size == 1) {
        line_byte  = tolower(line_byte);
        query_byte = tolower(query_byte);
      }
      if (line_byte != query_byte) {
        return false;
      }
    }

    offset += ch.size;
    at += 1;
  }

  *out_end = at;

  return true;
}

/* Whether a find for query ignores case, which holds when query has no
   capital letter. */
ITL_DEF bool
itl_find_is_case_folded(const char *query)
{
  size_t i;

  for (i = 0; query[i] != '\0'; ++i) {
    if (isupper((unsigned char) query[i])) {
      return false;
    }
  }

  return true;
}

/* Finds query in line from index from, forward or backward, and wraps around
   at either end. A query without a capital letter ignores case.
   Sets the match and returns whether there is one. */
ITL_DEF bool
itl_find_search(const itl_string_t *line,
                const char         *query,
                size_t              from,
                bool                is_backward)
{
  bool   is_case_folded = itl_find_is_case_folded(query);
  size_t i, at, end;

  itl_g_find_has_match = false;
  if (query[0] == '\0' || line->length == 0) {
    return false;
  }

  if (from >= line->length) {
    from = is_backward ? line->length - 1 : 0;
  }

  for (i = 0; i < line->length; ++i) {
    at = is_backward ? (from + line->length - i) % line->length
                     : (from + i) % line->length;
    if (itl_find_matches_at(line, at, query, is_case_folded, &end)) {
      itl_g_find_match_start = at;
      itl_g_find_match_end   = end;
      itl_g_find_has_match   = true;
      return true;
    }
  }

  return false;
}

/* The find hint with the position of the shown match among all matches. */
ITL_DEF ITL_THREAD_LOCAL char itl_g_find_count_hint[256] = {0};

/* Finds text again after a change to it, from the match it showed or from
   where the find began. The hint says when nothing matches, and otherwise
   which match of how many is shown, counting a match at every position the
   way the find steps. */
ITL_DEF void
itl_find_refresh(const itl_string_t *line, const char *text)
{
  const char     *body;
  itl_char_buf_t *hint;
  bool            is_case_folded = itl_find_is_case_folded(text);
  size_t          match_count = 0, match_index = 0, at, end, hint_size;

  (void) itl_find_search(line, text,
                         itl_g_find_has_match ? itl_g_find_match_start
                                              : itl_g_find_origin,
                         itl_g_find_is_backward);
  if (!itl_g_find_has_match) {
    itl_g_minibuffer_hint =
        text[0] != '\0' ? ITL_FIND_NO_MATCH_HINT : itl_g_find_hint;
    return;
  }

  for (at = 0; at < line->length; ++at) {
    if (itl_find_matches_at(line, at, text, is_case_folded, &end)) {
      match_count += 1;
      if (at == itl_g_find_match_start) {
        match_index = match_count;
      }
    }
  }

  body = strchr(itl_g_find_hint, '\n');
  if (body == NULL) {
    itl_g_minibuffer_hint = itl_g_find_hint;
    return;
  }

  hint = itl_char_buf_alloc();
  itl_char_buf_append_bytes(hint, itl_g_find_hint,
                            (size_t) (body - itl_g_find_hint));
  itl_char_buf_append_cstr(hint, "\nmatch ");
  itl_char_buf_append_size_t(hint, match_index);
  itl_char_buf_append_cstr(hint, " of ");
  itl_char_buf_append_size_t(hint, match_count);
  itl_char_buf_append_cstr(hint, ", ");
  itl_char_buf_append_cstr(hint, body + 1);
  hint_size = ITL_MIN(hint->size, sizeof(itl_g_find_count_hint) - 1);
  memcpy(itl_g_find_count_hint, hint->data, hint_size);
  itl_g_find_count_hint[hint_size] = '\0';
  ITL_CHAR_BUF_FREE(hint);
  itl_g_minibuffer_hint = itl_g_find_count_hint;
}

/* Steps to the next match, or the one before with is_backward. Empty text
   takes the text of the last find first. */
ITL_DEF void
itl_find_step(const itl_string_t *line,
              char               *text,
              size_t             *text_length,
              size_t              text_size,
              bool                is_backward)
{
  size_t from = itl_g_find_origin;

  if (*text_length == 0 && strlen(itl_g_find_text) < text_size) {
    strcpy(text, itl_g_find_text);
    *text_length = strlen(text);
  }
  if (itl_g_find_has_match && line->length > 0) {
    from = is_backward
               ? (itl_g_find_match_start + line->length - 1) % line->length
               : itl_g_find_match_start + 1;
  }
  itl_g_find_has_match   = false;
  itl_g_find_is_backward = is_backward;
  itl_g_find_origin      = from;
  itl_find_refresh(line, text);
}

ITL_DEF size_t
itl_picker_insertion_position(const itl_le_t *le)
{
  size_t position = le->cursor_position;

  /* Vi's command caret rests on the last character, not after it. */
  if (itl_g_edit_mode == TL_EDIT_MODE_VI_COMMAND &&
      position < le->line->length &&
      !ITL_LE_IS_NEWLINE(le->line->chars[position]) &&
      (position + 1 == le->line->length ||
       ITL_LE_IS_NEWLINE(le->line->chars[position + 1])))
  {
    ++position;
  }
  return position;
}

ITL_DEF bool
itl_picker_needs_separator(itl_utf8_t ch)
{
  return ch.size != 1 || strchr(" \t\n;|&<>()", ch.bytes[0]) == NULL;
}

ITL_DEF bool
itl_picker_insert_at(itl_le_t *le, const char *path, size_t start, size_t end);

/* Prepare the live query without changing the buffer or the search text.
   Return whether the query as drawn on the input line changed. */
ITL_DEF bool
itl_picker_preview(itl_le_t            *le,
                   const itl_string_t  *original,
                   itl_string_t        *display,
                   itl_string_t        *query,
                   itl_char_buf_t      *scratch,
                   size_t               position,
                   size_t               end,
                   const char          *text,
                   size_t               text_length,
                   size_t               caret,
                   size_t               root_length,
                   const tl_completion *paths,
                   bool                 has_display)
{
  size_t cols = itl_g_tty_prev_cols, rows = itl_g_tty_prev_rows;
  size_t row = 0, column, indent, room, fit, drawn;
  size_t previous_cursor = le->cursor_position;
  size_t previous_color_start = itl_g_picker_color_start;
  size_t previous_query_start = itl_g_picker_query_start;
  bool   gap = !itl_g_full_screen && position > 0 && text_length != 0 &&
               itl_picker_needs_separator(original->chars[position - 1]);

  if (itl_g_tty_changed_size) (void) itl_tty_get_size(&rows, &cols);
  cols   = ITL_MAX(cols, 1);
  column = itl_le_prompt_indent(le, cols);
  indent = ITL_LE_INDENT(le, cols);
  itl_wrap_walk_range(original, 0, position, cols, indent, &row, &column);
  room = cols > column + 1 ? cols - column - 1 : 0;
  room = ITL_MIN(room, itl_g_line_max - (original->length - (end - position)));
  if (room < 2) gap = false;
  room -= gap;
  fit = itl_menu_cell_text_width(text, text_length, room);

  ITL_CHAR_BUF_CLEAR(scratch);
  if (gap) itl_char_buf_append_byte(scratch, ' ');
  drawn = itl_char_buf_append_visible(scratch, text, text_length, fit, false);
  if (fit < room) itl_char_buf_append_cstr(scratch, ITL_MENU_CUT_MARK);
  bool changed = !has_display ||
                 !itl_string_equal_bytes(query, scratch->data, scratch->size);
  if (changed) {
    itl_string_clear(query);
    if (scratch->size != 0)
      (void) itl_string_from_bytes(query, scratch->data, scratch->size);
    itl_string_copy(display, original);
    if (query->length != 0 || end != position)
      itl_undo_splice(display, position, end - position, query);
  }
  le->line = display;
  le->cursor_position =
      position + ITL_MIN(query->length, gap + tl_utf8_strnlen(text, caret));
  itl_g_picker_query_start = position + gap;
  itl_g_picker_color_end   = position + query->length;
  itl_g_picker_color_start =
      position +
      ITL_MIN(query->length, gap + tl_utf8_strnlen(text, root_length));

  if (fit == room && drawn == itl_visible_width(text, text_length)) {
    tl_completion typed = *paths;
    typed.token_start   = itl_g_picker_query_start;
    itl_menu_ghost_preview(le, &typed, itl_g_minibuffer_path_selected);
  } else {
    itl_ghost_clear();
  }
  return changed || previous_cursor != le->cursor_position ||
         previous_color_start != itl_g_picker_color_start ||
         previous_query_start != itl_g_picker_query_start;
}

/* Discovery changes the rows below the input, not the input itself. Leave
   the shell prompts in place, even when a growing list scrolls the terminal. */
ITL_DEF void
itl_picker_refresh_rows(void)
{
  size_t old_row = itl_g_picker_footer_row, old_col = itl_g_picker_footer_column;
  size_t block_rows = itl_g_le_prev_total_rows;
  size_t budget = itl_hint_row_budget(itl_g_tty_prev_rows, block_rows);
  size_t last_row = itl_full_screen_title_rows() + block_rows;
  size_t below_caret = block_rows - itl_g_le_prev_cursor_row;
  itl_char_buf_t *b = &itl_g_char_buffer;

  itl_hint_layout(ITL_MAX(itl_g_tty_prev_cols, 1), budget);
  bool rows_changed = !itl_hint_is_unchanged();
  if (!rows_changed && old_row == itl_g_picker_footer_row &&
      old_col == itl_g_picker_footer_column) return;

  if (rows_changed) {
    ITL_TTY_HIDE_CURSOR(b);
    if (itl_g_full_screen) {
      itl_picker_move_to_cell(b, last_row, 1);
    } else if (below_caret != 0) {
      ITL_TTY_MOVE_DOWN(b, below_caret);
    }
    itl_le_tty_draw_hint(b, budget);
    if (!itl_g_full_screen && below_caret != 0) ITL_TTY_MOVE_UP(b, below_caret);
  }
  if (itl_g_full_screen) {
    size_t row = itl_full_screen_title_rows() + itl_g_le_prev_cursor_row;
    size_t col = itl_g_le_prev_cursor_col;
    if (itl_g_picker_footer_row != 0) {
      row = last_row + itl_g_picker_footer_row;
      col = itl_g_picker_footer_column;
    }
    itl_picker_move_to_cell(b, row, col + 1);
  } else {
    ITL_TTY_MOVE_TO_COLUMN(b, itl_g_le_prev_cursor_col + 1);
  }
  if (rows_changed) ITL_TTY_SHOW_CURSOR(b);
  ITL_CHAR_BUF_DUMP(b);
  ITL_CHAR_BUF_CLEAR(b);
  itl_g_row_cache_flush_count = itl_g_flush_count;
}

ITL_DEF size_t
previous_codepoint_position(const char *text, size_t position)
{
  do {
    --position;
  } while (position > 0 && ((uint8_t) text[position] & 0xC0) == 0x80);
  return position;
}

ITL_DEF bool
insert_minibuffer_byte(char   *text,
                       size_t  text_size,
                       size_t *text_length,
                       size_t *caret,
                       size_t *root_length,
                       uint8_t byte,
                       bool    is_path)
{
  const itl_utf8_t character = itl_utf8_parse(byte);

  if (character.size == 0 || character.size >= text_size - *text_length) {
    return false;
  }

  memmove(text + *caret + character.size, text + *caret,
          *text_length - *caret + 1);
  memcpy(text + *caret, character.bytes, character.size);
  if (is_path && *caret < *root_length) *root_length += character.size;
  *caret += character.size;
  if (caret != text_length) *text_length += character.size;
  return true;
}

/* Keep a rooted prefix that ends at the last separator before an erased span. */
ITL_DEF void
itl_minibuffer_shrink_root(const char *text,
                           size_t     *root_length,
                           size_t      start,
                           size_t      end)
{
  if (start >= *root_length) return;

  *root_length -= ITL_MIN(*root_length, end) - start;
  while (*root_length > 0 &&
         !itl_byte_is_path_separator((uint8_t) text[*root_length - 1]))
  {
    --*root_length;
  }
}

ITL_DEF bool
erase_minibuffer_codepoint(char   *text,
                           size_t *text_length,
                           size_t *caret,
                           size_t *root_length,
                           bool    is_path)
{
  size_t end = *caret;

  if (end == 0) return false;

  size_t start = previous_codepoint_position(text, end);

  memmove(text + start, text + end, *text_length - end + 1);
  *text_length -= end - start;
  if (is_path) itl_minibuffer_shrink_root(text, root_length, start, end);

  *caret = start;
  return true;
}

/* Takes a line of text into text on a row under the buffer, after label, as
   the colon command line and the M-x minibuffer do. The buffer and the caret
   stay as they were. With kind ITL_PREFIX_EMACS_X, TAB completes a command.
   Returns true when Enter accepts the text, and false when Escape, Ctrl-C,
   Ctrl-D, or Backspace on empty text closes the minibuffer. */
ITL_DEF bool
itl_minibuffer_read(itl_le_t       *le,
                    const char     *label,
                    itl_prefix_kind kind,
                    char           *text,
                    size_t          text_size,
                    bool           *was_escaped)
{
  itl_string_t   *original = itl_string_alloc();
  itl_string_t   *display  = itl_string_alloc();
  itl_char_buf_t *status   = itl_char_buf_alloc();
  itl_string_t   *preview  = itl_string_alloc();

  const char   *saved_prompt       = le->prompt;
  size_t        saved_prompt_size  = le->prompt_size;
  size_t        saved_prompt_width = le->prompt_width;
  size_t        saved_prompt_rows  = le->prompt_rows;
  itl_string_t *saved_line         = le->line;
  size_t        saved_cursor       = le->cursor_position;

  size_t        text_length         = 0;
  size_t        query_caret         = 0;
  size_t        label_length        = strlen(label);
  bool          is_accepted         = false;
  bool          is_done             = false;
  bool          is_in_rows          = itl_g_full_screen;
  bool          has_overflowed      = false;
  tl_completion paths               = ITL_ZERO_INIT;
  bool          should_gather_paths = itl_g_minibuffer_completes_paths;
  bool is_shell_picker = should_gather_paths && itl_g_file_picker_quote != NULL;
  bool can_insert_path = true;
  bool is_streamed_picker =
      should_gather_paths && itl_g_file_picker_gather != NULL;
  bool is_file_browser =
      should_gather_paths && (is_in_rows || is_streamed_picker);
  size_t picker_position =
      should_gather_paths ? itl_picker_insertion_position(le) : 0;
  size_t   picker_end                = picker_position;
  size_t   root_length               = 0;
  uint64_t saved_menu_due            = itl_g_menu_due_ms;
  bool     has_selected_path         = false;
  bool     has_completed_path_prefix = false;
  bool     has_picker_frame          = false;
  size_t   picker_flush_count        = 0;
  itl_char_buf_t shown_ghost         = ITL_ZERO_INIT;
  uint8_t  byte;
#if defined ITL_POSIX
  size_t mouse_armed = SIZE_MAX;
  if (is_shell_picker) itl_set_mouse_context(ITL_MOUSE_CONTEXT_MENU);
#endif

  text[0] = '\0';
  if (is_file_browser && text_size >= sizeof("./")) {
    memcpy(text, "./", sizeof("./"));
    text_length = sizeof("./") - 1;
    query_caret = text_length;
    root_length = text_length;
  }
  if (is_shell_picker && itl_g_file_picker_seed != NULL) {
    char  storage[ITL_STRING_MAX_LEN];
    char *line = itl_string_acquire_cstr(le->line, storage, sizeof(storage));
    can_insert_path =
        line != NULL &&
        itl_g_file_picker_seed(line, picker_position, text, text_size,
                               &root_length, &picker_position, &picker_end);
    if (line != NULL) {
      text_length = query_caret = strlen(text);
    }
    itl_string_release_cstr(line, storage);
  }
  bool has_footer_query = should_gather_paths && is_in_rows && !is_shell_picker;
  if (has_footer_query) {
    itl_g_picker_footer_query = preview;
  } else {
    itl_string_copy(original, le->line);
  }
  itl_g_prefix_kind     = kind;
  itl_g_minibuffer_text = text;
  if (should_gather_paths) itl_g_picker_window_start = 0;
  if (is_in_rows && !should_gather_paths) {
    itl_g_minibuffer_label = label;
  }

  while (!is_done) {
    int key, key_kind;
    if (should_gather_paths) {
      size_t   selected = itl_g_minibuffer_path_selected;
      uint32_t held_id  = has_selected_path && paths.path_row_id != NULL
                              ? paths.path_row_id(selected)
                              : 0;
      memset(&paths, 0, sizeof(paths));
      if (is_streamed_picker) {
        itl_g_file_picker_gather(text, root_length, &paths);
      } else if (itl_g_path_complete_callback != NULL) {
        itl_g_path_complete_callback(text, &paths);
      }
      itl_g_minibuffer_paths = &paths;
      itl_g_minibuffer_path_selected =
          held_id != 0 && paths.path_row_of != NULL
              ? paths.path_row_of(held_id, selected)
              : 0;
#if defined ITL_POSIX
      /* Discovery can replace the path at an armed index between taps. */
      if (mouse_armed != SIZE_MAX &&
          (held_id == 0 || mouse_armed != itl_g_minibuffer_path_selected ||
           mouse_armed >= paths.count || paths.path_row_id == NULL ||
           paths.path_row_id(mouse_armed) != held_id))
        mouse_armed = SIZE_MAX;
#endif
      should_gather_paths = false;
    }

    if (itl_g_minibuffer_completes_paths) {
      bool input_changed = itl_picker_preview(
          le, has_footer_query ? original : saved_line, display, preview, status,
          has_footer_query ? 0 : picker_position, has_footer_query ? 0 : picker_end,
          text, text_length, query_caret, root_length, &paths, has_picker_frame);
      if (has_footer_query) {
        itl_g_picker_footer_caret = le->cursor_position;
        le->line = saved_line;
        le->cursor_position = saved_cursor;
      }
      bool reuse_input = has_picker_frame && !itl_g_tty_first_render &&
                         !itl_g_tty_changed_size &&
                         picker_flush_count == itl_g_flush_count &&
                         itl_g_row_cache_flush_count == itl_g_flush_count;
      if (reuse_input && !has_footer_query) {
        bool show_ghost = le->cursor_position == le->line->length &&
                          itl_g_le_prev_cursor_col + itl_g_ghost_width <
                              itl_g_tty_prev_cols;
        size_t ghost_len = show_ghost ? itl_g_ghost_len : 0;
        reuse_input = !input_changed && ghost_len == shown_ghost.size &&
                      (ghost_len == 0 ||
                       memcmp(shown_ghost.data, itl_g_ghost, ghost_len) == 0);
      }
      if (reuse_input) {
        itl_picker_refresh_rows();
      } else {
        itl_g_tty_should_refresh_text = true;
        has_picker_frame = itl_le_tty_refresh(le);
        ITL_CHAR_BUF_CLEAR(&shown_ghost);
        if (!has_footer_query && itl_g_le_prev_ghost_len != 0) {
          itl_char_buf_append_bytes(&shown_ghost, itl_g_ghost,
                                    itl_g_le_prev_ghost_len);
        }
      }
#if defined ITL_POSIX
      if (is_shell_picker && itl_g_menu_mouse_is_active) {
        size_t below = itl_g_le_prev_total_rows - itl_g_le_prev_cursor_row;
        size_t count = has_picker_frame ? itl_g_picker_candidate_rows : 0;
        size_t width =
            count ? itl_g_hint_layout_cols - itl_g_picker_anchor - 1 : 0;
        itl_mouse_frame((ptrdiff_t) (below + 1 + itl_g_picker_header_rows),
                        itl_g_picker_window_start, count, itl_g_picker_anchor,
                        width, below + itl_g_hint_shown_rows);
      }
#endif
      picker_flush_count = itl_g_flush_count;
      if (is_streamed_picker) {
        itl_g_menu_due_ms = paths.has_more_paths ? itl_monotonic_ms() + 1 : 0;
        itl_wait_outcome wait = itl_le_wait_for_input(le, true);
        if (wait == ITL_WAIT_FAILED) break;
        if (wait != ITL_WAIT_KEY) {
          should_gather_paths = wait == ITL_WAIT_IDLE;
          continue;
        }
      }
      if (!ITL_READ_BYTE(&byte)) break;
    } else if (is_in_rows) {
      /* Other full-screen commands keep their input in the footer. */
      itl_char_buf_t *b = &itl_g_char_buffer;

      if (itl_g_is_finding) {
        itl_g_search_span_count = 0;
        if (itl_g_find_has_match) {
          itl_search_push_span(itl_g_find_match_start, itl_g_find_match_end,
                               ITL_FIND_SGR);
        }
        le->cursor_position =
            itl_g_find_has_match ? itl_g_find_match_start : saved_cursor;
        itl_g_search_spans_active = itl_g_find_has_match;
      } else {
        /* The caret leaves the buffer for the command line, so a reversed
           cell keeps its place in view. */
        itl_g_search_span_count = 0;
        itl_search_push_span(le->cursor_position, le->cursor_position + 1,
                             ITL_VI_SGR_SELECT);
        itl_g_search_spans_active = itl_g_search_span_count > 0;
      }
      itl_frame_batch_begin();
      itl_g_tty_should_refresh_text = true;
      itl_le_tty_refresh(le);
      itl_char_buf_append_cstr(b, "\x1b"
                                  "7\x1b[");
      itl_char_buf_append_size_t(b, 1 + itl_full_screen_title_rows() +
                                        itl_le_view_rows(itl_g_tty_prev_rows));
      itl_char_buf_append_byte(b, ';');
      itl_char_buf_append_size_t(b, 1 + itl_g_hint_indent_width +
                                        itl_visible_width(label, label_length) +
                                        itl_visible_width(text, text_length));
      itl_char_buf_append_byte(b, 'H');
      ITL_CHAR_BUF_DUMP(b);
      ITL_CHAR_BUF_CLEAR(b);
      itl_frame_batch_end();

      bool is_read = ITL_READ_BYTE(&byte);

      itl_char_buf_append_cstr(b, "\x1b"
                                  "8");
      ITL_CHAR_BUF_DUMP(b);
      ITL_CHAR_BUF_CLEAR(b);
      if (!is_read) {
        break;
      }
    } else {
      ITL_CHAR_BUF_CLEAR(status);
      {
        size_t shown_label_length =
            ITL_MIN(label_length, ITL_STRING_MAX_LEN / 2);
        size_t shown_text_length =
            ITL_MIN(text_length, ITL_STRING_MAX_LEN - shown_label_length - 1);
        size_t text_start = text_length - shown_text_length;
        size_t budget;
        size_t row_start;
        size_t text_start_position;

        while (text_start < text_length &&
               ((unsigned char) text[text_start] & 0xC0) == 0x80)
        {
          ++text_start;
        }
        shown_text_length = text_length - text_start;
        while (shown_label_length > 0 &&
               ((unsigned char) label[shown_label_length] & 0xC0) == 0x80)
        {
          --shown_label_length;
        }
        budget =
            ITL_STRING_MAX_LEN - shown_label_length - shown_text_length - 1;
        itl_string_copy(preview, original);
        if (preview->length > budget) {
          preview->length = budget;
          itl_string_recalc_size(preview);
        }
        itl_char_buf_append_string(status, preview);
        itl_char_buf_append_byte(status, '\n');
        row_start = preview->length + 1;
        itl_char_buf_append_bytes(status, label, shown_label_length);
        text_start_position =
            row_start + tl_utf8_strnlen(label, shown_label_length);
        itl_char_buf_append_bytes(status, text + text_start, shown_text_length);
        itl_string_from_bytes(display, status->data, status->size);
        le->line                   = display;
        le->cursor_position        = display->length;
        itl_g_minibuffer_row_start = row_start;
        itl_g_search_span_count    = 0;
        tl_highlight_span input =
            itl_minibuffer_input_span(text_start_position, display->length);
        itl_search_push_span(input.start, input.end, input.sgr);
      }
      if (itl_g_is_finding && itl_g_find_has_match &&
          itl_g_find_match_end <= preview->length)
      {
        itl_search_push_span(itl_g_find_match_start, itl_g_find_match_end,
                             ITL_FIND_SGR);
      }
      itl_g_search_spans_active     = true;
      itl_g_tty_should_refresh_text = true;
      itl_le_tty_refresh(le);

      if (!ITL_READ_BYTE(&byte)) {
        break;
      }
    }

    if (was_escaped != NULL && byte == 27 &&
#if defined ITL_POSIX
        itl_g_key_queue_index == itl_g_key_queue_length
#else
        !itl_input_is_pending()
#endif
    ) {
      *was_escaped = true;
      break;
    }
    key      = itl_esc_parse(byte);
#if defined ITL_POSIX
    if (is_shell_picker && key == TL_KEY_MOUSE) {
      size_t previous = itl_g_minibuffer_path_selected;
      key = itl_mouse_menu_key(paths.count, &itl_g_minibuffer_path_selected,
                               &mouse_armed);
      if (previous != itl_g_minibuffer_path_selected || mouse_armed != SIZE_MAX)
        has_selected_path = true;
      if (key == TL_KEY_MOUSE) continue;
    } else {
      mouse_armed = SIZE_MAX;
    }
#endif
    key_kind = key & TL_MASK_KEY;
    if (itl_g_minibuffer_completes_paths) {
      if (key_kind == TL_KEY_KILL_LINE_BEFORE && query_caret <= root_length) {
        continue;
      }
      if (key == TL_KEY_HOME || key == TL_KEY_END) {
        query_caret = key == TL_KEY_HOME ? root_length : text_length;
        continue;
      }
      if (key == TL_KEY_LEFT) {
        if (query_caret > 0)
          query_caret = previous_codepoint_position(text, query_caret);
        continue;
      }
      if (key == (TL_KEY_LEFT | TL_MOD_CTRL)) {
        query_caret = itl_path_component_start(text, query_caret);
        continue;
      }
      if (key == (TL_KEY_RIGHT | TL_MOD_CTRL)) {
        while (query_caret < text_length &&
               itl_byte_is_path_separator((uint8_t) text[query_caret]))
          ++query_caret;
        while (query_caret < text_length &&
               !itl_byte_is_path_separator((uint8_t) text[query_caret]))
          ++query_caret;
        continue;
      }
    }
    if (is_file_browser && (key == TL_KEY_ENTER || key == TL_KEY_TAB)) {
      if (paths.count == 0) {
        itl_le_flash(le);
        continue;
      }
      if (is_shell_picker) {
        if (!can_insert_path) {
          itl_le_flash(le);
          continue;
        }
        const char *path =
            itl_picker_row_name(&paths, itl_g_minibuffer_path_selected);
        le->line            = saved_line;
        le->cursor_position = saved_cursor;
        if (path[0] != '\0' &&
            itl_picker_insert_at(le, path, picker_position, picker_end))
        {
          saved_cursor = le->cursor_position;
          break;
        }
        continue;
      }
      key_kind = TL_KEY_ENTER;
    }

    if (itl_g_minibuffer_completes_paths &&
        (key_kind == TL_KEY_KILL_LINE_BEFORE || key_kind == TL_KEY_BACKSPACE ||
         key == TL_KEY_CHAR))
    {
      should_gather_paths       = true;
      has_selected_path         = false;
      has_completed_path_prefix = false;
    }

    switch (key_kind) {
    case TL_KEY_RIGHT:
      if (!is_file_browser || key != TL_KEY_RIGHT) break;
      /* Right enters directories; Enter accepts the selected path. */
      /* fall through */
    case TL_KEY_ENTER:
      if (has_overflowed) {
        itl_le_flash(le);
        break;
      }
      if (paths.count > 0 && (key_kind == TL_KEY_RIGHT || has_selected_path ||
                              ((is_file_browser || text_length > 0) &&
                               !has_completed_path_prefix)))
      {
        const char *path =
            itl_picker_row_name(&paths, itl_g_minibuffer_path_selected);
        size_t size = strlen(path);
        bool   is_directory =
            size > 0 && itl_byte_is_path_separator((uint8_t) path[size - 1]);

        if (key_kind == TL_KEY_RIGHT && !is_directory) break;

        if (size >= text_size) {
          itl_le_flash(le);
          break;
        }
        memcpy(text, path, size + 1);
        text_length = size;
        query_caret = text_length;
        if (is_directory && (key_kind == TL_KEY_RIGHT || !is_file_browser)) {
          root_length               = size;
          has_selected_path         = false;
          has_completed_path_prefix = false;
          should_gather_paths       = true;
          break;
        }
      }
      if (key_kind == TL_KEY_RIGHT) break;
      if (paths.has_more_paths && paths.count == 0) {
        itl_le_flash(le);
        break;
      }
      if (is_file_browser && text_length == 0) {
        itl_le_flash(le);
        break;
      }
      is_accepted = true;
      is_done     = true;
      break;

    case TL_KEY_UP:
    case TL_KEY_DOWN:
      if (paths.count > 0) {
        size_t index = itl_g_minibuffer_path_selected;
        itl_g_minibuffer_path_selected =
            key_kind == TL_KEY_UP ? (index == 0 ? paths.count - 1 : index - 1)
            : index + 1 == paths.count ? 0
                                       : index + 1;
        has_selected_path = true;
      }
      break;

    case TL_KEY_TAB:
      if (itl_g_minibuffer_completes_paths) {
        const char *replacement = NULL;

        if (paths.count > 0) {
          const char *prefix = paths.longest_common_prefix;

          if (paths.count > 1 && (key & TL_MOD_SHIFT) == 0 &&
              !has_selected_path && prefix != NULL &&
              strlen(prefix) > text_length &&
              memcmp(prefix, text, text_length) == 0)
          {
            replacement               = prefix;
            has_completed_path_prefix = true;
          } else if (paths.count == 1 && !paths.has_more_paths) {
            replacement = itl_picker_row_name(&paths, 0);
          } else {
            size_t index = itl_g_minibuffer_path_selected;

            if ((key & TL_MOD_SHIFT) != 0) {
              index = index == 0 ? paths.count - 1 : index - 1;
            } else if (has_selected_path) {
              index = index + 1 == paths.count ? 0 : index + 1;
            }
            itl_g_minibuffer_path_selected = index;
            has_selected_path              = true;
          }
        }
        if (replacement != NULL) {
          size_t length = strlen(replacement);

          if (length < text_size) {
            memcpy(text, replacement, length + 1);
            text_length = length;
            query_caret = text_length;
            if (is_streamed_picker && length > 0 &&
                itl_byte_is_path_separator((uint8_t) text[length - 1]))
              root_length = length;
            if (!has_completed_path_prefix) has_selected_path = false;
            has_overflowed      = false;
            should_gather_paths = !has_completed_path_prefix;
          } else {
            itl_le_flash(le);
          }
        } else if (paths.count == 0) {
          itl_le_flash(le);
        }
      } else if (kind == ITL_PREFIX_EMACS_X) {
        text_length = itl_emacs_complete(text, text_size);
      } else if (kind == ITL_PREFIX_VI_EX) {
        text_length = itl_vi_ex_complete_option(text, text_size);
      } else if (itl_g_minibuffer_completes_options &&
                 itl_g_option_callback != NULL)
      {
        const char *completed =
            itl_g_option_callback(TL_OPTION_COMPLETE, text, NULL);

        if (completed != NULL && strlen(completed) < text_size) {
          strcpy(text, completed);
          text_length = strlen(text);
        }
      }
      break;

    case TL_KEY_KILL_LINE:
      if (itl_g_minibuffer_completes_paths) {
        if (query_caret != text_length) {
          has_selected_path = false;
          has_completed_path_prefix = false;
        }
        text[query_caret] = '\0';
        text_length       = query_caret;
        if (query_caret < root_length) root_length = query_caret;
        has_overflowed      = false;
        should_gather_paths = true;
        break;
      }
      text_length    = 0;
      text[0]        = '\0';
      root_length    = 0;
      query_caret    = 0;
      has_overflowed = false;
      if (itl_g_is_finding) itl_find_refresh(original, text);
      break;

    case TL_KEY_KILL_LINE_BEFORE:
      if (itl_g_minibuffer_completes_paths) {
        memmove(text + root_length, text + query_caret,
                text_length - query_caret + 1);
        text_length -= query_caret - root_length;
        query_caret         = root_length;
        has_overflowed      = false;
        should_gather_paths = true;
        break;
      }
      text_length    = 0;
      text[0]        = '\0';
      root_length    = 0;
      query_caret    = 0;
      has_overflowed = false;
      if (itl_g_is_finding) itl_find_refresh(original, text);
      break;

    case TL_KEY_DELETE:
      if (itl_g_minibuffer_completes_paths && query_caret < text_length) {
        size_t end = query_caret + 1;

        while (end < text_length && ((uint8_t) text[end] & 0xC0) == 0x80)
          ++end;
        memmove(text + query_caret, text + end, text_length - end + 1);
        text_length -= end - query_caret;
        itl_minibuffer_shrink_root(text, &root_length, query_caret, end);
        has_selected_path = false;
        has_completed_path_prefix = false;
        has_overflowed      = false;
        should_gather_paths = true;
      }
      break;

    case TL_KEY_BACKSPACE: {
      const bool is_path = itl_g_minibuffer_completes_paths;
      size_t    *caret   = is_path ? &query_caret : &text_length;

      if (is_path && query_caret == 0 && root_length > 0) {
        /* Removing the seeded root slash leaves the dot and exits the rooted
           search without putting the slash back. */
        memmove(text + root_length - 1, text + root_length,
                text_length - root_length + 1);
        text_length--;
        root_length               = 0;
        has_overflowed            = false;
        has_selected_path         = false;
        has_completed_path_prefix = false;
        should_gather_paths       = false;
        break;
      }
      if (is_path && (key & TL_MOD_CTRL) != 0) {
        size_t start = itl_path_component_start(text, query_caret);
        size_t end   = query_caret;

        memmove(text + start, text + end, text_length - end + 1);
        text_length -= end - start;
        itl_minibuffer_shrink_root(text, &root_length, start, end);

        query_caret    = start;
        has_overflowed = false;
        break;
      }
      if (!erase_minibuffer_codepoint(text, &text_length, caret, &root_length,
                                      is_path))
      {
        if (!is_path) is_done = true;
        break;
      }
      if (is_path || text_length == 0) has_overflowed = false;
      if (!is_path && itl_g_is_finding) itl_find_refresh(original, text);
      break;
    }

    case TL_KEY_CHAR:
      /* An Alt-modified key arrives with its escape byte, which is not text. */
      if (key == TL_KEY_CHAR) {
        if (is_file_browser && query_caret == text_length) {
          /* An absolute literal replaces the initial relative directory. */
          if (text_length == 2 && memcmp(text, "./", 2) == 0 &&
              itl_byte_is_path_separator(byte))
          {
            text_length = 0;
            root_length = 0;
            query_caret = 0;
            text[0]     = '\0';
          }
#if defined ITL_WIN32
          if (text_length == 3 && memcmp(text, "./", 2) == 0 &&
              isalpha((unsigned char) text[2]) && byte == ':')
          {
            text[0]     = text[2];
            text_length = 1;
            root_length = 0;
            query_caret = 1;
            text[1]     = '\0';
          }
#endif
        }
        const bool is_path = itl_g_minibuffer_completes_paths;
        size_t    *caret   = is_path ? &query_caret : &text_length;

        if (!insert_minibuffer_byte(text, text_size, &text_length, caret,
                                    &root_length, byte, is_path))
        {
          has_overflowed = true;
          itl_le_flash(le);
          break;
        }
        if (is_streamed_picker && query_caret == text_length &&
            itl_byte_is_path_separator(byte) &&
            (text_length == 1 ||
             itl_byte_is_path_separator((uint8_t) text[0]) ||
#if defined ITL_WIN32
             (text_length >= 3 && text[1] == ':') ||
#endif
             (text_length == 5 && memcmp(text, "./../", 5) == 0) ||
             (root_length == 0 && text_length == 3 &&
              memcmp(text, "../", 3) == 0)))
          root_length = text_length;
        if (itl_g_is_finding) {
          itl_find_refresh(original, text);
        }
      }
      break;

    case TL_KEY_FIND:
    case TL_KEY_HISTORY_SEARCH:
      if (itl_g_is_finding) {
        itl_find_step(original, text, &text_length, text_size,
                      key_kind == TL_KEY_HISTORY_SEARCH);
      }
      break;

    case TL_KEY_UNKN:
    case TL_KEY_INTERRUPT:
    case TL_KEY_EOF:
    case TL_KEY_SUSPEND:   is_done = true; break;

    default: break;
    }
  }

#if defined ITL_POSIX
  if (is_shell_picker) itl_set_mouse_context(ITL_MOUSE_CONTEXT_PROMPT);
#endif
  itl_g_minibuffer_paths = NULL;
  itl_g_picker_footer_query = NULL;
  if (itl_g_minibuffer_completes_paths) itl_ghost_clear();
  if (is_streamed_picker) itl_g_menu_due_ms = saved_menu_due;
  if (is_streamed_picker && itl_g_file_picker_close != NULL)
    itl_g_file_picker_close();
  itl_g_prefix_kind          = ITL_PREFIX_NONE;
  itl_g_minibuffer_text      = "";
  itl_g_minibuffer_label     = NULL;
  itl_g_minibuffer_row_start = 0;
  le->prompt                 = saved_prompt;
  le->prompt_size            = saved_prompt_size;
  le->prompt_width           = saved_prompt_width;
  le->prompt_rows            = saved_prompt_rows;
  le->line                   = saved_line;
  le->cursor_position        = saved_cursor;
  itl_search_spans_clear();
  itl_g_tty_should_refresh_text = true;

  ITL_STRING_FREE(original);
  ITL_STRING_FREE(display);
  ITL_STRING_FREE(preview);
  ITL_CHAR_BUF_FREE(status);
  itl_char_buf_release(&shown_ghost);

  return is_accepted;
}

/* Finds text in the buffer as it is typed into a minibuffer after label,
   from the caret forward, or backward with is_backward. A backward find, and a
   forward one with should_skip_cursor, skip a match that starts at the caret.
   Every change to the text moves the shown match, and Enter leaves the caret
   on it. */
ITL_DEF void
itl_le_find(itl_le_t   *le,
            bool        is_backward,
            bool        should_skip_cursor,
            const char *label,
            const char *hint)
{
  char text[64];
  bool is_accepted;
  bool was_backward = itl_g_find_is_backward;

  itl_g_is_finding       = true;
  itl_g_find_is_backward = is_backward;
  itl_g_find_has_match   = false;
  itl_g_find_origin      = le->cursor_position;
  if (is_backward && le->line->length > 0) {
    itl_g_find_origin =
        (le->cursor_position + le->line->length - 1) % le->line->length;
  } else if (should_skip_cursor) {
    itl_g_find_origin = le->cursor_position + 1;
  }
  itl_g_find_hint       = hint;
  itl_g_minibuffer_hint = hint;
  is_accepted = itl_minibuffer_read(le, label, ITL_PREFIX_MINIBUFFER, text,
                                    sizeof(text), NULL);
  itl_g_is_finding = false;
  /* Only an accepted match sets the direction of the next vi n and N. */
  if (is_accepted && itl_g_find_has_match) {
    le->cursor_position = itl_g_find_match_start;
    strcpy(itl_g_find_text, text);
  } else {
    itl_g_find_is_backward = was_backward;
  }

  itl_vi_clamp_command_cursor(le);
  itl_g_tty_should_refresh_text = true;
}

/* Moves the caret to the next match of the last find in its direction, or in
   the other one with is_reversed, as vi n and N do. */
ITL_DEF void
itl_le_find_again(itl_le_t *le, bool is_reversed)
{
  bool   is_backward = itl_g_find_is_backward != is_reversed;
  size_t length      = le->line->length;

  if (length == 0 ||
      !itl_find_search(le->line, itl_g_find_text,
                       is_backward ? (le->cursor_position + length - 1) % length
                                   : le->cursor_position + 1,
                       is_backward))
  {
    itl_g_tty_should_refresh_text = false;
    return;
  }
  le->cursor_position = itl_g_find_match_start;
  itl_vi_clamp_command_cursor(le);
}

/* Runs an option command through the host and keeps its result line under
   header for the hint rows. */
ITL_DEF void
itl_option_run(tl_option_action action,
               const char      *name,
               const char      *value,
               const char      *header)
{
  const char *result;
  size_t      used;

  if (itl_g_option_callback == NULL) {
    return;
  }
  result = itl_g_option_callback(action, name, value);
  if (result == NULL) {
    return;
  }
  used = strlen(header);
  if (used + 2 >= sizeof(itl_g_editor_message)) {
    return;
  }
  memcpy(itl_g_editor_message, header, used);
  itl_g_editor_message[used++] = '\n';
  strncpy(itl_g_editor_message + used, result,
          sizeof(itl_g_editor_message) - used - 1);
  itl_g_editor_message[sizeof(itl_g_editor_message) - 1] = '\0';
}

/* Runs the colon form set ARGUMENT. option=value sets the option, option?
   shows it, and a bare option, or one with a no prefix, goes to the host the
   way vi treats it. */
ITL_DEF void
itl_vi_ex_set(const char *argument, const char *header)
{
  char        name[64];
  const char *equals;
  size_t      length;

  while (*argument == ' ') {
    argument += 1;
  }
  length = strlen(argument);
  while (length > 0 && argument[length - 1] == ' ') {
    length -= 1;
  }
  if (length == 0 || length >= sizeof(name)) {
    return;
  }
  memcpy(name, argument, length);
  name[length] = '\0';

  if (name[length - 1] == '?') {
    name[length - 1] = '\0';
    itl_option_run(TL_OPTION_GET, name, NULL, header);
    return;
  }
  equals = strchr(name, '=');
  if (equals != NULL) {
    name[equals - name] = '\0';
    itl_option_run(TL_OPTION_SET, name, equals + 1, header);
    return;
  }
  itl_option_run(TL_OPTION_SET, name, NULL, header);
}

ITL_DEF tl_status_code
itl_vi_ex_command(itl_le_t *le)
{
  char            *command = (char *) itl_malloc(itl_g_line_max + 1);
  char             header[72];
  itl_substitution substitution;
  tl_status_code   result = TL_SUCCESS;
  int              substitution_result;

  if (itl_minibuffer_read(le, itl_g_vi_ex_has_range ? ":'<,'>" : ":",
                          ITL_PREFIX_VI_EX, command, itl_g_line_max + 1, NULL))
  {
    size_t header_length = 1;

    header[0] = ':';
    header[1] = '\0';
    itl_prefix_append(header, sizeof(header), &header_length, command);
    if (itl_vi_ex_is_line_number(command)) {
      le->cursor_position =
          itl_le_line_start_clamped(le, (size_t) strtoul(command, NULL, 10));
    } else if (strcmp(command, "$") == 0) {
      le->cursor_position = itl_le_line_start_clamped(le, (size_t) -1);
    } else if (strcmp(command, "h") == 0 || strcmp(command, "help") == 0) {
      size_t length = 0;

      itl_g_editor_message[0] = '\0';
      itl_prefix_append(itl_g_editor_message, sizeof(itl_g_editor_message),
                        &length, header);
      size_t row_columns = 0;
      size_t i;

      for (i = 0; i < ITL_COUNTOF(itl_vi_ex_command_names); ++i) {
        itl_list_append_name(itl_g_editor_message, sizeof(itl_g_editor_message),
                             &length, itl_vi_ex_command_names[i], &row_columns);
      }
    } else if (itl_vi_ex_is_quit(command) && strcmp(command, "q!") != 0 &&
               itl_le_is_unsaved(le))
    {
      strcpy(itl_g_editor_message, "unsaved changes\n:q! to discard them");
      itl_g_tty_should_refresh_text = true;
    } else if (itl_vi_ex_is_quit(command)) {
      result = itl_le_copy_out(le) ? TL_PRESSED_QUIT : TL_ERROR_SIZE;
    } else if (itl_vi_ex_is_write(command) && itl_g_save_callback != NULL) {
      itl_le_save(le);
    } else if (itl_vi_ex_is_write_quit(command)) {
      /* Without a save callback, the host saves the buffer, so it is handed
         over as Enter hands it. */
      if (itl_g_save_callback == NULL || itl_le_save(le)) {
        result = itl_le_copy_out(le) ? TL_PRESSED_WRITE_QUIT : TL_ERROR_SIZE;
      }
    } else if (strncmp(command, "e ", 2) == 0 ||
               strncmp(command, "edit ", 5) == 0)
    {
      result = itl_emacs_find_file(le, strchr(command, ' ') + 1);
    } else if (strcmp(command, "fzf") == 0 &&
               (itl_g_open_file_callback != NULL ||
                itl_g_file_picker_quote != NULL))
    {
      result = itl_emacs_pick_file(le, -1, NULL);
    } else if (strcmp(command, "e") == 0 || strcmp(command, "edit") == 0) {
      /* Vi mode ignores Ctrl-X, so this is its way to the external editor. */
      result = itl_le_key_handle(le, TL_KEY_EDIT_EXTERNAL);
    } else if (strcmp(command, "u") == 0 || strcmp(command, "undo") == 0) {
      result = itl_le_key_handle(le, TL_KEY_UNDO);
    } else if (strcmp(command, "red") == 0 || strcmp(command, "redo") == 0) {
      result = itl_le_key_handle(le, TL_KEY_REDO);
    } else if (strncmp(command, "set ", 4) == 0 ||
               strncmp(command, "se ", 3) == 0)
    {
      itl_vi_ex_set(strchr(command, ' ') + 1, header);
    } else if (strcmp(command, "format") == 0 ||
               strcmp(command, "%format") == 0)
    {
      itl_le_format(le, command[0] == '%', header);
    } else if (strcmp(command, "save") == 0 ||
               strncmp(command, "save ", 5) == 0)
    {
      const char *name = command[4] == ' ' ? command + 5 : NULL;

      itl_option_run(TL_OPTION_SAVE,
                     name != NULL && *name != '\0' ? name : NULL, NULL, header);
    } else if ((substitution_result =
                    itl_vi_ex_parse_substitute(command, &substitution)) >= 0)
    {
      if (substitution_result > 0) itl_le_substitute(le, &substitution);
    } else if (command[0] != '\0') {
      itl_le_flash(le);
    }
  }
  ITL_FREE(command);
  itl_g_vi_ex_has_range = false;
  itl_vi_clamp_command_cursor(le);
  itl_g_tty_should_refresh_text = true;

  return result;
}

/* The last command M-x ran and the answers it took, for repeat and Ctrl-X
   Z. */

ITL_DEF ITL_THREAD_LOCAL itl_substitution itl_g_emacs_last_substitution;
ITL_DEF ITL_THREAD_LOCAL char             itl_g_emacs_last_option[64];
ITL_DEF ITL_THREAD_LOCAL char             itl_g_emacs_last_value[64];

ITL_DEF ITL_THREAD_LOCAL size_t itl_g_emacs_last_line_number = 1;

typedef enum
{
  ITL_UNSAVED_CANCEL,
  ITL_UNSAVED_SAVE,
  ITL_UNSAVED_DISCARD
} itl_unsaved_choice;

ITL_DEF tl_status_code
itl_emacs_find_file(itl_le_t *le, const char *path)
{
  bool        should_accept_current = false;
  const char *message               = NULL;
  int         is_prepared;

  if (itl_g_open_file_callback == NULL) {
    strcpy(itl_g_editor_message, "opening files is unavailable");
    itl_le_flash(le);

    return TL_SUCCESS;
  }
  if (le->line->size >= le->out_size) return TL_ERROR_SIZE;
  if (itl_le_is_unsaved(le)) {
    itl_unsaved_choice choice = ITL_UNSAVED_CANCEL;
    char               answer[16];

    while (true) {
      itl_g_minibuffer_hint = "enter save, discard, or cancel";
      if (!itl_minibuffer_read(
              le, "there are unsaved changes. save (s), discard (d), cancel (c): ",
              ITL_PREFIX_MINIBUFFER, answer, sizeof(answer), NULL) ||
          answer[0] == '\0' || strcmp(answer, "c") == 0 ||
          strcmp(answer, "cancel") == 0)
      {
        break;
      }
      if (strcmp(answer, "s") == 0 || strcmp(answer, "save") == 0) {
        choice = ITL_UNSAVED_SAVE;
        break;
      }
      if (strcmp(answer, "d") == 0 || strcmp(answer, "discard") == 0) {
        choice = ITL_UNSAVED_DISCARD;
        break;
      }
      itl_le_flash(le);
    }
    if (choice == ITL_UNSAVED_CANCEL) return TL_SUCCESS;
    if (choice == ITL_UNSAVED_SAVE) {
      if (itl_g_save_callback == NULL) {
        strcpy(itl_g_editor_message, "saving is unavailable");
        itl_le_flash(le);

        return TL_SUCCESS;
      }
      if (!itl_le_save(le)) return TL_SUCCESS;
      should_accept_current = true;
    }
  }
  is_prepared = itl_g_open_file_callback(path, should_accept_current, &message);
  if (message != NULL) {
    strncpy(itl_g_editor_message, message, sizeof(itl_g_editor_message) - 1);
    itl_g_editor_message[sizeof(itl_g_editor_message) - 1] = '\0';
  }
  itl_g_tty_should_refresh_text = true;
  if (!is_prepared) return TL_SUCCESS;

  return itl_le_copy_out(le) ? TL_PRESSED_OPEN_FILE : TL_ERROR_SIZE;
}

/* Insert the quoted path as one shell word and one undo step. */
ITL_DEF bool
itl_picker_insert_at(itl_le_t *le, const char *path, size_t start, size_t end)
{
  tl_completion span     = ITL_ZERO_INIT;
  const char   *quoted   = itl_g_file_picker_quote(path);
  bool          inserted = false;

  span.token_start = start;
  span.token_end   = end;
  if (quoted != NULL) {
    bool before = false, after = false;

    if (start > 0) {
      before = itl_picker_needs_separator(le->line->chars[start - 1]);
    }
    if (end < le->line->length) {
      after = itl_picker_needs_separator(le->line->chars[end]);
    }
    if (!before && !after) {
      inserted = itl_completion_replace_token(le, &span, quoted);
    } else {
      size_t length = strlen(quoted);
      size_t size   = length + before + after;

      if (size < le->out_size) {
        char *word = (char *) itl_malloc(size + 1);
        if (before) word[0] = ' ';
        memcpy(word + before, quoted, length);
        if (after) word[size - 1] = ' ';
        word[size] = '\0';
        inserted   = itl_completion_replace_token(le, &span, word);
        ITL_FREE(word);
        if (inserted && after) --le->cursor_position;
      }
    }
  }
  if (inserted) {
    if (itl_completion_space_follows(path)) itl_completion_append_space(le);
    itl_g_tty_should_refresh_text = true;
    return true;
  }
  itl_le_flash(le);
  return false;
}

ITL_DEF tl_status_code
itl_emacs_pick_file(itl_le_t *le, int command_index, bool *was_escaped)
{
  char          *path;
  bool           is_read;
  bool           is_shell = itl_g_open_file_callback == NULL;
  tl_status_code status;

  if (itl_g_open_file_callback == NULL && itl_g_file_picker_quote == NULL)
    return itl_emacs_find_file(le, NULL);
  path = (char *) itl_malloc(itl_g_line_max + 1);
  itl_g_minibuffer_hint =
      is_shell ? "fuzzy file search, tab or enter to insert, right to descend"
               : "search to open another file";
  itl_g_minibuffer_completes_paths = true;
  is_read = itl_minibuffer_read(le, "", ITL_PREFIX_MINIBUFFER, path,
                                itl_g_line_max + 1, was_escaped);
  itl_g_minibuffer_completes_paths = false;
  if (is_shell) {
    ITL_FREE(path);
    return TL_SUCCESS;
  }
  status = TL_SUCCESS;
  if (!is_read || path[0] == '\0' ||
      (status = itl_emacs_find_file(le, path)) != TL_PRESSED_OPEN_FILE)
  {
    ITL_FREE(path);
    return status;
  }
  if (itl_g_emacs_last_path != NULL) ITL_FREE(itl_g_emacs_last_path);
  itl_g_emacs_last_path = path;
  if (command_index >= 0) itl_g_emacs_last_command = command_index;

  return status;
}

ITL_DEF tl_status_code
itl_emacs_run_command(itl_le_t *le, size_t index)
{
  int action = itl_emacs_commands[index].key;

  if (action == ITL_EMACS_GOTO_LINE) {
    le->cursor_position =
        itl_le_line_start_clamped(le, itl_g_emacs_last_line_number);
    itl_g_tty_should_refresh_text = true;

    return TL_SUCCESS;
  }
  if (action == ITL_EMACS_FIND_FILE) {
    if (itl_g_open_file_callback != NULL)
      return itl_emacs_find_file(le, itl_g_emacs_last_path);
    if (itl_g_file_picker_quote != NULL)
      return itl_emacs_pick_file(le, (int) index, NULL);
    return TL_SUCCESS;
  }
  if (action == ITL_EMACS_SAVE_AND_QUIT) {
    if (itl_g_save_callback == NULL) {
      strcpy(itl_g_editor_message, "saving is unavailable");
      itl_le_flash(le);

      return TL_SUCCESS;
    }
    if (le->line->size >= le->out_size) return TL_ERROR_SIZE;
    if (!itl_le_save(le)) return TL_SUCCESS;

    return itl_le_copy_out(le) ? TL_PRESSED_WRITE_QUIT : TL_ERROR_SIZE;
  }
  if (action == ITL_EMACS_KILL_KOSH) {
    return itl_le_key_handle(le, TL_KEY_QUIT);
  }
  if (action == ITL_EMACS_REPLACE_STRING || action == ITL_EMACS_REPLACE_REGEXP)
  {
    itl_le_substitute(le, &itl_g_emacs_last_substitution);
    return TL_SUCCESS;
  }
  if (action == ITL_EMACS_FORMAT || action == ITL_EMACS_FORMAT_BUFFER) {
    itl_le_format(le, action == ITL_EMACS_FORMAT_BUFFER,
                  action == ITL_EMACS_FORMAT ? "M-x format"
                                             : "M-x format-buffer");
    return TL_SUCCESS;
  }
  if (action == ITL_EMACS_FILL_PARAGRAPH) {
    itl_le_fill_paragraph(le);
    return TL_SUCCESS;
  }
  if (action == ITL_EMACS_FILL_REGION) {
    if (itl_g_emacs_has_region && itl_g_emacs_region_end <= le->line->length) {
      itl_le_wrap_lines(le, itl_g_emacs_region_start,
                        itl_g_emacs_region_end - 1);
    } else {
      itl_le_fill_paragraph(le);
    }
    return TL_SUCCESS;
  }
  if (action == ITL_EMACS_HELP) {
    size_t length      = 0;
    size_t row_columns = 0;
    size_t i;

    /* the names take every footer row, with no header row above them. */
    itl_g_editor_message[0] = '\0';
    for (i = 0; i < ITL_COUNTOF(itl_emacs_commands); ++i) {
      itl_list_append_name(itl_g_editor_message, sizeof(itl_g_editor_message),
                           &length, itl_emacs_commands[i].name, &row_columns);
    }
    itl_g_tty_should_refresh_text = true;
    return TL_SUCCESS;
  }
  if (action == ITL_EMACS_SET_OPTION) {
    itl_option_run(TL_OPTION_SET, itl_g_emacs_last_option,
                   itl_g_emacs_last_value, "M-x set-option");
    return TL_SUCCESS;
  }
  if (action == ITL_EMACS_GET_OPTION) {
    itl_option_run(TL_OPTION_GET, itl_g_emacs_last_option, NULL,
                   "M-x get-option");
    return TL_SUCCESS;
  }
  if (action == ITL_EMACS_SAVE_OPTION) {
    itl_option_run(TL_OPTION_SAVE,
                   itl_g_emacs_last_option[0] != '\0' ? itl_g_emacs_last_option
                                                      : NULL,
                   NULL, "M-x save-option");
    return TL_SUCCESS;
  }

  return itl_le_key_handle(le, action);
}

/* Runs the last M-x command again, with the same answers. */
ITL_DEF tl_status_code
itl_emacs_repeat(itl_le_t *le)
{
  if (itl_g_emacs_last_command < 0) {
    itl_g_tty_should_refresh_text = false;
    return TL_SUCCESS;
  }

  return itl_emacs_run_command(le, (size_t) itl_g_emacs_last_command);
}

/* Asks for the text and the replacement of replace-string or replace-regexp.
   Both act on the whole buffer and replace every match. Returns false when
   a minibuffer is closed or the text to replace is empty. */
ITL_DEF bool
itl_emacs_read_replacement(itl_le_t         *le,
                           bool              is_regex,
                           itl_substitution *substitution)
{
  char        label[96];
  const char *kind_text = is_regex ? "regexp" : "string";

  memset(substitution, 0, sizeof(*substitution));
  itl_g_minibuffer_hint =
      is_regex ? "pressed M-x replace-regexp\nenter to search for the basic "
                 "regular expression"
               : "pressed M-x replace-string\nenter to search for the text";
  strcpy(label, "Replace ");
  strcat(label, kind_text);
  strcat(label, ": ");
  if (!itl_minibuffer_read(le, label, ITL_PREFIX_MINIBUFFER,
                           substitution->old_text,
                           sizeof(substitution->old_text), NULL) ||
      substitution->old_text[0] == '\0')
  {
    return false;
  }

  itl_g_minibuffer_hint =
      is_regex ? "pressed M-x replace-regexp\nenter to replace every match, "
                 "with \\& for the match and \\1 to \\9 for its groups"
               : "pressed M-x replace-string\nenter to replace every match";
  strcpy(label, "Replace ");
  strcat(label, kind_text);
  strcat(label, " ");
  strcat(label, substitution->old_text);
  strcat(label, " with: ");
  if (!itl_minibuffer_read(le, label, ITL_PREFIX_MINIBUFFER,
                           substitution->new_text,
                           sizeof(substitution->new_text), NULL))
  {
    return false;
  }

  substitution->old_len   = strlen(substitution->old_text);
  substitution->new_len   = strlen(substitution->new_text);
  substitution->is_whole  = true;
  substitution->is_global = true;
#if defined ITL_HAS_REGEX
  substitution->is_regex = is_regex;
#endif
  substitution->is_emacs_syntax = true;

  return true;
}

/* Asks for the option of set-option, get-option, or save-option, and for the
   value of set-option. Tab completes the option. An empty answer to
   save-option saves every option. Returns false when a minibuffer is closed
   or a required answer is empty. */
ITL_DEF bool
itl_emacs_read_option(itl_le_t *le, int action)
{
  char        option[64];
  char        value[64];
  char        label[96];
  const char *option_label;
  bool        is_read;

  if (itl_g_option_callback == NULL) {
    return false;
  }
  itl_g_minibuffer_hint =
      action == ITL_EMACS_SAVE_OPTION
          ? "pressed M-x save-option\ntab to complete the option, enter to "
            "save it, or enter on nothing to save every option"
          : "pressed M-x\ntab to complete the option, enter to choose it";
  itl_g_minibuffer_completes_options = true;
  if (action == ITL_EMACS_SET_OPTION) {
    option_label = "Set option: ";
  } else if (action == ITL_EMACS_GET_OPTION) {
    option_label = "Get option: ";
  } else {
    option_label = "Save option: ";
  }
  is_read = itl_minibuffer_read(le, option_label, ITL_PREFIX_MINIBUFFER, option,
                                sizeof(option), NULL);
  itl_g_minibuffer_completes_options = false;
  if (!is_read || (option[0] == '\0' && action != ITL_EMACS_SAVE_OPTION)) {
    return false;
  }

  value[0] = '\0';
  if (action == ITL_EMACS_SET_OPTION) {
    itl_g_minibuffer_hint = "pressed M-x set-option\nenter to set the value";
    strcpy(label, "Set ");
    strcat(label, option);
    strcat(label, " to: ");
    if (!itl_minibuffer_read(le, label, ITL_PREFIX_MINIBUFFER, value,
                             sizeof(value), NULL))
    {
      return false;
    }
  }
  strcpy(itl_g_emacs_last_option, option);
  strcpy(itl_g_emacs_last_value, value);

  return true;
}

ITL_DEF tl_status_code
itl_emacs_execute_command(itl_le_t *le)
{
  char             name[64];
  itl_substitution substitution;
  size_t           i;
  int              action;

  if (!itl_minibuffer_read(le, "M-x ", ITL_PREFIX_EMACS_X, name, sizeof(name),
                           NULL))
  {
    return TL_SUCCESS;
  }
  for (i = 0; i < ITL_COUNTOF(itl_emacs_commands); ++i) {
    if (strcmp(itl_emacs_commands[i].name, name) == 0) {
      break;
    }
  }
  if (i == ITL_COUNTOF(itl_emacs_commands)) {
    if (name[0] != '\0') itl_le_flash(le);

    return TL_SUCCESS;
  }

  action = itl_emacs_commands[i].key;
  if (action == ITL_EMACS_REPEAT) {
    return itl_emacs_repeat(le);
  }
  if (action == ITL_EMACS_GOTO_LINE) {
    char   answer[64];
    size_t line_number = 0;
    size_t index;
    bool   is_valid = true;

    itl_g_minibuffer_hint = "enter a positive line number";
    if (!itl_minibuffer_read(le, "Goto line: ", ITL_PREFIX_MINIBUFFER, answer,
                             sizeof(answer), NULL) ||
        answer[0] == '\0')
    {
      return TL_SUCCESS;
    }

    for (index = 0; answer[index] != '\0'; ++index) {
      unsigned digit = (unsigned char) answer[index] - (unsigned) '0';

      if (digit > 9 || line_number > (SIZE_MAX - digit) / 10) {
        is_valid = false;
        break;
      }
      line_number = line_number * 10 + digit;
    }
    if (!is_valid || line_number == 0) {
      itl_le_flash(le);

      return TL_SUCCESS;
    }
    itl_g_emacs_last_line_number = line_number;
  }
  if (action == ITL_EMACS_FIND_FILE) {
    return itl_emacs_pick_file(le, (int) i, NULL);
  }
  if (action == ITL_EMACS_REPLACE_STRING || action == ITL_EMACS_REPLACE_REGEXP)
  {
    if (!itl_emacs_read_replacement(le, action == ITL_EMACS_REPLACE_REGEXP,
                                    &substitution))
    {
      return TL_SUCCESS;
    }
    itl_g_emacs_last_substitution = substitution;
  }
  if (action == ITL_EMACS_SET_OPTION || action == ITL_EMACS_GET_OPTION ||
      action == ITL_EMACS_SAVE_OPTION)
  {
    if (!itl_emacs_read_option(le, action)) {
      return TL_SUCCESS;
    }
  }
  itl_g_emacs_last_command = (int) i;

  return itl_emacs_run_command(le, i);
}

/* The one-key forms of an operator and a motion, such as x for dl. */
typedef struct
{
  uint8_t              byte;
  itl_vi_operator_kind op;
  int                  motion;
} itl_vi_shortcut;

static const itl_vi_shortcut itl_vi_shortcuts[] = {
    {'x', ITL_VI_OP_DELETE, 'l'},
    {'X', ITL_VI_OP_DELETE, 'h'},
    {'D', ITL_VI_OP_DELETE, '$'},
    {'C', ITL_VI_OP_CHANGE, '$'},
    {'s', ITL_VI_OP_CHANGE, 'l'},
};

/* Moves to the first non-blank character of row line of the buffer, counted
   from zero, or of the last row when line is past it, as gg and G do. */
ITL_DEF void
itl_vi_go_to_line(itl_le_t *le, size_t line)
{
  size_t last_line = itl_le_line_index_of(le, le->line->length);
  size_t position, end;

  if (line > last_line) {
    line = last_line;
  }
  position = itl_le_line_start_at_index(le, line);
  end      = itl_le_line_end_of(le, position);
  while (position < end && ITL_LE_IS_BLANK(le->line->chars[position])) {
    position += 1;
  }
  le->cursor_position = position;
  itl_vi_clamp_command_cursor(le);
}

/* Opens an empty line below the cursor's line, or above it with is_above,
   and leaves the cursor on it. */
ITL_DEF void
itl_vi_open_line(itl_le_t *le, bool is_above)
{
  le->cursor_position = is_above ? itl_le_line_start_of(le, le->cursor_position)
                                 : itl_le_line_end_of(le, le->cursor_position);
  itl_le_insert_cstr(le, "\n");
  if (is_above) {
    itl_le_move_left(le, 1);
  }
}

/* Joins the next line to the cursor's line with one space in place of the
   newline and the indentation after it, as one undo step. No space goes
   before an empty line or a closing parenthesis. */
ITL_DEF void
itl_vi_join_lines(itl_le_t *le)
{
  size_t     line_end = itl_le_line_end_of(le, le->cursor_position);
  size_t     next     = line_end + 1;
  itl_utf8_t space    = itl_utf8_new((const uint8_t *) " ", 1);

  if (line_end >= le->line->length) {
    return;
  }
  while (next < le->line->length && ITL_LE_IS_BLANK(le->line->chars[next])) {
    next += 1;
  }
  itl_le_begin_edit(le);
  itl_string_erase(le->line, line_end, next - line_end, false);
  le->cursor_position = line_end;
  if (line_end < le->line->length &&
      !ITL_LE_IS_NEWLINE(le->line->chars[line_end]) &&
      !(le->line->chars[line_end].size == 1 &&
        le->line->chars[line_end].bytes[0] == ')'))
  {
    itl_string_insert(le->line, line_end, space);
  }
  itl_g_tty_should_refresh_text = true;
}

ITL_DEF size_t
itl_vi_dispatch_count(void)
{
  size_t motion = ITL_MAX((size_t) 1, itl_g_vi_pending_count);
  size_t op = ITL_MAX((size_t) 1, itl_g_vi_operator_count);
  return op > ITL_STRING_MAX_LEN / motion ? ITL_STRING_MAX_LEN : op * motion;
}

ITL_DEF void
itl_vi_hold_operator(itl_vi_operator_kind op)
{
  itl_g_vi_pending_operator = op;
  itl_g_vi_operator_count = itl_g_vi_pending_count;
  itl_g_vi_pending_count = 0;
}

ITL_DEF tl_status_code
itl_vi_command_dispatch(itl_le_t *le, uint8_t byte, int key)
{
  int        kind = key & TL_MASK_KEY;
  itl_utf8_t none = ITL_ZERO_INIT;
  size_t     count;

  /* A pending operator resolves j and k as the linewise Up and Down motions,
     the same as the arrow keys, so dj, dk, cj, ck, yj, and yk act on whole
     lines instead of falling through to itl_vi_operator_motion which cannot
     resolve the letter and would silently drop the operator. */
  if (itl_g_vi_pending_operator != ITL_VI_OP_NONE) {
    if (byte == 'j') {
      kind = TL_KEY_DOWN;
    } else if (byte == 'k') {
      kind = TL_KEY_UP;
    }
  }

  itl_g_tty_should_refresh_text = true;

  switch (kind) {
  case TL_KEY_ENTER:
  case TL_KEY_EOF:
  case TL_KEY_INTERRUPT:
  case TL_KEY_SUSPEND:
  case TL_KEY_CLEAR:     return itl_le_key_handle(le, key);

  case TL_KEY_MOUSE: {
    tl_status_code code = itl_le_key_handle(le, key);

    itl_vi_clamp_command_cursor(le);
    return code;
  }

  case TL_KEY_UP:
  case TL_KEY_DOWN:
    /* An operator waits, so the arrow deletes or changes whole lines from the
       current one to the one the count steps onto, the linewise dk and dj. A
       step past the first or the last line is a failed motion and changes
       nothing. */
    if (itl_g_vi_pending_operator != ITL_VI_OP_NONE) {
      itl_vi_operator_kind op = itl_g_vi_pending_operator;
      size_t cursor_line      = itl_le_line_index_of(le, le->cursor_position);
      size_t total_lines      = itl_le_line_index_of(le, le->line->length) + 1;
      size_t step = itl_vi_dispatch_count();
      int    doubled     = (op == ITL_VI_OP_DELETE)   ? 'd'
                           : (op == ITL_VI_OP_CHANGE) ? 'c'
                           : (op == ITL_VI_OP_WRAP)   ? 'q'
                                                      : 'y';
      size_t target_line = cursor_line;

      if (kind == TL_KEY_UP) {
        target_line = (cursor_line > step) ? cursor_line - step : 0;
      } else {
        target_line = cursor_line + step;
        if (target_line > total_lines - 1) {
          target_line = total_lines - 1;
        }
      }

      if (target_line != cursor_line) {
        size_t top_line     = ITL_MIN(target_line, cursor_line);
        size_t bottom_line  = ITL_MAX(target_line, cursor_line);
        le->cursor_position = itl_le_line_start_at_index(le, top_line);
        itl_vi_operator_line(le, op, doubled, bottom_line - top_line + 1, true);
      }

      itl_vi_reset_pending();
      if (itl_g_edit_mode == TL_EDIT_MODE_VI_COMMAND) {
        itl_vi_clamp_command_cursor(le);
      }
      return TL_SUCCESS;
    }

    /* Normal mode steps between buffer rows only, so the arrows never recall
       history the way insert mode does. */
    itl_vi_step_visual_row(le, kind == TL_KEY_UP);
    itl_vi_clamp_command_cursor(le);
    return TL_SUCCESS;

  case TL_KEY_LEFT:
  case TL_KEY_RIGHT:
  case TL_KEY_HOME:
  case TL_KEY_END:
  case TL_KEY_PAGE_UP:
  case TL_KEY_PAGE_DOWN: {
    tl_status_code code = itl_le_key_handle(le, key);
    itl_vi_clamp_command_cursor(le);
    return code;
  }

  case TL_KEY_UNDO:
    itl_undo_close_insert_run();
    if (itl_undo_pop(le)) {
      itl_vi_clamp_command_cursor(le);
    }
    return TL_SUCCESS;

  case TL_KEY_REDO:
  case TL_KEY_HISTORY_SEARCH:
    if (itl_redo(le)) {
      itl_vi_clamp_command_cursor(le);
    }
    return TL_SUCCESS;

  case TL_KEY_BACKSPACE: itl_le_move_left(le, 1); return TL_SUCCESS;

  case TL_KEY_HOVER:
  case TL_KEY_TAB:
    itl_vi_reset_pending();
    itl_g_tty_should_refresh_text = false;
    return TL_SUCCESS;

  case TL_KEY_KILL_LINE: {
    uint8_t next_byte;
    int     next_key;

    itl_vi_reset_pending();
    if (itl_le_await_chord(le, ITL_PREFIX_NONE, byte) &&
        itl_modal_read_key(&next_byte, &next_key) &&
        ((next_key & TL_MASK_KEY) == TL_KEY_TAB ||
         (next_key & TL_MASK_KEY) == TL_KEY_HOVER || next_byte == 'i'))
    {
      return itl_le_key_handle(le, TL_KEY_HOVER);
    }
    itl_g_tty_should_refresh_text = false;
    return TL_SUCCESS;
  }

  case TL_KEY_UNKN: itl_vi_reset_pending(); return TL_SUCCESS;

  default: break;
  }

  if (byte >= '1' && byte <= '9') {
    itl_g_vi_pending_count =
        itl_g_vi_pending_count * 10 + (size_t) (byte - '0');
    if (itl_g_vi_pending_count > ITL_STRING_MAX_LEN) {
      itl_g_vi_pending_count = ITL_STRING_MAX_LEN;
    }
    return TL_SUCCESS;
  }
  if (byte == '0' && itl_g_vi_pending_count > 0) {
    itl_g_vi_pending_count *= 10;
    if (itl_g_vi_pending_count > ITL_STRING_MAX_LEN) {
      itl_g_vi_pending_count = ITL_STRING_MAX_LEN;
    }
    return TL_SUCCESS;
  }

  count = itl_vi_dispatch_count();

  if (byte == '"') {
    uint8_t register_byte;
    if (itl_le_await_chord(le, ITL_PREFIX_VI_REGISTER, byte) &&
        ITL_READ_BYTE(&register_byte))
    {
      itl_g_vi_pending_register = (char) register_byte;
    }
    return TL_SUCCESS;
  }

  if (itl_g_vi_pending_operator != ITL_VI_OP_NONE) {
    itl_vi_operator_kind op         = itl_g_vi_pending_operator;
    bool                 is_doubled = (op == ITL_VI_OP_DELETE && byte == 'd') ||
                                      (op == ITL_VI_OP_CHANGE && byte == 'c') ||
                                      (op == ITL_VI_OP_YANK && byte == 'y') ||
                                      (op == ITL_VI_OP_WRAP && byte == 'q');

    if (is_doubled) {
      itl_vi_operator_line(le, op, (int) byte, count, true);
    } else {
      itl_utf8_t find_char = itl_vi_read_find_char(le, byte);
      itl_vi_operator_motion(le, op, (int) byte, find_char, count);
    }

    itl_vi_reset_pending();
    if (itl_g_edit_mode == TL_EDIT_MODE_VI_COMMAND) {
      itl_vi_clamp_command_cursor(le);
    }
    return TL_SUCCESS;
  }

  switch (byte) {
  case 'd': itl_vi_hold_operator(ITL_VI_OP_DELETE); return TL_SUCCESS;
  case 'c': itl_vi_hold_operator(ITL_VI_OP_CHANGE); return TL_SUCCESS;
  case 'y': itl_vi_hold_operator(ITL_VI_OP_YANK); return TL_SUCCESS;

  case 'i': itl_vi_begin_insert(true, 'i'); break;
  case 'I': {
    bool is_inclusive, is_valid;
    le->cursor_position = itl_vi_resolve_motion(le, '^', none, 1, false,
                                                &is_inclusive, &is_valid);
    itl_vi_begin_insert(true, 'I');
  } break;
  case 'a':
    if (le->line->length > 0) {
      itl_le_move_right(le, 1);
    }
    itl_vi_begin_insert(true, 'a');
    break;
  case 'A':
    le->cursor_position = itl_le_line_end_of(le, le->cursor_position);
    itl_vi_begin_insert(true, 'A');
    break;
  case 'o':
  case 'O':
    itl_vi_open_line(le, byte == 'O');
    itl_vi_begin_insert(true, byte);
    break;

  case 'J': itl_vi_join_lines(le); break;

  case '{':
  case '}': itl_vi_move_paragraph(le, byte == '}'); break;

  case 'S':
    itl_vi_operator_line(le, ITL_VI_OP_CHANGE, 'c', count, true);
    break;

  case 'r': {
    uint8_t replace_byte;
    if (!itl_le_await_chord(le, ITL_PREFIX_VI_REPLACE, byte) ||
        !ITL_READ_BYTE(&replace_byte))
    {
      break;
    }
    /* An escape cancels, and the rest of its key sequence is consumed. */
    if (replace_byte == 27) {
      (void) itl_esc_parse(replace_byte);
      break;
    }
    if (le->cursor_position + count <= le->line->length) {
      itl_utf8_t ch                     = itl_utf8_parse(replace_byte);
      itl_g_vi_last_change.kind         = ITL_VI_CHANGE_REPLACE;
      itl_g_vi_last_change.replace_char = ch;
      itl_g_vi_last_change.repeat_count = count;
      itl_vi_do_replace(le, ch, count);
    }
  } break;

  case 'R': itl_vi_begin_insert(true, 'R'); break;

  case '~':
    itl_g_vi_last_change.kind         = ITL_VI_CHANGE_TILDE;
    itl_g_vi_last_change.repeat_count = count;
    itl_vi_do_tilde(le, count);
    break;

  case 'p':
  case 'P':
    itl_g_vi_last_change.kind            = ITL_VI_CHANGE_PASTE;
    itl_g_vi_last_change.is_paste_before = (byte == 'P');
    itl_g_vi_last_change.repeat_count    = count;
    itl_vi_do_paste(le, byte == 'P', count);
    break;

  case 'u':
    itl_undo_close_insert_run();
    if (itl_undo_pop(le)) {
      itl_vi_clamp_command_cursor(le);
    }
    break;

  case '.': itl_vi_repeat_last_change(le); break;

  case 'v':
    itl_vi_reset_pending();
    return itl_vi_visual_loop(le, false, le->cursor_position);

  case 'V':
    itl_vi_reset_pending();
    return itl_vi_visual_loop(le, true, le->cursor_position);

  case ':': itl_vi_reset_pending(); return itl_vi_ex_command(le);

  case '?':
    itl_vi_reset_pending();
    if (itl_g_full_screen) {
      itl_le_find(le, true, true, "?", ITL_FIND_VI_HINT);
    }
    return TL_SUCCESS;

  case 'n':
  case 'N':
    itl_vi_reset_pending();
    itl_le_find_again(le, byte == 'N');
    return TL_SUCCESS;

  case '/': {
    tl_status_code select_code = TL_SUCCESS;
    int            after_search;

    if (itl_g_full_screen) {
      itl_vi_reset_pending();
      itl_le_find(le, false, true, "/", ITL_FIND_VI_HINT);
      return TL_SUCCESS;
    }
    after_search                  = itl_history_select(le, &select_code);
    itl_g_tty_should_refresh_text = true;
    itl_le_tty_refresh(le);
    itl_vi_reset_pending();
    if (select_code != TL_SUCCESS) {
      return select_code;
    }
    if (after_search != TL_KEY_UNKN) {
      tl_status_code search_code = itl_le_key_handle(le, after_search);
      if (search_code != TL_SUCCESS) {
        return search_code;
      }
    }
    itl_vi_clamp_command_cursor(le);
    return TL_SUCCESS;
  }

  case 'G':
    itl_vi_go_to_line(le, itl_g_vi_pending_count == 0
                              ? (size_t) -1
                              : itl_g_vi_pending_count - 1);
    break;
  case 'g': {
    uint8_t second_byte;
    size_t  line = itl_g_vi_pending_count == 0 ? 0 : itl_g_vi_pending_count - 1;

    if (!itl_le_await_chord(le, ITL_PREFIX_VI_G, byte) ||
        !ITL_READ_BYTE(&second_byte))
    {
      break;
    }
    if (second_byte == 'g') {
      itl_vi_go_to_line(le, line);
    } else if (second_byte == 'q') {
      itl_vi_hold_operator(ITL_VI_OP_WRAP);
      return TL_SUCCESS;
    } else if (second_byte == 27) {
      (void) itl_esc_parse(second_byte);
    }
    break;
  }

  /* j and k move count rows of the buffer as Down and Up do, and reach the
     history past its last or first row. */
  case 'k':
  case 'j': {
    tl_status_code code = TL_SUCCESS;
    size_t         step;

    for (step = 0; step < count && code == TL_SUCCESS; ++step) {
      code = itl_le_key_handle(le, byte == 'k' ? TL_KEY_UP : TL_KEY_DOWN);
    }
    itl_vi_clamp_command_cursor(le);
    itl_vi_reset_pending();
    return code;
  }

  case 'f':
  case 'F':
  case 't':
  case 'T':
    itl_vi_apply_bare_motion(le, (int) byte, itl_vi_read_find_char(le, byte),
                             count);
    break;

  default: {
    size_t s;
    for (s = 0; s < ITL_COUNTOF(itl_vi_shortcuts); ++s) {
      if (itl_vi_shortcuts[s].byte == byte) {
        itl_vi_operator_motion(le, itl_vi_shortcuts[s].op,
                               itl_vi_shortcuts[s].motion, none, count);
        break;
      }
    }
    if (s == ITL_COUNTOF(itl_vi_shortcuts)) {
      itl_vi_apply_bare_motion(le, (int) byte, none, count);
    }
  } break;
  }

  itl_vi_clamp_command_cursor(le);
  itl_vi_reset_pending();
  return TL_SUCCESS;
}

TL_DEF tl_status_code
tl_get_input(char *buffer, size_t buffer_size, const char *prompt)
{
  itl_le_t *le = &itl_g_le;
  uint8_t   input_byte;
  int       input_type;

  tl_status_code code;

  TL_ASSERT(itl_g_is_active && "tl_init() should be called");
  TL_ASSERT(
      buffer_size > 1 &&
      "Size should be enough at least for one byte and a null terminator");
  TL_ASSERT(buffer_size <= itl_g_line_max + 1 &&
            "Size should fit the line capacity and a null terminator");
  TL_ASSERT(buffer != NULL);

  itl_le_init(le, &itl_g_line_buffer, buffer, buffer_size, prompt);
  itl_set_mouse_context(ITL_MOUSE_CONTEXT_PROMPT);
  itl_g_mouse_anchor = SIZE_MAX;
  if (itl_g_predefined_line > 0) {
    le->cursor_position = itl_le_line_start_clamped(le, itl_g_predefined_line);
    itl_g_predefined_line = 0;
  }
  if (itl_g_edit_mode == TL_EDIT_MODE_VI_COMMAND) {
    itl_vi_clamp_command_cursor(le);
  }
  itl_le_set_hint_indent(le);
  itl_le_end_insertion_walk();
  itl_g_auto_pair_count = 0;

  /* A new line starts with no ghost, since the previous line's suggestion does
     not carry over, and predefined input is shown as the user's own text. */
  itl_ghost_clear();
  itl_g_hint_is_closed = false;

  /* Avoid clearing lines that don't belong to us. The incremental-append fast
     path keys off the previous render, so its state is reset with the row
     counts, otherwise the first refresh of this line could compare against the
     previous command's render. */
  itl_le_invalidate_prev_frame();
  itl_le_tty_refresh(le);

  itl_g_tty_did_skip_frame = false;

  while (true) {
    itl_idle_arm();
    if (!itl_le_wait_for_key(le)) {
      return TL_ERROR;
    }

#if defined ITL_POSIX
    itl_g_should_keep_ctrl_i =
        itl_g_full_screen && itl_g_edit_mode == TL_EDIT_MODE_VI_INSERT;
#endif /* ITL_POSIX */
    ITL_TRY_READ_BYTE(&input_byte, return TL_ERROR);
    itl_g_editor_message[0] = '\0';
    itl_g_save_message[0]   = '\0';
    itl_g_key_serial += 1;

#if defined TL_SEE_BYTES
    if (input_byte == 3) return -69; /* ctrl c */
    if (iscntrl(input_byte) || input_byte > 127) {
      printf("cntrl seq -> ");
    } else {
      printf("'%c' -> ", (char) input_byte);
    }
    printf("%d\n", input_byte);
    fflush(stdout);
    continue;
#endif /* TL_SEE_BYTES */

    if (input_byte == 27 && itl_g_edit_mode != TL_EDIT_MODE_EMACS &&
        !itl_input_is_pending())
    {
      if (itl_g_edit_mode == TL_EDIT_MODE_VI_INSERT) {
        itl_undo_close_insert_run();
        itl_g_vi_is_recording_insert = false;
        if (le->cursor_position > 0) {
          itl_le_move_left(le, 1);
        }
      }

      if (itl_g_vi_block_insert_active) {
        itl_vi_block_insert_apply(le);
        itl_g_edit_mode = itl_g_vi_block_return_mode;
      } else {
        itl_g_edit_mode = TL_EDIT_MODE_VI_COMMAND;
      }
      itl_vi_reset_pending();
      itl_ghost_clear();
      itl_g_tty_should_refresh_text = true;
      itl_le_tty_refresh(le);
      continue;
    }

    /* Ctrl-X waits for its chord in the editor's own wait, so the hint rows can
       show the chord and a resize or the idle hook is still served. The parser
       then takes the chord, and an unbound key starts the next key. */
    /* Ctrl-X chords belong to emacs mode, so vi mode ignores the key. */
    if (input_byte == 24 && itl_g_edit_mode != TL_EDIT_MODE_EMACS) {
      if (itl_g_tty_did_skip_frame && !itl_input_is_pending()) {
        itl_le_prepare_full_frame();
        itl_le_tty_refresh(le);
      }
      continue;
    }
    if (input_byte == 24 && !itl_le_await_chord(le, ITL_PREFIX_CTRL_X, 24)) {
      return TL_ERROR;
    }

#if !defined ITL_WIN32
    /* Ctrl-Space is not a document tab. Prompt readers keep legacy decoding. */
    input_type = itl_g_full_screen && input_byte == 0
                     ? TL_KEY_TAB | TL_MOD_CTRL
                     : itl_esc_parse(input_byte);
#else
    input_type = itl_esc_parse(input_byte);
#endif
    itl_g_tty_plain_append_pending = false;
    bool is_auto_pair_kept         = false;
    bool is_plain_insert           = false;

    /* Only a key that reaches itl_le_key_handle directly can continue a kill,
       a yank, or a last-argument walk. */
    if (input_type == TL_KEY_CHAR ||
        (input_type & TL_MASK_KEY) == TL_KEY_PASTE_BEGIN ||
        (input_type & TL_MASK_KEY) == TL_KEY_HISTORY_SEARCH ||
        input_byte == 6 || itl_g_edit_mode == TL_EDIT_MODE_VI_COMMAND ||
        itl_g_edit_mode == TL_EDIT_MODE_VI_VISUAL || input_byte == 22)
    {
      itl_g_le_action = ITL_LE_ACTION_NONE;
    }

    if (itl_g_vi_block_insert_active &&
        itl_g_edit_mode == TL_EDIT_MODE_VI_INSERT)
    {
      int leaving_kind = input_type & TL_MASK_KEY;
      if (leaving_kind == TL_KEY_ENTER || leaving_kind == TL_KEY_EOF ||
          leaving_kind == TL_KEY_INTERRUPT || leaving_kind == TL_KEY_SUSPEND)
      {
        itl_undo_close_insert_run();
        itl_g_vi_is_recording_insert = false;
        itl_vi_block_insert_apply(le);
        itl_g_edit_mode = itl_g_vi_block_return_mode;
      }
    }

    if ((input_type & TL_MASK_KEY) == TL_KEY_PASTE_BEGIN) {
      /* A paste replaces the token wholesale, so the stale ghost is dropped. */
      itl_ghost_clear();
      itl_le_end_insertion_walk();
      itl_g_is_reading_paste = true;
      itl_le_read_paste(le);
      itl_g_is_reading_paste        = false;
      itl_g_tty_should_refresh_text = true;
    } else if ((itl_g_edit_mode == TL_EDIT_MODE_EMACS ||
                itl_g_edit_mode == TL_EDIT_MODE_VI_INSERT) &&
               (((input_type & TL_MASK_KEY) == TL_KEY_HISTORY_SEARCH &&
                 !itl_g_full_screen) ||
                input_byte == 6))
    {
      /* Ctrl-R and Ctrl-F both enable incremental search. Ctrl-F is caught by
         its raw byte so the right arrow, which also parses to TL_KEY_RIGHT,
         still moves the cursor. Once in search, ctrl-f and ctrl-r steer it
         forward and backward. */
      tl_status_code select_code  = TL_SUCCESS;
      int            after_search = itl_history_select(le, &select_code);
      /* Redraw the restored line first so the search view is cleared even when
         the terminating key submits or only moves the cursor. */
      itl_g_tty_should_refresh_text = true;
      itl_le_tty_refresh(le);
      if (select_code != TL_SUCCESS) {
        return itl_le_finish_input(le, select_code);
      }
      if (after_search != TL_KEY_UNKN) {
        code = itl_le_key_handle(le, after_search);
        if (code != TL_SUCCESS) {
          return itl_le_finish_input(le, code);
        }
      }
    } else if (itl_g_edit_mode == TL_EDIT_MODE_EMACS &&
               itl_key_is_shift_motion(input_type) &&
               !(((input_type & TL_MASK_KEY) == TL_KEY_RIGHT ||
                  (input_type & TL_MASK_KEY) == TL_KEY_END) &&
                 le->cursor_position == le->line->length &&
                 itl_g_ghost_len > 0))
    {
      /* A Shift-Right or Shift-End at the end of the line accepts the ghost
         below, as the key alone does, and opens no selection. */
      size_t anchor = le->cursor_position;

      itl_undo_close_insert_run();
      itl_emacs_selection_move(le, input_type);
      if (le->cursor_position != anchor) {
        code = itl_emacs_selection_loop(le, anchor);
      } else if (!itl_g_full_screen) {
        /* A Shift move that cannot move the caret, such as Shift-Up on a
           single row, acts as the key alone. */
        itl_ghost_clear();
        code = itl_le_key_handle(le, input_type & ~TL_MOD_SHIFT);
      } else {
        code = TL_SUCCESS;
      }
      if (code != TL_SUCCESS) {
        return itl_le_finish_input(le, code);
      }
    } else if (input_byte == 22 && itl_g_edit_mode == TL_EDIT_MODE_EMACS) {
      itl_ghost_clear();
      code = itl_emacs_multicursor_loop(le, NULL);
      if (code != TL_SUCCESS) {
        return itl_le_finish_input(le, code);
      }
    } else if (input_byte == 22 && itl_g_edit_mode == TL_EDIT_MODE_VI_COMMAND) {
      itl_ghost_clear();
      code = itl_vi_block_loop(le, itl_g_edit_mode);
      if (code != TL_SUCCESS) {
        return itl_le_finish_input(le, code);
      }
    } else if (itl_g_edit_mode == TL_EDIT_MODE_VI_COMMAND ||
               itl_g_edit_mode == TL_EDIT_MODE_VI_VISUAL)
    {
      itl_ghost_clear();
      code = itl_vi_command_dispatch(le, input_byte, input_type);
      if (code != TL_SUCCESS) {
        return itl_le_finish_input(le, code);
      }
    } else if (input_type != TL_KEY_CHAR) {
      /* Any non-character key edits or moves, so the stale ghost is dropped
         before the key runs. Tab and the arrow keys that accept the ghost
         manage it themselves inside the handler. */
      bool   is_tab                 = (input_type & TL_MASK_KEY) == TL_KEY_TAB;
      size_t line_length_before_key = le->line->length;
      itl_undo_close_insert_run();
      bool accepts_ghost = ((input_type & TL_MASK_KEY) == TL_KEY_RIGHT ||
                            (input_type & TL_MASK_KEY) == TL_KEY_END) &&
                           le->cursor_position == le->line->length &&
                           itl_g_ghost_len > 0;
      if (!is_tab && !accepts_ghost) {
        itl_ghost_clear();
      }
      /* A backspace erases before the inserted closers, so they stay counted.
         Between an empty pair it deletes both halves. */
      is_auto_pair_kept = (input_type & TL_MASK_KEY) == TL_KEY_BACKSPACE;
      if (input_type == TL_KEY_BACKSPACE && itl_le_auto_pair_erase(le)) {
        itl_g_le_action               = ITL_LE_ACTION_NONE;
        itl_g_last_control            = input_type;
        itl_g_tty_should_refresh_text = true;
        code                          = TL_SUCCESS;
      } else {
        code = itl_le_key_handle(le, input_type);
      }
      if (code != TL_SUCCESS) {
        return itl_le_finish_input(le, code);
      }
      /* After tab or a word-wise accept grew the line, offer a fresh ghost for
         the rest of the suggestion. */
      bool is_word_accept =
          accepts_ghost && (input_type & (TL_MOD_CTRL | TL_MOD_ALT)) != 0;
      if ((is_tab || is_word_accept) &&
          le->line->length > line_length_before_key)
      {
        itl_ghost_update(le);
      }
    } else if (itl_le_auto_pair_type(le, input_byte)) {
      is_auto_pair_kept = true;
      itl_le_end_insertion_walk();
      itl_g_tty_should_refresh_text = true;
      itl_ghost_update(le);
    } else {
      is_auto_pair_kept = true;
      itl_le_end_insertion_walk();
      itl_utf8_t appended_character  = itl_utf8_parse(input_byte);
      itl_g_tty_plain_append_pending = le->cursor_position == le->line->length;
      itl_g_tty_plain_append_width   = itl_char_line_width(appended_character);
      if (itl_le_insert(le, appended_character) && le->cursor_position > 0) {
        itl_g_tty_plain_append_width =
            itl_line_char_width(le->line->chars, le->cursor_position - 1);
      }
      itl_g_tty_should_refresh_text = true;
      /* Recompute the ghost for the token the new character extended. */
      itl_ghost_update(le);
      is_plain_insert = true;
    }

    if (!is_auto_pair_kept) {
      itl_g_auto_pair_count = 0;
    }

    ITL_TRACELN("strlen: %zu, hist index: %zu\n", le->line->length,
                le->history_selected_index);

    if (is_plain_insert && itl_input_is_pending()) {
      itl_g_tty_did_skip_frame       = true;
      itl_g_tty_plain_append_pending = false;
      itl_g_serialized_line_ready    = false;
      continue;
    }
    if (itl_g_tty_did_skip_frame) itl_le_prepare_full_frame();
    itl_le_tty_refresh(le);
  }

  ITL_UNREACHABLE();
}

TL_DEF void
tl_set_predefined_input(const char *str)
{
  TL_ASSERT(itl_g_is_active && "tl_init() should be called");
  itl_string_shrink(&itl_g_line_buffer);
  ITL_STRING_FROM_CSTR(&itl_g_line_buffer, str);
}

TL_DEF void
tl_set_predefined_line(size_t line_number)
{
  itl_g_predefined_line = line_number;
}

TL_DEF tl_status_code
tl_get_character(char *char_buffer, size_t char_buffer_size, const char *prompt)
{
  itl_le_t *le         = &itl_g_le;
  uint8_t   input_byte = 0;
  int       input_type = TL_KEY_UNKN;

  TL_ASSERT(itl_g_is_active && "tl_init() should be called");
  TL_ASSERT(
      char_buffer_size > 1 &&
      "Size should be enough at least for one byte and a null terminator");
  TL_ASSERT(char_buffer_size <= sizeof(char) * 5 &&
            "Size should be less or equal to size of 4 characters with a null "
            "terminator.");
  TL_ASSERT(char_buffer != NULL);

  /* Clear leftover predefined input so a single character is read fresh. */
  if (itl_g_line_buffer.length != 0) {
    itl_string_clear(&itl_g_line_buffer);
  }
  itl_le_init(le, &itl_g_line_buffer, char_buffer, char_buffer_size, prompt);

  itl_le_tty_refresh(le);
  ITL_TRY_READ_BYTE(&input_byte, return TL_ERROR);

  input_type = itl_esc_parse(input_byte);
  if (input_type != TL_KEY_CHAR) {
    itl_g_last_control = input_type;
    return TL_PRESSED_CONTROL_SEQUENCE;
  }

  if (!itl_le_insert(le, itl_utf8_parse(input_byte))) return TL_ERROR_SIZE;
  itl_g_tty_should_refresh_text = true;
  itl_le_tty_refresh(le);
  ITL_TRY(itl_string_to_cstr(le->line, char_buffer, char_buffer_size) ==
              TL_SUCCESS,
          return TL_ERROR_SIZE);
  itl_le_clear_line(le);

  return TL_SUCCESS;
}

TL_DEF tl_status_code
tl_history_load(const char *file_path)
{
  tl_status_code status = itl_history_load_from_file(file_path);

  if (status != TL_SUCCESS) return status;
  if (!itl_history_ensure_read_buffer()) {
    int history_errno = errno == ENOENT ? ENOENT : EIO;
    itl_history_offsets_reset();
    itl_g_last_history_event_number = 0;
    itl_g_history_file_size         = 0;
    itl_g_history_ends_with_newline = true;
    itl_g_history_file_is_bad       = history_errno != ENOENT;
    itl_g_history_file_errno        = history_errno;
    errno                           = history_errno;
    return TL_ERROR;
  }

  return TL_SUCCESS;
}

TL_DEF void
tl_set_history_enabled(bool enabled)
{
  itl_g_history_enabled = enabled;
}

TL_DEF void
tl_set_history_limit(size_t entry_count)
{
  size_t removed_count;

  if (entry_count > TL_HISTORY_MAX_SIZE) entry_count = TL_HISTORY_MAX_SIZE;
  if (entry_count == itl_g_history_limit) return;

  itl_g_history_limit = entry_count;
  if (itl_g_history_count <= entry_count) return;

  removed_count = itl_g_history_count - entry_count;
  itl_g_history_head =
      (itl_g_history_head + removed_count) % (TL_HISTORY_MAX_SIZE);
  itl_g_history_count = entry_count;
}

TL_DEF tl_status_code
tl_history_dump(const char *file_path)
{
  return itl_history_dump_to_file(file_path);
}

TL_DEF size_t
tl_utf8_strlen(const char *utf8_str)
{
  return tl_utf8_strnlen(utf8_str, (size_t) -1);
}

TL_DEF size_t
tl_utf8_strnlen(const char *utf8_str, size_t byte_count)
{
  size_t len = 0;
  while (byte_count > 0 && *utf8_str != '\0') {
    /* The byte is read as unsigned before the mask, since a signed char sign
       extends a continuation byte such as 0x8E and a codegen that keeps the
       comparison narrow then misreads it as a lead byte, which miscounts a
       multibyte string. */
    if (((unsigned char) *utf8_str & 0xC0) != 0x80) {
      len += 1;
    }
    utf8_str += 1;
    byte_count -= 1;
  }
  return len;
}

TL_DEF tl_status_code
tl_emit_newlines(const char *char_buffer)
{
  size_t i, newlines_to_emit;

  (void) char_buffer;

  /* Move below the whole rendered input using the visual extent recorded by the
     last refresh, which already accounts for wrapping, wide glyphs, and
     embedded newlines. The cursor row is 1-based, so this stays at least 1. */
  newlines_to_emit = itl_g_le_prev_total_rows - (itl_g_le_prev_cursor_row - 1);

  for (i = 0; i < newlines_to_emit; ++i) {
    ITL_TRY(itl_tty_write(ITL_LF, ITL_LF_LEN) != -1, return TL_ERROR);
  }

  return TL_SUCCESS;
}

#if defined ITL_WIN32_DISABLED_WARNINGS
#undef _CRT_SECURE_NO_WARNINGS
#endif /* ITL_WIN32_DISABLED_WARNINGS */

#endif /* TOILETLINE_IMPLEMENTATION */

#if defined __cplusplus
}
#endif

/*
 * Later work, not soon.
 *  - Use Windows' console API instead of terminal sequences on Windows.
 */
