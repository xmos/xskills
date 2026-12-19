#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <xcore/channel.h>
#include <xcore/channel_streaming.h>
#include <xcore/hwtimer.h>

enum { BLOCKS = 4, WORDS_PER_BLOCK = 16 };
static uint32_t buffers[2][WORDS_PER_BLOCK];

void produce(chanend_t ready)
{
    unsigned slot = 0;
    for (unsigned block = 0; block < BLOCKS; ++block) {
        for (unsigned word = 0; word < WORDS_PER_BLOCK; ++word) {
            buffers[slot][word] = block * WORDS_PER_BLOCK + word;
        }
        asm volatile("" ::: "memory");
        chan_out_word(ready, slot);
        asm volatile("" ::: "memory");
        // The previous slot, not the one just handed over, is free.
        slot ^= 1;
    }
}

void send_blocks(chanend_t ready, chanend_t data)
{
    for (unsigned block = 0; block < BLOCKS; ++block) {
        const unsigned slot = chan_in_word(ready);
        asm volatile("" ::: "memory");
        s_chan_out_buf_word(data, buffers[slot], WORDS_PER_BLOCK);
        asm volatile("" ::: "memory");
        // Accept another slot only when this one is no longer needed.
    }
}

void receive_blocks(chanend_t data)
{
    hwtimer_t timer = hwtimer_alloc();
    for (unsigned block = 0; block < BLOCKS; ++block) {
        // Hold off the sender so the example exercises backpressure.
        hwtimer_delay(timer, 1000);
        for (unsigned word = 0; word < WORDS_PER_BLOCK; ++word) {
            const uint32_t value = s_chan_in_word(data);
            assert(value == block * WORDS_PER_BLOCK + word);
        }
    }
    hwtimer_free(timer);
    printf("Received %u blocks\n", (unsigned)BLOCKS);
}
