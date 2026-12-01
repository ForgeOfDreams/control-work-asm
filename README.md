# CtrlWork — C++23 и FASM

Учебный проект для контрольной работы по низкоуровневым вычислениям. Публичный интерфейс, управление памятью, проверка входных данных и диагностика ошибок реализованы на **C++23**. Основные вычислительные циклы каждого задания находятся в **FASM**. Сборка и подключение модулей организованы через **CMake 3.30 или новее**.

## Функциональные модули

| Библиотека | Задания | Реализованные операции |
|---|---:|---|
| `CtrlWork::Matrix` | 1–3 | Сложение, вычитание, матричное умножение, транспонирование матриц `int32_t` |
| `CtrlWork::BigInt` | 4–8 | Арифметика целых произвольной разрядности, деление с остатком, преобразование десятичной записи |
| `CtrlWork::BcdPacked` | 9–11 | Сложение, вычитание, умножение и деление упакованных чисел ДДК |
| `CtrlWork::BcdUnpacked` | 12–14 | Сложение, вычитание, умножение и деление неупакованных чисел ДДК |
| `CtrlWork::Text` | 15–18 | Обратимое побайтовое преобразование, HEX-кодирование, удаление лишних пробелов, выравнивание и статистика текста |
| `CtrlWork::Graphics` | 19–20 | Рисование линии и эллипса в растровом буфере, сохранение в PPM |

## Форматы данных

- Матрицы — непрерывный построчный массив `int32_t`.
- `BigInt` — знак плюс беззнаковый модуль в 64-битных лимбах от младшего к старшему.
- Упакованный ДДК — две десятичные цифры в байте; знак хранится отдельно. Цифры размещены от младшей к старшей, младшая цифра находится в младшей тетраде.
- Неупакованный ДДК — одна десятичная цифра `0..9` в байте; знак хранится отдельно.
- Текстовые процедуры работают с байтами; пробелы, разделители и окончания предложений распознаются по ASCII.
- Графический модуль хранит цвет пикселя в формате `0x00RRGGBB`, растр организован построчно.

**Важно:** XOR с повторяющимся ключом используется как учебная демонстрация обратимого преобразования, а не как безопасное шифрование для защиты реальных данных.

## Сборка

Конфигурация, сборка и запуск тестов на Linux:

```bash
cmake -S . -B build -DCTRLWORK_BUILD_TESTS=ON -DCTRLWORK_BUILD_EXAMPLES=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

Если FASM не находится в `PATH`, укажите его расположение:

```bash
cmake -S . -B build -DCTRLWORK_FASM=/path/to/fasm \
  -DCTRLWORK_BUILD_TESTS=ON -DCTRLWORK_BUILD_EXAMPLES=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

В Windows используйте соответствующий генератор CMake и путь к `fasm.exe`:

```powershell
cmake -S . -B build -DCTRLWORK_FASM="C:/tools/fasm/fasm.exe" `
  -DCTRLWORK_BUILD_TESTS=ON -DCTRLWORK_BUILD_EXAMPLES=ON
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

## Установка и использование из другого проекта

```bash
cmake -S . -B build -DCTRLWORK_INSTALL=ON
cmake --build build --parallel
cmake --install build --prefix ./install
```

После установки пакет доступен через `find_package(CtrlWork CONFIG REQUIRED)`, а цели можно подключать как `CtrlWork::Matrix`, `CtrlWork::BigInt`, `CtrlWork::BcdPacked`, `CtrlWork::BcdUnpacked`, `CtrlWork::Text`, `CtrlWork::Graphics` или `CtrlWork::CtrlWork`.
