// Модульные тесты логики библиотеки (Qt Test).
// Проверяются: расчёт штрафа, правила LibraryManager, сохранение в файл,
// обработка команд, разбор ответа внешнего API и обмен клиента с сервером.
#include <QtTest>

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTcpSocket>
#include <QTemporaryDir>

#include "BookInfoService.h"
#include "CommandHandler.h"
#include "FineCalculator.h"
#include "LibraryClient.h"
#include "LibraryManager.h"
#include "LibraryServer.h"
#include "Storage.h"

class TstLibrary : public QObject {
    Q_OBJECT

private slots:
    void init();    // выполняется перед КАЖДЫМ тестом

    // расчёт штрафа
    void fine_data();
    void fine();

    // книги
    void addBookOk();
    void addBookEmptyTitle();
    void addBookWrongYear();
    void addBookWrongCopies();
    void removeBook();
    void removeBookOnLoan();

    // читатели
    void addReaderOk();
    void addReaderEmptyName();
    void removeReader();
    void removeReaderWithLoan();

    // выдача и возврат
    void issueOk();
    void issueUnknownBookOrReader();
    void issueWrongDays();
    void issueNoCopies();
    void issueLimit();
    void issueSameBookTwice();
    void returnOnTime();
    void returnLate();
    void returnTwice();
    void returnUnknown();
    void overdueCheck();

    // сохранение в файл
    void storageRoundTrip();
    void storageMissingFile();
    void storageBrokenFile();

    // обработчик команд
    void handlerAddBookAndGetAll();
    void handlerErrors();
    void handlerIssueAndReturn();

    // разбор ответа внешнего API
    void parseOk();
    void parseEmpty();

    // сеть
    void networkExchange();
    void serverBadJson();
    void clientWithoutServer();

private:
    LibraryManager m_manager;
    int m_bookId = 0;           // книга «Война и мир», 2 экземпляра
    int m_readerId = 0;         // читатель «Иван Петров»
    QDate m_today = QDate(2026, 11, 1);
};

// Перед каждым тестом создаём чистую библиотеку: 1 книга и 1 читатель
void TstLibrary::init()
{
    m_manager = LibraryManager();
    m_bookId = m_manager.addBook("Война и мир", "Л. Толстой", 1869, 2);
    m_readerId = m_manager.addReader("Иван Петров", "123");
}

// ====================== Расчёт штрафа ======================

// Тест, управляемый данными: одна функция проверяется на нескольких наборах
void TstLibrary::fine_data()
{
    QTest::addColumn<int>("daysLate");
    QTest::addColumn<int>("expected");

    QTest::newRow("вовремя") << 0 << 0;
    QTest::newRow("1 день") << 1 << 5;
    QTest::newRow("10 дней") << 10 << 50;
    QTest::newRow("раньше срока") << -3 << 0;
}

void TstLibrary::fine()
{
    QFETCH(int, daysLate);
    QFETCH(int, expected);

    QDate due(2026, 11, 10);
    QCOMPARE(FineCalculator::calculate(due, due.addDays(daysLate)), expected);
}

// ====================== Книги ======================

void TstLibrary::addBookOk()
{
    int id = m_manager.addBook("Преступление и наказание", "Достоевский", 1866, 3);
    QVERIFY(id > 0);
    QCOMPARE(m_manager.books().size(), 2);
    QCOMPARE(m_manager.availableCopies(id), 3);
}

void TstLibrary::addBookEmptyTitle()
{
    QCOMPARE(m_manager.addBook("   ", "Автор", 2000, 1), -1);
    QVERIFY(!m_manager.lastError().isEmpty());
    QCOMPARE(m_manager.books().size(), 1);
}

void TstLibrary::addBookWrongYear()
{
    QCOMPARE(m_manager.addBook("Книга", "Автор", 500, 1), -1);
    QCOMPARE(m_manager.addBook("Книга", "Автор", 3000, 1), -1);
    QVERIFY(m_manager.addBook("Книга без года", "Автор", 0, 1) > 0);   // год 0 = не указан
}

void TstLibrary::addBookWrongCopies()
{
    QCOMPARE(m_manager.addBook("Книга", "Автор", 2000, 0), -1);
    QCOMPARE(m_manager.addBook("Книга", "Автор", 2000, 500), -1);
}

