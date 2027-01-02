#include "shm.h"
#include "futex.h"
#include "log.h"

#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

struct ova_ring *ova_shm_create(const char *name)
{
    size_t size = ova_ring_size(OVA_RING_CAPACITY);

    shm_unlink(name);

    int fd = shm_open(name, O_CREAT | O_EXCL | O_RDWR, 0600);
    if (fd < 0) {
        log_err("shm_open %s: %s", name, strerror(errno));
        return NULL;
    }

    if (ftruncate(fd, size) < 0) {
        log_err("ftruncate %s: %s", name, strerror(errno));
        return NULL;
    }

    void *memory = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (memory == MAP_FAILED) {
        log_err("mmap %s: %s", name, strerror(errno));
        return NULL;
    }
    close(fd);

    struct ova_ring *ring = memory;
    memset(memory, 0, size);
    ova_ring_init(ring, OVA_RING_CAPACITY);

    log_info("created %s", name);
    return ring;
}

const struct ova_ring *ova_shm_open(const char *name, size_t *size)
{
    int fd = shm_open(name, O_RDONLY, 0);
    if (fd < 0) {
        if (errno == ENOENT)
            log_err("%s does not exist, is ova-daemon running?", name);
        else
            log_err("shm_open %s: %s", name, strerror(errno));
        return NULL;
    }

    struct stat info;
    if (fstat(fd, &info) < 0) {
        log_err("fstat %s: %s", name, strerror(errno));
        close(fd);
        return NULL;
    }

    void *memory = mmap(NULL, info.st_size, PROT_READ, MAP_SHARED, fd, 0);
    close(fd);
    if (memory == MAP_FAILED) {
        log_err("mmap %s: %s", name, strerror(errno));
        return NULL;
    }

    *size = info.st_size;
    return memory;
}

void ova_shm_remove(const char *name, struct ova_ring *ring)
{
    ring->state = OVA_RING_STOPPED;
    ova_futex_wake(&ring->futex_word);
    shm_unlink(name);
    log_info("removed %s", name);
}
