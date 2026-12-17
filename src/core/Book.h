#pragma once

#include <QString>

// Книга библиотечного фонда
struct Book {
    int id = 0;
    QString title;      // название
    QString author;     // автор
    int year = 0;       // год издания (0 - не указан)
    int copies = 1;     // всего экземпляров
};
