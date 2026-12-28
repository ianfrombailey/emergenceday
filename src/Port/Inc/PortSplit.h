// draws shared by two threads in chunks: each chunk is recorded into a list, and the lists go into the ring in the chunks' order.
#pragma once
#if defined(__vita__)
#include "PortGfx.h"

namespace port::split {

struct Work {
    // draws one chunk. recorder 1 is the second thread, 2 the calling one: each has a context of its own, which starts from
    // nothing known. list null: straight into the ring, and what is used for the first time may be made
    void (*Draw)(void* of, uint32_t chunk, int recorder, gfx::DrawList* list);
    void* Of;
    uint32_t Count;
};
// the second thread starts on the chunks. what the caller draws meanwhile goes into the list given back and comes after them all.
// null when there is no second thread (EDAY_ONE_RECORDER=1): nothing was started
gfx::DrawList* Begin(const Work& work);
// hands in the chunks that are done, where it costs nothing: between two draws of the caller
void Poll();
// draws what is left with the second thread, and hands all in
void End();

}
#endif
