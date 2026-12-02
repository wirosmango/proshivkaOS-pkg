# proshivkaOS-pkg

Подсистема прикладного API, встроенных компиляторов C и C++, пакетного менеджера `pkg` и инструментов сборки/доставки пакетов для [proshivkaOS](https://github.com/proshivka/proshivkaos-reborn).

## Структура каталога

- `include/` — заголовки SDK и ядровых интерфейсов:
  - `app_api.h` — публичный самодостаточный SDK/ABI для сторонних программ (`pos_api_t`, `app_*`);
  - `app_registry.h` — реестр встроенных программ и привязка бэкендов;
  - `poscc.h` — интерфейс встроенного компилятора C/C++ и байткод-ВМ (`.pbin`);
  - `pkg.h` — интерфейс пакетного менеджера и формат `.ppkg`.
- `src/` — реализации рантайма, компилятора и пакетного менеджера:
  - `app_runtime.c`, `app_runtime_console.c`, `app_runtime_gfx.c`;
  - `poscc.c` — компилятор подмножества C и C++ + байткод-ВМ;
  - `pkg.c`, `pkg_net.c` — пакетный менеджер и HTTP-клиент;
  - `hello.c` — пример программы на `app_api.h`.
- `tools/` — утилиты для хоста:
  - `pkg_server.py` — HTTP-сервер репозитория и упаковщик `.ppkg`;
  - `pos_send.py` — передача файлов в `disk.img` (`BFSP v2`) или в запущенный QEMU по serial/TCP.
- `repo/` — исходники примеров пакетов (`sysinfo.c`, `fib.c`).
- `tests/` — хостовые тесты (`app_api_test.c`, `poscc_test.c`, `pkg_test.c`).
- `docs/` — подробная документация:
  - [`docs/API.md`](docs/API.md) — прикладной API (`app_api.h`) и встроенный компилятор `poscc`;
  - [`docs/PKG.md`](docs/PKG.md) — пакетный менеджер `pkg` и работа с репозиторием;
  - [`docs/PACKAGES.md`](docs/PACKAGES.md) — создание пакетов `.ppkg`, формат заголовка и доставка в эмулятор.

## Быстрый старт

Запустить сервер репозитория пакетов:

```sh
python3 tools/pkg_server.py --dir repo --port 8080
```

Внутри proshivkaOS (в QEMU с user-mode NAT хост доступен на `10.0.2.2:8080`):

```sh
pkg update
pkg avail
pkg install fib
fib 12
```

Или упаковать и передать пакет напрямую в `disk.img` (работает и без сети, включая `ARM64`):

```sh
python3 tools/pkg_server.py --pack repo/sysinfo.c -o sysinfo.ppkg
python3 tools/pos_send.py disk ../disk.img sysinfo.ppkg /tmp/sysinfo.ppkg
# Внутри ОС:
pkg install /tmp/sysinfo.ppkg
sysinfo
```
