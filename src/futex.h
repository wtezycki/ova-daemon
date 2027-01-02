#include <stdint.h>

void ova_futex_wake(_Atomic uint32_t *counter);

void ova_futex_wait(const _Atomic uint32_t *counter, uint32_t old_value);
