#ifndef OVA_RING_H
#define OVA_RING_H

/* Ring buffer for one audio stream: the daemon writes, other programs read. */

#include <stdatomic.h>
#include <stddef.h>
#include <stdint.h>

#define OVA_RING_MAGIC    0x5241564fu /* "OVAR": this memory is a ring */
#define OVA_RING_VERSION  1
#define OVA_SAMPLE_RATE   16000
#define OVA_RING_CAPACITY (30 * OVA_SAMPLE_RATE) /* 30 seconds */

#define OVA_RING_RUNNING 1
#define OVA_RING_STOPPED 2

/*
 * This is the exact layout of the shared memory. Python reads it too, so
 * change OVA_RING_VERSION whenever you change the fields.
 *
 * _Atomic marks fields that one process changes while another reads them.
 */
struct ova_ring {
    _Atomic uint32_t magic;
    uint32_t version;
    uint32_t sample_rate;
    uint32_t capacity;            /* how many samples fit */
    _Atomic uint32_t state;       /* RUNNING or STOPPED */
    _Atomic uint32_t futex_word;  /* not used yet: wakes up readers */
    _Atomic uint64_t start_ns;    /* not used yet: time of the first sample */
    _Atomic uint64_t reserve_pos; /* not used yet: detects late overwrites */
    _Atomic uint64_t write_pos;   /* how many samples were written so far */
    uint8_t unused[16];           /* makes the header 64 bytes */
    float samples[];              /* sample number n is in samples[n % capacity] */
};

struct ova_ring_reader {
    const struct ova_ring *ring;
    uint64_t pos;  /* number of the next sample to read */
    uint64_t lost; /* how many samples we were too slow to read */
};

/* How many bytes a ring needs. */
size_t ova_ring_size(uint32_t capacity);

/* Prepare an empty ring. The memory must be zeroed. */
void ova_ring_init(struct ova_ring *ring, uint32_t capacity);

/* Add samples. Overwrites the oldest ones when the ring is full. */
void ova_ring_write(struct ova_ring *ring, const float *samples, size_t count);

/* Start reading. Returns -1 if this memory is not a valid ring. */
int ova_ring_reader_init(struct ova_ring_reader *reader,
                         const struct ova_ring *ring, size_t memory_size);

/* Copy at most `max` new samples to `out`. Returns how many were copied. */
size_t ova_ring_read(struct ova_ring_reader *reader, float *out, size_t max);

#endif
