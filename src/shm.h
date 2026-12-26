#include "ring.h"

#define OVA_SHM_MIC     "/ova-mic"
#define OVA_SHM_MONITOR "/ova-monitor"

struct ova_ring *ova_shm_create(const char *name);

const struct ova_ring *ova_shm_open(const char *name, size_t *size);

void ova_shm_remove(const char *name, struct ova_ring *ring);
