#include "ring.h"

#define OVA_SHM_MIC     "/ova-mic"
#define OVA_SHM_MONITOR "/ova-monitor"

struct ova_ring *ova_shm_create(const char *name);

void ova_shm_remove(const char *name, struct ova_ring *ring);