void TstLibrary::removeBook()
{
    QVERIFY(m_manager.removeBook(m_bookId));
    QVERIFY(m_manager.findBook(m_bookId) == nullptr);
    QVERIFY(!m_manager.removeBook(m_bookId));       // второй раз - ошибка
}

void TstLibrary::removeBookOnLoan()
{
    m_manager.issueBook(m_bookId, m_readerId, m_today, 14);
    QVERIFY(!m_manager.removeBook(m_bookId));
    QVERIFY(m_manager.findBook(m_bookId) != nullptr);
}

// ====================== Читатели ======================

void TstLibrary::addReaderOk()
{
    int id = m_manager.addReader("Анна Сидорова", "456");
    QVERIFY(id > 0);
    QCOMPARE(m_manager.readers().size(), 2);
    QVERIFY(m_manager.findReader(id) != nullptr);
}

void TstLibrary::addReaderEmptyName()
{
    QCOMPARE(m_manager.addReader("  ", "456"), -1);
    QCOMPARE(m_manager.readers().size(), 1);
}

void TstLibrary::removeReader()
{
    QVERIFY(m_manager.removeReader(m_readerId));
    QVERIFY(!m_manager.removeReader(m_readerId));
}

void TstLibrary::removeReaderWithLoan()
{
    m_manager.issueBook(m_bookId, m_readerId, m_today, 14);
    QVERIFY(!m_manager.removeReader(m_readerId));
}

// ====================== Выдача ======================

void TstLibrary::issueOk()
{
    int loanId = m_manager.issueBook(m_bookId, m_readerId, m_today, 14);
    QVERIFY(loanId > 0);
    QCOMPARE(m_manager.availableCopies(m_bookId), 1);
    QCOMPARE(m_manager.activeLoansOf(m_readerId), 1);
    QCOMPARE(m_manager.loans().first().dueDate, m_today.addDays(14));
}

void TstLibrary::issueUnknownBookOrReader()
{
    QCOMPARE(m_manager.issueBook(99, m_readerId, m_today, 14), -1);
    QCOMPARE(m_manager.issueBook(m_bookId, 99, m_today, 14), -1);
}

void TstLibrary::issueWrongDays()
{
    QCOMPARE(m_manager.issueBook(m_bookId, m_readerId, m_today, 0), -1);
    QCOMPARE(m_manager.issueBook(m_bookId, m_readerId, m_today, 61), -1);
    QVERIFY(m_manager.issueBook(m_bookId, m_readerId, m_today, 60) > 0);
}

void TstLibrary::issueNoCopies()
{
    int reader2 = m_manager.addReader("Второй", "2");
    int reader3 = m_manager.addReader("Третий", "3");
    QVERIFY(m_manager.issueBook(m_bookId, m_readerId, m_today, 14) > 0);
    QVERIFY(m_manager.issueBook(m_bookId, reader2, m_today, 14) > 0);
    QCOMPARE(m_manager.availableCopies(m_bookId), 0);
    QCOMPARE(m_manager.issueBook(m_bookId, reader3, m_today, 14), -1);   // экземпляры закончились
}

void TstLibrary::issueLimit()
{
    // Три разные книги выдаём одному читателю
    for (int i = 0; i < 3; ++i) {
        int bookId = m_manager.addBook("Книга " + QString::number(i), "Автор", 2000, 1);
        QVERIFY(m_manager.issueBook(bookId, m_readerId, m_today, 14) > 0);
    }
    // Четвёртая уже не выдаётся
    QCOMPARE(m_manager.issueBook(m_bookId, m_readerId, m_today, 14), -1);
}

void TstLibrary::issueSameBookTwice()
{
    QVERIFY(m_manager.issueBook(m_bookId, m_readerId, m_today, 14) > 0);
    QCOMPARE(m_manager.issueBook(m_bookId, m_readerId, m_today, 14), -1);
}

// ====================== Возврат ======================

void TstLibrary::returnOnTime()
{
    int loanId = m_manager.issueBook(m_bookId, m_readerId, m_today, 14);
    QCOMPARE(m_manager.returnBook(loanId, m_today.addDays(5)), 0);      // штраф 0
    QCOMPARE(m_manager.availableCopies(m_bookId), 2);                   // экземпляр вернулся
}

