#pragma once

#include <QDate>
#include <QJsonObject>

#include "LibraryManager.h"

// Обрабатывает команды клиента (в формате JSON) и вызывает методы LibraryManager.
// Сети не знает: на вход получает JSON-объект, на выходе возвращает JSON-объект.
class CommandHandler {
public:
    explicit CommandHandler(LibraryManager* manager) : m_manager(manager) {}

    // Выполнить команду из запроса и вернуть ответ
    QJsonObject handle(const QJsonObject& request);

    // Задать «сегодняшнюю» дату вручную (нужно для тестов)
    void setToday(const QDate& date) { m_today = date; }

private:
    QDate today() const;
    void setError(QJsonObject& response);
    void fillAllData(QJsonObject& response);

    LibraryManager* m_manager;
    QDate m_today;
};
