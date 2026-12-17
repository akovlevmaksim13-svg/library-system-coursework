# Система учёта книг в библиотеке

Курсовой проект по дисциплине «Среды визуального программирования» (ВГТУ, 09.03.01).
Приложение на C++ и Qt: управление книгами и читателями, выдача и возврат, штраф за просрочку,
автозаполнение данных о книге из внешнего API Open Library.

## Архитектура

```
Клиент (окно, Qt Widgets)  <-- TCP, JSON -->  Сервер  <-->  файл library_data.json
        |
        +-- HTTPS, JSON --> Open Library (внешний API)
```

| Папка        | Что внутри                                                            |
|--------------|-----------------------------------------------------------------------|
| `src/core`   | Логика, хранение, сеть (без графики): библиотека `library_core`       |
| `src/server` | Запуск сервера (`main.cpp`)                                           |
| `src/client` | Окно программы (`MainWindow`) и запуск клиента                        |
| `tests`      | Модульные тесты (Qt Test)                                             |
| `scripts`    | Измерение покрытия кода (gcov/lcov)                                   |
| `data`       | Демонстрационные данные                                               |

## Что нужно установить

- компилятор C++17 (на macOS: `xcode-select --install`);
- CMake 3.16+;
- Qt 6 (или Qt 5.15) с модулями Core, Network, Widgets, Test.

macOS (Homebrew): `brew install qt cmake lcov`

## Сборка

```bash
cmake -S . -B build -DCMAKE_PREFIX_PATH=$(brew --prefix qt)
cmake --build build -j
```

## Запуск

Сначала сервер (консольная программа, сообщения выводятся в терминал), затем клиент:

```bash
cp data/demo_library.json /tmp/library.json        # копия демо-данных
./build/library_server /tmp/library.json           # терминал 1: сервер
./build/library_client                             # терминал 2: окно программы
```

## Тесты и покрытие

```bash
ctest --test-dir build --output-on-failure         # запуск тестов
./scripts/coverage.sh                              # покрытие, отчёт в coverage_html/
```

## Правила библиотеки

- на руках у читателя не более 3 книг;
- срок выдачи от 1 до 60 дней;
- одну и ту же книгу нельзя выдать читателю дважды;
- нельзя удалить книгу или читателя, пока есть невозвращённые книги;
- штраф за просрочку: 5 руб. за каждый день.

## Протокол обмена

Запрос и ответ - одна строка JSON, заканчивающаяся символом `\n`.

```
запрос:  {"action":"issueBook","bookId":2,"readerId":1,"days":14}
ответ:   {"action":"issueBook","ok":true}
ошибка:  {"action":"issueBook","ok":false,"error":"Нет свободных экземпляров этой книги"}
```

Команды: `getAll`, `addBook`, `removeBook`, `addReader`, `removeReader`, `issueBook`, `returnBook`.
