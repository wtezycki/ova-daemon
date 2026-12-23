#include <pipewire/pipewire.h>

struct ova_ring;

int capture_run(struct pw_main_loop *loop, struct ova_ring *mic,
                struct ova_ring *monitor);
