#include "future_combinators.h"
#include <stdlib.h>

#include "future.h"
#include "waker.h"

static FutureState then_future_poll(Future* base, Mio* mio, Waker waker) {
    ThenFuture* self = (ThenFuture*)base;

    if (!self->fut1_completed) {
        FutureState status1 = self->fut1->progress(self->fut1, mio, waker);
        if (status1 == FUTURE_PENDING) {
            return FUTURE_PENDING;
        } else if (status1 == FUTURE_FAILURE) {
            self->base.errcode = THEN_FUTURE_ERR_FUT1_FAILED;
            return FUTURE_FAILURE;
        }
        
        // First future completed successfully, set up second future.
        self->fut2->arg = self->fut1->ok;
        self->fut1_completed = true;
    }
    
    // Poll the second future.
    FutureState status2 = self->fut2->progress(self->fut2, mio, waker);
    if (status2 == FUTURE_FAILURE) {
        self->base.errcode = THEN_FUTURE_ERR_FUT2_FAILED;
    }

    self->base.ok = self->fut2->ok;
    return status2;
}

ThenFuture future_then(Future* fut1, Future* fut2) {
    return (ThenFuture) {
        .base = future_create(then_future_poll),
        .fut1 = fut1,
        .fut2 = fut2,
        .fut1_completed = false
    };
}

static FutureState join_future_progress(Future* base_fut, Mio* mio, Waker waker) {
    JoinFuture* self = (JoinFuture*)base_fut;

    // Progress fut1 if it is still pending.
    if (self->fut1_completed == FUTURE_PENDING) {
        Waker waker1 = { .executor = waker.executor, .future = self->fut1 };
        self->fut1_completed = self->fut1->progress(self->fut1, mio, waker1);

        // Store the result of fut1.
        if (self->fut1_completed == FUTURE_COMPLETED) {
            self->result.fut1.ok = self->fut1->ok;
        } else if (self->fut1_completed == FUTURE_FAILURE) {
            self->result.fut1.errcode = self->fut1->errcode;
        }
    }

    // Progress fut2 if it is still pending.
    if (self->fut2_completed == FUTURE_PENDING) {
        Waker waker2 = { .executor = waker.executor, .future = self->fut2 };
        self->fut2_completed = self->fut2->progress(self->fut2, mio, waker2);

        // Store the result of fut2.
        if (self->fut2_completed == FUTURE_COMPLETED) {
            self->result.fut2.ok = self->fut2->ok;
        } else if (self->fut2_completed == FUTURE_FAILURE) {
            self->result.fut2.errcode = self->fut2->errcode;
        }
    }

    // If both futures have completed, determine the final state.
    if (self->fut1_completed != FUTURE_PENDING && self->fut2_completed != FUTURE_PENDING) {
        return (self->fut1_completed == FUTURE_FAILURE || self->fut2_completed == FUTURE_FAILURE)
            ? FUTURE_FAILURE
            : FUTURE_COMPLETED;
    }

    // If at least one future is still pending, schedule another wake-up.
    waker_wake(&waker);
    return FUTURE_PENDING;
}

JoinFuture future_join(Future* fut1, Future* fut2) {
    return (JoinFuture){
        .base = future_create(join_future_progress),
        .fut1 = fut1,
        .fut2 = fut2,
        .fut1_completed = FUTURE_PENDING,
        .fut2_completed = FUTURE_PENDING,
        .result = {
            .fut1 = { .errcode = 0, .ok = NULL },
            .fut2 = { .errcode = 0, .ok = NULL }
        }
    };
}

static FutureState select_future_progress(Future* base_fut, Mio* mio, Waker waker) {
    SelectFuture* self = (SelectFuture*)base_fut;

    // Check which future completes first.
    if (self->which_completed == SELECT_COMPLETED_NONE) {
        Waker waker1 = { .executor = waker.executor, .future = self->fut1 };
        FutureState state1 = self->fut1->progress(self->fut1, mio, waker1);

        if (state1 == FUTURE_COMPLETED) {
            self->which_completed = SELECT_COMPLETED_FUT1;
            return FUTURE_COMPLETED;
        } else if (state1 == FUTURE_FAILURE) {
            self->which_completed = SELECT_FAILED_FUT1;
        }

        Waker waker2 = { .executor = waker.executor, .future = self->fut2 };
        FutureState state2 = self->fut2->progress(self->fut2, mio, waker2);

        if (state2 == FUTURE_COMPLETED) {
            self->which_completed = SELECT_COMPLETED_FUT2;
            return FUTURE_COMPLETED;
        } else if (state2 == FUTURE_FAILURE) {
            if (self->which_completed == SELECT_FAILED_FUT1) {
                self->which_completed = SELECT_FAILED_BOTH;
                return FUTURE_FAILURE;
            }
            self->which_completed = SELECT_FAILED_FUT2;
        }

        // If neither future has completed yet, schedule another wake-up.
        waker_wake(&waker);
    }

    return FUTURE_PENDING;
}

SelectFuture future_select(Future* fut1, Future* fut2) {
    return (SelectFuture){
        .base = future_create(select_future_progress),
        .fut1 = fut1,
        .fut2 = fut2,
        .which_completed = SELECT_COMPLETED_NONE
    };
}
