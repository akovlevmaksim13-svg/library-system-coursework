// Серверная часть: загружает данные из файла и принимает запросы клиентов по TCP.
// Это консольная программа: все сообщения выводятся в окно терминала.
// Запуск: library_server [имя_файла_данных]
#include <QCoreApplication>
#include <QTextStream>
#include <QTime>

#include "Config.h"
#include "LibraryManager.h"
#include "LibraryServer.h"
#include "Storage.h"

// Вывод одной строки в консоль с указанием времени: [14:05:01] текст
static void printLine(const QString& text)
{
    QTextStream out(stdout);
    out << "[" << QTime::currentTime().toString("HH:mm:ss") << "] " << text << Qt::endl;
}

int main(int argc, char* argv[])
{
    QCoreApplication app(argc, argv);

    QString fileName = "library_data.json";
    if (argc > 1) {
        fileName = argv[1];             // имя файла можно передать параметром
    }

    printLine("Сервер учёта книг в библиотеке");

    LibraryManager manager;
    if (Storage::load(manager, fileName)) {
        printLine("Данные загружены из файла " + fileName + ": книг "
                  + QString::number(manager.books().size()) + ", читателей "
                  + QString::number(manager.readers().size()) + ", выдач "
                  + QString::number(manager.loans().size()));
    } else {
        printLine("Файл " + fileName + " не найден, библиотека пока пустая");
    }

    LibraryServer server(&manager);
    server.setFileName(fileName);
    // Все сообщения сервера (подключения, команды) выводим в консоль
    QObject::connect(&server, &LibraryServer::logMessage, &printLine);

    if (!server.start(DEFAULT_PORT)) {
        printLine("Не удалось запустить сервер: порт " + QString::number(DEFAULT_PORT) + " занят");
        return 1;
    }
    printLine("Сервер запущен, порт " + QString::number(DEFAULT_PORT) + ". Для остановки нажмите Ctrl+C");

    return app.exec();
}
