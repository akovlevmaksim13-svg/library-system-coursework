#!/usr/bin/env bash
# Измерение покрытия кода модульными тестами (gcov/lcov).
# Запуск из корня проекта:   ./scripts/coverage.sh
# Если Qt установлен через Homebrew:   QT_PREFIX=$(brew --prefix qt) ./scripts/coverage.sh
# Результат: таблица в консоли и HTML-отчёт в папке coverage_html/
set -eo pipefail

BUILD_DIR="build-coverage"
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT"

PREFIX_ARG=()
if [[ -n "${QT_PREFIX:-}" ]]; then
    PREFIX_ARG=(-DCMAKE_PREFIX_PATH="$QT_PREFIX")
fi

# 1. Сборка с флагами покрытия (достаточно собрать только тесты)
cmake -S . -B "$BUILD_DIR" -DCMAKE_BUILD_TYPE=Debug -DENABLE_COVERAGE=ON "${PREFIX_ARG[@]}"
cmake --build "$BUILD_DIR" --target tst_library -j

# 2. На macOS используется llvm-cov вместо gcov
GCOV_TOOL="gcov"
if [[ "$(uname)" == "Darwin" ]]; then
    chmod +x scripts/llvm-gcov.sh
    GCOV_TOOL="$ROOT/scripts/llvm-gcov.sh"
fi

# lcov версии 2 строже к предупреждениям - их игнорирование включается автоматически
IGNORE=()
LCOV_MAJOR="$(lcov --version | grep -Eo '[0-9]+' | head -n 1)"
if [[ "${LCOV_MAJOR:-1}" -ge 2 ]]; then
    IGNORE=(--ignore-errors inconsistent,mismatch,unsupported,unused,negative,gcov,source)
fi

# 3. Запуск тестов
lcov --directory "$BUILD_DIR" --zerocounters
(cd "$BUILD_DIR" && ctest --output-on-failure)

# 4. Сбор данных и отбор только кода логики (папка src/core, без окна)
lcov --capture --directory "$BUILD_DIR" --gcov-tool "$GCOV_TOOL" \
    --output-file "$BUILD_DIR/coverage.info" "${IGNORE[@]}"
lcov --extract "$BUILD_DIR/coverage.info" "*/src/core/*" \
    --output-file "$BUILD_DIR/coverage.filtered.info" "${IGNORE[@]}"

echo
echo "=== Покрытие по файлам ==="
lcov --list "$BUILD_DIR/coverage.filtered.info" "${IGNORE[@]}"
echo
echo "=== Итог ==="
lcov --summary "$BUILD_DIR/coverage.filtered.info" "${IGNORE[@]}"

genhtml "$BUILD_DIR/coverage.filtered.info" --output-directory coverage_html "${IGNORE[@]}" >/dev/null
echo "HTML-отчёт: $ROOT/coverage_html/index.html"
