#!/bin/bash
# Обёртка для lcov на macOS: gcov-совместимый вывод через llvm-cov (Apple clang).
exec xcrun llvm-cov gcov "$@"
