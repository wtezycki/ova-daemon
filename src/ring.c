#include "ring.h"

size_t ova_ring_size(uint32_t capacity)
{
    return sizeof(struct ova_ring) + capacity * sizeof(float);
}

void ova_ring_init(struct ova_ring *ring, uint32_t capacity)
{
    ring->version = OVA_RING_VERSION;
    ring->sample_rate = OVA_SAMPLE_RATE;
    ring->capacity = capacity;
    ring->state = OVA_RING_RUNNING;
    ring->magic = OVA_RING_MAGIC; /* last: now the ring is ready to use */
}

void ova_ring_write(struct ova_ring *ring, const float *samples, size_t count)
{
    uint64_t pos = ring->write_pos;

    for (size_t i = 0; i < count; i++)
        ring->samples[(pos + i) % ring->capacity] = samples[i];

    /* Only now, when the samples are in place, tell the readers about them. */
    ring->write_pos = pos + count;
}

int ova_ring_reader_init(struct ova_ring_reader *reader,
                         const struct ova_ring *ring, size_t memory_size)
{
    uint64_t written;

    if (memory_size < sizeof(struct ova_ring))
        return -1;
    if (ring->magic != OVA_RING_MAGIC || ring->version != OVA_RING_VERSION)
        return -1;
    if (ring->capacity == 0 || memory_size < ova_ring_size(ring->capacity))
        return -1;

    reader->ring = ring;
    reader->lost = 0;

    /* Start at the oldest sample that is still in the ring. */
    written = ring->write_pos;
    if (written > ring->capacity)
        reader->pos = written - ring->capacity;
    else
        reader->pos = 0;
    return 0;
}

size_t ova_ring_read(struct ova_ring_reader *reader, float *out, size_t max)
{
    const struct ova_ring *ring = reader->ring;
    uint64_t waiting = ring->write_pos - reader->pos;

    /* More samples than the ring can hold: the oldest are already gone. */
    if (waiting > ring->capacity) {
        uint64_t gone = waiting - ring->capacity;

        reader->lost += gone;
        reader->pos += gone;
        waiting = ring->capacity;
    }

    if (waiting > max)
        waiting = max;
    for (size_t i = 0; i < waiting; i++)
        out[i] = ring->samples[(reader->pos + i) % ring->capacity];

    reader->pos += waiting;
    return waiting;
}
