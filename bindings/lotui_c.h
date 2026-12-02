#ifndef LOTUI_C_H
#define LOTUI_C_H

#include <stdint.h>

#if defined(_WIN32)
#if defined(LOTUI_C_BUILD)
#define LOTUI_C_API __declspec(dllexport)
#else
#define LOTUI_C_API __declspec(dllimport)
#endif
#define LOTUI_C_CALL __cdecl
#else
#define LOTUI_C_API
#define LOTUI_C_CALL
#endif

#ifdef __cplusplus
extern "C" {
#endif

#define LOTUI_C_ABI_VERSION 1u

typedef struct LotUIWindow LotUIWindow;

typedef int32_t LotUIStatus;
enum {
    LOTUI_OK = 0,
    LOTUI_NO_EVENT = 1,
    LOTUI_INVALID_ARGUMENT = -1,
    LOTUI_INVALID_STATE = -2,
    LOTUI_WRONG_THREAD = -3,
    LOTUI_RUNTIME_ERROR = -4
};

enum {
    LOTUI_LAYOUT_ROW = 1,
    LOTUI_LAYOUT_COLUMN = 2
};

enum {
    LOTUI_EVENT_BUTTON_CLICKED = 1,
    LOTUI_EVENT_DIALOG_CLOSED = 2,
    LOTUI_EVENT_WINDOW_CLOSED = 3,
    LOTUI_EVENT_LOTML = 4
};

enum {
    LOTUI_DIALOG_ACCEPTED = 1,
    LOTUI_DIALOG_CANCELLED = 2,
    LOTUI_DIALOG_DISMISSED = 3
};

typedef struct LotUIEvent {
    uint32_t type;
    uint32_t id;
    uint32_t result;
} LotUIEvent;

LOTUI_C_API uint32_t LOTUI_C_CALL lotui_abi_version(void);
/* Borrowed error text, valid until the next status-returning call on this thread. */
LOTUI_C_API const char* LOTUI_C_CALL lotui_last_error(void);

/* One live window per process. Call window APIs on the thread that created it.
   Strings are NUL-terminated UTF-8 and copied during the call.
   Window dimensions are in logical pixels.
   font_path is an absolute path to a TrueType or OpenType font. */
LOTUI_C_API LotUIStatus LOTUI_C_CALL lotui_window_create(
    const char* title, int32_t width, int32_t height, const char* font_path,
    LotUIWindow** out_window);
LOTUI_C_API LotUIStatus LOTUI_C_CALL lotui_window_show(LotUIWindow* window);
/* Pumps native input and renders a frame. Drain events after stepping. */
LOTUI_C_API LotUIStatus LOTUI_C_CALL lotui_window_step(LotUIWindow* window);
LOTUI_C_API LotUIStatus LOTUI_C_CALL lotui_window_poll_event(
    LotUIWindow* window, LotUIEvent* out_event);
/* Requests close and queues WINDOW_CLOSED. Destroy releases the native window. */
LOTUI_C_API LotUIStatus LOTUI_C_CALL lotui_window_close(LotUIWindow* window);
LOTUI_C_API LotUIStatus LOTUI_C_CALL lotui_window_destroy(LotUIWindow* window);

/* A parent ID of 0 targets the root column. Widget IDs are nonzero and
   unique within the window. Nested parents must be rows or columns. */
LOTUI_C_API LotUIStatus LOTUI_C_CALL lotui_layout_add(
    LotUIWindow* window, uint32_t parent_id, uint32_t id, uint32_t orientation);
LOTUI_C_API LotUIStatus LOTUI_C_CALL lotui_label_add(
    LotUIWindow* window, uint32_t parent_id, uint32_t id, const char* text);
LOTUI_C_API LotUIStatus LOTUI_C_CALL lotui_button_add(
    LotUIWindow* window, uint32_t parent_id, uint32_t id, const char* text);
LOTUI_C_API LotUIStatus LOTUI_C_CALL lotui_widget_set_text(
    LotUIWindow* window, uint32_t id, const char* text);
LOTUI_C_API LotUIStatus LOTUI_C_CALL lotui_button_set_enabled(
    LotUIWindow* window, uint32_t id, uint32_t enabled);

/* The nonzero dialog ID is echoed in DIALOG_CLOSED. Only one modal is active
   at a time. Escape cancels and programmatic close dismisses it. */
LOTUI_C_API LotUIStatus LOTUI_C_CALL lotui_dialog_show(
    LotUIWindow* window, uint32_t id, const char* title, const char* message,
    const char* accept_text, const char* cancel_text);
LOTUI_C_API LotUIStatus LOTUI_C_CALL lotui_dialog_close(LotUIWindow* window);

/* Register named LotML events, then load one layout before showing an empty
   window. Events are queued as LOTUI_EVENT_LOTML with the supplied ID. A
   failed load leaves the window empty and can be retried. */
LOTUI_C_API LotUIStatus LOTUI_C_CALL lotui_lotml_bind_event(
    LotUIWindow* window, const char* name, uint32_t event_id);
LOTUI_C_API LotUIStatus LOTUI_C_CALL lotui_lotml_load(
    LotUIWindow* window, const char* absolute_path);
/* Update a Label or text Button identified by its LotML id. */
LOTUI_C_API LotUIStatus LOTUI_C_CALL lotui_lotml_set_text(
    LotUIWindow* window, const char* widget_id, const char* text);

#ifdef __cplusplus
}
#endif

#endif
