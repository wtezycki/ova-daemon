/* Both only log a warning on failure: the daemon also works without them. */
void rt_lock_memory(void);

/* Gives SCHED_FIFO to the calling thread. */
void rt_raise_priority(void);
