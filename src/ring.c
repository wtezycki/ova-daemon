#include "ring.h"
#include "futex.h"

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
    ring->magic = OVA_RING_MAGIC; /* last: the header is ready */
}

void ova_ring_write(struct ova_ring *ring, const float *samples, size_t count)
{
    uint64_t pos = ring->write_pos;

    ring->reserve_pos = pos + count;

    for (size_t i = 0; i < count; i++) {
        uint64_t slot = (pos + i) % ring->capacity;
        ring->samples[slot] = samples[i];
    }

    ring->write_pos = pos + count;
    ova_futex_wake(&ring->futex_word);
}

int ova_ring_reader_init(struct ova_ring_reader *reader,
                         const struct ova_ring *ring, size_t memory_size)
{
    if (memory_size < sizeof(struct ova_ring))
        return -1;
    if (ring->magic != OVA_RING_MAGIC)
        return -1;
    if (ring->version != OVA_RING_VERSION)
        return -1;
    if (ring->capacity == 0)
        return -1;
    if (memory_size < ova_ring_size(ring->capacity))
        return -1;

    reader->ring = ring;
    reader->pos = 0;
    reader->lost = 0;

    uint64_t written = ring->write_pos;
    if (written > ring->capacity)
        reader->pos = written - ring->capacity;

    return 0;
}

static int is_overwritten(const struct ova_ring *ring, uint64_t pos)
{
    return ring->reserve_pos > pos + ring->capacity;
}

size_t ova_ring_read(struct ova_ring_reader *reader, float *out, size_t max)
{
    const struct ova_ring *ring = reader->ring;
    size_t count = 0;

    while (is_overwritten(ring, reader->pos)) {
        reader->pos++;
        reader->lost++;
    }

    while (count < max && reader->pos < ring->write_pos) {
        uint64_t slot = reader->pos % ring->capacity;
        float sample = ring->samples[slot];

        if (is_overwritten(ring, reader->pos))
            break;

        out[count] = sample;
        count++;
        reader->pos++;
    }
    return count;
}
