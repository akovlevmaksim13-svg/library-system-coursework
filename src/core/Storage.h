#pragma once

#include <QString>

#include "LibraryManager.h"

// Сохранение и загрузка данных библиотеки в файл формата JSON
class Storage {
public:
    static bool save(const LibraryManager& manager, const QString& fileName);
    static bool load(LibraryManager& manager, const QString& fileName);
};
