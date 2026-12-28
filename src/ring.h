#include <stdatomic.h>
#include <stddef.h>
#include <stdint.h>

#define OVA_RING_MAGIC    0x5241564fu /* "OVAR" */
#define OVA_RING_VERSION  1
#define OVA_SAMPLE_RATE   16000
#define OVA_RING_CAPACITY (30 * OVA_SAMPLE_RATE)

#define OVA_RING_RUNNING 1
#define OVA_RING_STOPPED 2

struct ova_ring {
    _Atomic uint32_t magic;
    uint32_t version;
    uint32_t sample_rate;
    uint32_t capacity;
    _Atomic uint32_t state;
    _Atomic uint32_t futex_word;
    _Atomic uint64_t start_ns;
    _Atomic uint64_t reserve_pos;
    _Atomic uint64_t write_pos;
    uint8_t unused[16];
    _Atomic float samples[];
};

struct ova_ring_reader {
    const struct ova_ring *ring;
    uint64_t pos;
    uint64_t lost;
};

size_t ova_ring_size(uint32_t capacity);

void ova_ring_init(struct ova_ring *ring, uint32_t capacity);

void ova_ring_write(struct ova_ring *ring, const float *samples, size_t count);

int ova_ring_reader_init(struct ova_ring_reader *reader,
                         const struct ova_ring *ring, size_t memory_size);

size_t ova_ring_read(struct ova_ring_reader *reader, float *out, size_t max);
