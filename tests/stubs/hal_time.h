/* tests/stubs/hal_time.h — минимальный интерфейс времени для хостовых тестов. */
#ifndef PROSHIVKAOS_TEST_HAL_TIME_H
#define PROSHIVKAOS_TEST_HAL_TIME_H

#include <stdint.h>

uint64_t hal_time_ms(void);
uint64_t hal_time_us(void);
void     hal_time_delay_ms(uint32_t ms);
void     hal_time_rtc(int *year, int *month, int *day,
                      int *hour, int *min, int *sec);

#endif /* PROSHIVKAOS_TEST_HAL_TIME_H */
