# Прикладной API proshivkaOS (`include/app_api.h`)

`app_api.h` — публичный, самодостаточный заголовок SDK/ABI для сторонних программ в **proshivkaOS**. Он зависит только от стандартных freestanding-заголовков компилятора (`<stdint.h>`, `<stddef.h>`) и не требует внутренних заголовков ядра (`hal.h`, `ramfs.h`, `hal_gfx.h`).

## Режимы использования

1. **Программы под встроенный компилятор `cc` / `c++` / пакеты `.ppkg`**:
   подключают `#include "app_api.h"` (или `#include <iostream>` в C++), определяют `int main(int argc, char **argv)` или `void app_main(void)` и компилируются в архитектурно-независимый байткод `.pbin`.
2. **Встроенные программы в составе ядра**:
   регистрируются через `app_register("name", "desc", fn)` (`app_registry.h`) и используют глобальную таблицу `pos_api_get()`.
3. **Автономные сторонние модули (`POS_APP_STANDALONE`)**:
   при компиляции отдельно от ядра с `-DPOS_APP_STANDALONE` (и при необходимости `-DPOS_APP_HAS_ARGS`) заголовок генерирует точку входа:
   ```c
   int pos_app_entry(const pos_api_t *api, int argc, char **argv);
   ```
   которая проверяет размер `pos_api_t` (`api->size >= sizeof(pos_api_t)`), сохраняет таблицу вызовов и запускает `app_main_args(argc, argv)` или `app_main()`.

## Справочник функций (`POS_API_VERSION` 1.0+)

### Консоль и ввод
- `void app_print(const char *s)` — вывести строку.
- `void app_putc(char c)` — вывести символ.
- `char app_getc(void)` — прочитать символ (блокирующий вызов).
- `int app_getc_nb(void)` — неблокирующее чтение клавиши (`-1`, если буфер пуст; поддерживает спецклавиши `POS_KEY_UP`, `POS_KEY_DOWN`, `POS_KEY_LEFT`, `POS_KEY_RIGHT`, `POS_KEY_HOME`, `POS_KEY_END`, `POS_KEY_DEL`, `POS_KEY_PAGE_UP`, `POS_KEY_PAGE_DOWN`).
- `void app_clear(void)` — очистить экран консоли.
- `void app_goto(int row, int col)` — переместить курсор (0-based).
- `void app_set_color(uint8_t fg, uint8_t bg)` / `void app_reset_color(void)` — цвета палитры `POS_COLOR_*` (`0..15`).

### Память
- `void *app_alloc(size_t size)` — выделить память (bump-аллокатор, выравнивание 16 байт).
- `void app_free(void *ptr)` — освободить память. Сейчас это no-op: куча освобождение не поддерживает, память возвращается только при перезагрузке.
- `size_t app_mem_used(void)` / `size_t app_mem_total(void)` — статистика кучи в байтах (по умолчанию 4 МиБ).

### Время
- `uint64_t app_time_ms(void)` / `uint64_t app_time_us(void)` — монотонное время со старта.
- `void app_sleep_ms(uint32_t ms)` — пауза в миллисекундах.
- `void app_rtc(int *year, int *month, int *day, int *hour, int *min, int *sec)` — текущая дата/время.

### Файловая система (RamFS)
- `int app_fs_exists(const char *path)` — `1`, если путь существует.
- `int app_fs_is_dir(const char *path)` — `1`, если путь является каталогом.
- `long app_fs_size(const char *path)` — размер файла в байтах или `-1`.
- `long app_fs_read(const char *path, size_t off, void *buf, size_t len)` — чтение файла со смещения `off` (работает и для больших файлов с хвостом на диске).
- `int app_fs_write(const char *path, const void *data, size_t len)` — перезапись файла: `0` — успех, `-1` — нет файла/это каталог, `-2` — не помещается.
- `int app_fs_touch(const char *path)` / `int app_fs_mkdir(const char *path)` — создание файла / каталога (`0` = успех).
- `int app_fs_rm(const char *path)` — удаление файла или **пустой** директории (`-2` — директория не пуста). Рекурсивного удаления в API нет: непустой каталог удаляется командой `rm -f <путь>` в оболочке.
- `int app_fs_rename(const char *old_path, const char *new_path)` — переименование/перемещение.
- `size_t app_fs_list(const char *dir_path, pos_dirent_t *out, size_t max)` — список записей каталога.
- `void app_fs_space(uint32_t *free_bytes, uint32_t *total_bytes)` — свободное/общее место в пуле кластеров (без диска — `0/0`).

Ограничения RamFS:

| Параметр | Без диска | С диском (`disk.img`) |
|---|---|---|
| Размер файла | до 4 КиБ | до 64 МиБ + 4 КиБ |
| Число записей | 128 | 128 |
| Длина пути | 96 байт | 96 байт |
| Имя записи | 32 байта | 32 байта |

Файл до 4 КиБ целиком лежит в слоте RamFS; остальное («хвост») хранится кластерами по 1 МиБ в пуле диска.

