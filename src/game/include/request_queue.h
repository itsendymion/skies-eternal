/*
 * The file request queue ("fpauto") on the host: file_request_queue_read and file_request_queue_read_with_callback queue a
 * read, file_request_pump_queue pumps the queue (file_request_queue) through the file loader
 * (loader.h), file_request_step steps one request, file_request_cancel_owner cancels an owner and
 * file_request_take_result takes its result.
 *
 * Retail allocates the owner as 8 bytes plus its path and a request as 0x34 bytes,
 * and each unit describes them with its own struct: some with pointers, some with
 * padding at retail offsets. Both are private to these units (callers only hold the
 * owner and pass it back), so the host gives them one layout with real pointers and
 * allocates them at host size. A request's output slot is where the loader stores
 * the buffer it read into (SkiesLoader.result).
 *
 * The owner goes out to callers as a handle: its guest address (guest.h) in the
 * pointer-typed return value. Callers keep it in 4-byte slots as often as in pointer
 * fields and only pass it back (file_request_take_result, file_request_cancel_owner, file_request_is_complete), so a 32-bit
 * value suits both, and the queue converts it back to the owner.
 */

#ifndef SKIES_OVERRIDE_REQUEST_QUEUE_H
#define SKIES_OVERRIDE_REQUEST_QUEUE_H

#include "loader.h"
#include "guest.h"

typedef struct RequestOwner {
    char *path_00;   /* the path, stored right after the owner */
    void *buffer_04; /* the data once the read completes; file_request_take_result returns it */
} RequestOwner;

typedef struct RequestResult {
    void *handle_00;
    void *buffer_04;
    s32 size_08;
} RequestResult;

typedef void (*RequestCallback)(void *context, RequestResult *result);

typedef struct Request {
    u32 field_00;
    SkiesLoader *entry_04;     /* the open file */
    void *buffer_08;           /* the loader's output slot */
    void *owned_0C;            /* set: the request owns buffer_08 */
    s32 result_10;             /* bytes read, or -1 */
    s32 state_14;              /* 0 start, 2 reading, 4 done */
    void *data_18;
    s32 size_1C;
    s32 cancelled_20;
    RequestOwner *owner_24;
    RequestCallback callback_28;
    void *context_2C;
    struct Request *next_30;
} Request;

extern Request *file_request_queue;

static inline void *request_handle(RequestOwner *owner)
{
    return (void *)(__UINTPTR_TYPE__)GUEST(owner);
}

static inline RequestOwner *request_owner(const void *handle)
{
    return (RequestOwner *)HOST((GuestPtr)(__UINTPTR_TYPE__)handle);
}

#endif
