cmake_minimum_required(VERSION 3.16)
project(LibraryManagement VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)          # автоматический запуск moc (нужен для сигналов и слотов)

# Измерение покрытия кода: cmake -DENABLE_COVERAGE=ON ...
option(ENABLE_COVERAGE "Включить измерение покрытия (gcov/lcov)" OFF)

# Qt5 или Qt6: определяем, какая версия установлена
find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Core)
# Подключаем только те модули Qt, которые используются в проекте
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Core Network Widgets Test)

if(MSVC)
    add_compile_options(/utf-8)
endif()

# ---------------------------------------------------------------
# Библиотека library_core: логика, хранение, сеть (без графики)
# ---------------------------------------------------------------
add_library(library_core STATIC
    src/core/Config.h
    src/core/Book.h
    src/core/Reader.h
    src/core/Loan.h
    src/core/FineCalculator.h
    src/core/FineCalculator.cpp
    src/core/LibraryManager.h
    src/core/LibraryManager.cpp
    src/core/Storage.h
    src/core/Storage.cpp
    src/core/CommandHandler.h
    src/core/CommandHandler.cpp
    src/core/LibraryServer.h
    src/core/LibraryServer.cpp
    src/core/LibraryClient.h
    src/core/LibraryClient.cpp
    src/core/BookInfoService.h
    src/core/BookInfoService.cpp
)
target_include_directories(library_core PUBLIC src/core)
target_link_libraries(library_core PUBLIC
    Qt${QT_VERSION_MAJOR}::Core
    Qt${QT_VERSION_MAJOR}::Network
)

if(ENABLE_COVERAGE)
    target_compile_options(library_core PRIVATE --coverage -O0 -g)
    target_link_libraries(library_core PUBLIC --coverage)
endif()

# ---------------------------------------------------------------
# Сервер (консольное приложение)
# ---------------------------------------------------------------
add_executable(library_server src/server/main.cpp)
target_link_libraries(library_server PRIVATE library_core)

# ---------------------------------------------------------------
# Клиент (окно на Qt Widgets)
# ---------------------------------------------------------------
add_executable(library_client
    src/client/main.cpp
    src/client/MainWindow.h
    src/client/MainWindow.cpp
)
target_include_directories(library_client PRIVATE src/client)
target_link_libraries(library_client PRIVATE
    library_core
    Qt${QT_VERSION_MAJOR}::Widgets
)

# ---------------------------------------------------------------
# Модульные тесты: запуск командой ctest
# ---------------------------------------------------------------
enable_testing()
add_executable(tst_library tests/tst_library.cpp)
target_link_libraries(tst_library PRIVATE
    library_core
    Qt${QT_VERSION_MAJOR}::Test
)
add_test(NAME tst_library COMMAND tst_library)