### Система
- `uint32_t app_api_version(void)` — версия ABI (`0x00010000`).
- `void app_yield(void)` — уступить управление.
- `const char *app_os_version(void)` — версия ОС.
- `const char *app_arch_name(void)` — `"X86"`, `"X86_64"` или `"ARM64"`.
- `const char *app_cpu_name(void)` / `const char *app_board_name(void)` — модель CPU и платы.

### Графика и указатель (профили `gui` и `touch`)
В текстовом профиле `app_gfx_available()` возвращает `0`, а графические вызовы являются безопасными no-op.
- `int app_gfx_available(void)`, `int app_gfx_width(void)`, `int app_gfx_height(void)`
- `void app_gfx_clear(uint8_t color)`
- `void app_gfx_put_pixel(int x, int y, uint8_t color)`
- `void app_gfx_fill_rect(int x, int y, int w, int h, uint8_t color)`
- `void app_gfx_draw_rect(int x, int y, int w, int h, uint8_t color)`
- `void app_gfx_draw_string(int x, int y, const char *s, uint8_t fg, uint8_t bg)`
- `void app_gfx_present(void)`
- `int app_input_poll(pos_input_event_t *ev)` — события `POS_EV_KEY`, `POS_EV_POINTER_DOWN`, `POS_EV_POINTER_MOVE`, `POS_EV_POINTER_UP`.

## Встроенный компилятор C и C++ (`poscc`)

Поддерживается компиляция подмножества C и C++ прямо внутри ОС в байткод `.pbin`:

### Команды оболочки
- `cc <file.c> [-o out.pbin]` / `cc -r <file.c> [args...]` — компиляция C (для файлов `.cpp`, `.cc`, `.cxx`, `.C` режим C++ включается автоматически).
- `c++ <file.cpp> [-o out.pbin]` / `c++ -r <file.cpp> [args...]` (также алиасы `cxx` и `g++`) — принудительная компиляция в режиме C++.

### Программный интерфейс (`include/poscc.h`)
- `int poscc_compile_file(const char *src_path, const char *out_path)`
- `int poscxx_compile_file(const char *src_path, const char *out_path)`
- `int poscc_compile_and_run(const char *src_path, int argc, char **argv)`
- `int poscxx_compile_and_run(const char *src_path, int argc, char **argv)`
- `int poscc_exec_file(const char *pbin_path, int argc, char **argv)`
- `int poscc_is_pbin(const char *path)`

### Возможности языка C
- Препроцессор: `#include`, `#define`, `//`, `/* ... */`.
- Типы: `void`, `char`, `int`, `long`, `unsigned`, `uint8_t`, `int32_t`, `uint32_t`, `int64_t`, `uint64_t`, `size_t`, `struct`, указатели и массивы.
- Конструкции: функции и рекурсия, `if`/`else`, `while`, `for`, `break`, `continue`, `return`, `sizeof`, тернарный оператор `?:`, побитовые и логические операторы.
- Встроенные функции: весь набор `app_*`, константы `POS_*`, а также `strlen`, `strcmp`, `strcpy`, `memset`, `memcpy`.

### Дополнительные возможности C++
- Классы и структуры (`class`, `struct`, `public:`, `private:`, `protected:`): поля, методы (встроенные и внеклассовые `Class::Method`), указатель `this`, неявный доступ к членам класса, конструкторы (включая список инициализации `: field(val)`), деструкторы `~Class()` (автоматический вызов при выходе из области видимости и `return`), одиночное наследование (`class Derived : public Base`).
- Динамическая память: `new T`, `new T(args...)`, `new T[n]`, `delete ptr`, `delete[] ptr` (с вызовом конструктора/деструктора).
- Ссылки (`T&`) для локальных переменных и параметров функций, перегрузка функций и методов.
- Пространства имён: `namespace`, `using namespace ...`, оператор разрешения области видимости `::`.
- Потоковый вывод `std::cout << ... << std::endl` (строки, числа, `char`, `bool`), а также `std::strlen`, `std::strcmp`, `std::strcpy`, `std::memset`, `std::memcpy`, `std::malloc`, `std::free`.
- Типы и приведения: `bool` (`true`/`false`), `nullptr`, `auto`, `static_cast<T>`, `reinterpret_cast<T>`, `const_cast<T>`, функциональные приведения `int(x)`.

### Ограничения `poscc`

- Исходник и готовый `.pbin` хранятся в RamFS, поэтому подчиняются её лимитам (см. таблицу выше): без диска — 4 КиБ, с диском — до 64 МиБ + 4 КиБ.
- Байткод исполняется встроенной ВМ поверх `pos_api_t`; программа использует общую кучу ядра (`app_alloc`, по умолчанию 4 МиБ) и не имеет собственного адресного пространства.
- `cc -r` / `c++ -r` компилируют во временный буфер и сразу запускают программу, не создавая `.pbin` в RamFS.