void TstLibrary::returnLate()
{
    int loanId = m_manager.issueBook(m_bookId, m_readerId, m_today, 7);
    // Вернули через 10 дней: просрочка 3 дня
    QCOMPARE(m_manager.returnBook(loanId, m_today.addDays(10)), 3 * FineCalculator::RATE_PER_DAY);
}

void TstLibrary::returnTwice()
{
    int loanId = m_manager.issueBook(m_bookId, m_readerId, m_today, 14);
    QVERIFY(m_manager.returnBook(loanId, m_today) >= 0);
    QCOMPARE(m_manager.returnBook(loanId, m_today), -1);
}

void TstLibrary::returnUnknown()
{
    QCOMPARE(m_manager.returnBook(99, m_today), -1);
    QVERIFY(!m_manager.lastError().isEmpty());
}

void TstLibrary::overdueCheck()
{
    int loanId = m_manager.issueBook(m_bookId, m_readerId, m_today, 14);
    Loan loan = m_manager.loans().first();
    QVERIFY(!m_manager.isOverdue(loan, m_today.addDays(14)));   // в последний день ещё можно
    QVERIFY(m_manager.isOverdue(loan, m_today.addDays(15)));    // на следующий день - просрочка

    m_manager.returnBook(loanId, m_today.addDays(15));
    loan = m_manager.loans().first();
    QVERIFY(!m_manager.isOverdue(loan, m_today.addDays(20)));   // возвращённая книга не просрочена
}

// ====================== Сохранение в файл ======================

void TstLibrary::storageRoundTrip()
{
    QTemporaryDir dir;          // временная папка, удалится сама
    QVERIFY(dir.isValid());
    QString path = dir.filePath("data.json");

    m_manager.issueBook(m_bookId, m_readerId, m_today, 14);
    QVERIFY(Storage::save(m_manager, path));

    LibraryManager other;
    QVERIFY(Storage::load(other, path));
    QCOMPARE(other.books().size(), 1);
    QCOMPARE(other.readers().size(), 1);
    QCOMPARE(other.loans().size(), 1);
    QCOMPARE(other.books().first().title, QString("Война и мир"));
    QCOMPARE(other.loans().first().dueDate, m_today.addDays(14));
    QCOMPARE(other.availableCopies(m_bookId), 1);
    QCOMPARE(other.addBook("Новая", "Автор", 2000, 1), 2);      // нумерация продолжилась
}

void TstLibrary::storageMissingFile()
{
    QTemporaryDir dir;
    LibraryManager other;
    QVERIFY(!Storage::load(other, dir.filePath("none.json")));
}

void TstLibrary::storageBrokenFile()
{
    QTemporaryDir dir;
    QString path = dir.filePath("broken.json");
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("это не json");
    file.close();

    LibraryManager other;
    QVERIFY(!Storage::load(other, path));
}

// ====================== Обработчик команд ======================

void TstLibrary::handlerAddBookAndGetAll()
{
    CommandHandler handler(&m_manager);

    QJsonObject request;
    request["action"] = "addBook";
    request["title"] = "Новая книга";
    request["author"] = "Автор";
    request["year"] = 2000;
    request["copies"] = 2;
    QJsonObject response = handler.handle(request);
    QVERIFY(response["ok"].toBool());

    QJsonObject getAll;
    getAll["action"] = "getAll";
    response = handler.handle(getAll);
    QJsonArray books = response["books"].toArray();
    QCOMPARE(books.size(), 2);
    QJsonObject second = books.at(1).toObject();
    QCOMPARE(second["title"].toString(), QString("Новая книга"));
    QCOMPARE(second["available"].toInt(), 2);
}

void TstLibrary::handlerErrors()
{
    CommandHandler handler(&m_manager);

    QJsonObject request;
    request["action"] = "explode";
    QJsonObject response = handler.handle(request);
    QVERIFY(!response["ok"].toBool());
    QVERIFY(response["error"].toString().contains("explode"));

    request["action"] = "removeBook";
    request["id"] = 99;
    response = handler.handle(request);
    QVERIFY(!response["ok"].toBool());
    QVERIFY(!response["error"].toString().isEmpty());
}

