/* tests/stubs/hal.h — минимальный HAL для автономных хостовых тестов. */
#ifndef PROSHIVKAOS_TEST_HAL_H
#define PROSHIVKAOS_TEST_HAL_H

#include <stddef.h>
#include <stdint.h>

#define PROSHIVKAOS_VERSION "0.12.0-test"

void hal_panic(const char *msg);

void  hal_mem_init(void);
void *hal_mem_alloc(size_t size);
void  hal_mem_free(void *ptr);
size_t hal_mem_used(void);
size_t hal_mem_total(void);

void hal_thread_yield(void);

const char *hal_arch_name(void);
const char *hal_cpu_name(void);
const char *hal_board_name(void);

#endif /* PROSHIVKAOS_TEST_HAL_H */