void TstLibrary::handlerIssueAndReturn()
{
    CommandHandler handler(&m_manager);
    handler.setToday(m_today);

    QJsonObject issue;
    issue["action"] = "issueBook";
    issue["bookId"] = m_bookId;
    issue["readerId"] = m_readerId;
    issue["days"] = 7;
    QJsonObject issueResponse = handler.handle(issue);
    QVERIFY(issueResponse["ok"].toBool());

    // Через 10 дней выдача просрочена на 3 дня
    handler.setToday(m_today.addDays(10));
    QJsonObject getAll;
    getAll["action"] = "getAll";
    QJsonObject allResponse = handler.handle(getAll);
    QJsonArray loans = allResponse["loans"].toArray();
    QCOMPARE(loans.size(), 1);
    QJsonObject loan = loans.at(0).toObject();
    QVERIFY(loan["overdue"].toBool());
    QCOMPARE(loan["fine"].toInt(), 15);
    QCOMPARE(loan["title"].toString(), QString("Война и мир"));

    QJsonObject back;
    back["action"] = "returnBook";
    back["loanId"] = loan["id"].toInt();
    QJsonObject response = handler.handle(back);
    QVERIFY(response["ok"].toBool());
    QCOMPARE(response["fine"].toInt(), 15);
}

// ====================== Разбор ответа внешнего API ======================

void TstLibrary::parseOk()
{
    QByteArray json = R"({"docs":[{"title":"Война и мир",
        "author_name":["Лев Толстой","Другой автор"],"first_publish_year":1869}]})";
    BookInfo info = BookInfoService::parse(json);
    QVERIFY(info.found);
    QCOMPARE(info.title, QString("Война и мир"));
    QCOMPARE(info.author, QString("Лев Толстой"));
    QCOMPARE(info.year, 1869);
}

void TstLibrary::parseEmpty()
{
    QVERIFY(!BookInfoService::parse(QByteArray("{\"docs\":[]}")).found);
    QVERIFY(!BookInfoService::parse(QByteArray("это не json")).found);
    QVERIFY(!BookInfoService::parse(QByteArray()).found);
}

// ====================== Сеть: клиент и сервер ======================

void TstLibrary::networkExchange()
{
    QTemporaryDir dir;
    QString path = dir.filePath("data.json");

    LibraryServer server(&m_manager);
    server.setFileName(path);
    QVERIFY(server.start(0));               // порт 0: система выберет свободный

    LibraryClient client;
    QSignalSpy connectedSpy(&client, &LibraryClient::connected);
    client.connectToServer("127.0.0.1", server.port());
    QVERIFY(connectedSpy.wait(3000));       // ждём сигнал connected

    // 1) запрос всех данных
    QSignalSpy responseSpy(&client, &LibraryClient::responseReceived);
    QJsonObject getAll;
    getAll["action"] = "getAll";
    client.sendRequest(getAll);
    QVERIFY(responseSpy.wait(3000));
    QJsonObject response = responseSpy.at(0).at(0).toJsonObject();
    QVERIFY(response["ok"].toBool());
    QCOMPARE(response["books"].toArray().size(), 1);

    // 2) команда, которая меняет данные: сервер должен её выполнить и сохранить файл
    responseSpy.clear();
    QJsonObject addReader;
    addReader["action"] = "addReader";
    addReader["name"] = "Анна";
    addReader["phone"] = "1";
    client.sendRequest(addReader);
    QVERIFY(responseSpy.wait(3000));
    QCOMPARE(m_manager.readers().size(), 2);
    QVERIFY(QFile::exists(path));
}

void TstLibrary::serverBadJson()
{
    LibraryServer server(&m_manager);
    QVERIFY(server.start(0));

    QTcpSocket socket;
    QSignalSpy connectedSpy(&socket, &QTcpSocket::connected);
    socket.connectToHost("127.0.0.1", server.port());
    QVERIFY(connectedSpy.wait(3000));

    socket.write("это не JSON\n");
    QVERIFY(QTest::qWaitFor([&]() { return socket.canReadLine(); }, 3000));
    QJsonDocument doc = QJsonDocument::fromJson(socket.readLine());
    QVERIFY(doc.isObject());
    QVERIFY(!doc.object()["ok"].toBool());
}

void TstLibrary::clientWithoutServer()
{
    LibraryClient client;
    QSignalSpy errorSpy(&client, &LibraryClient::connectionError);

    QJsonObject request;
    request["action"] = "getAll";
    client.sendRequest(request);            // соединения нет

    QVERIFY(!client.isConnected());
    QCOMPARE(errorSpy.count(), 1);
}

QTEST_GUILESS_MAIN(TstLibrary)
#include "tst_library.moc"
