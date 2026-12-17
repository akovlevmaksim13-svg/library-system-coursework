#include "CommandHandler.h"

#include <QJsonArray>

#include "FineCalculator.h"

QDate CommandHandler::today() const
{
    if (m_today.isValid()) {
        return m_today;
    }
    return QDate::currentDate();
}

// Записать в ответ ошибку из менеджера
void CommandHandler::setError(QJsonObject& response)
{
    response["ok"] = false;
    response["error"] = m_manager->lastError();
}

QJsonObject CommandHandler::handle(const QJsonObject& request)
{
    QString action = request["action"].toString();

    QJsonObject response;
    response["action"] = action;
    response["ok"] = true;

    if (action == "getAll") {
        fillAllData(response);
    }
    else if (action == "addBook") {
        int id = m_manager->addBook(request["title"].toString(),
                                    request["author"].toString(),
                                    request["year"].toInt(),
                                    request["copies"].toInt(1));
        if (id < 0) setError(response);
    }
    else if (action == "removeBook") {
        if (!m_manager->removeBook(request["id"].toInt())) setError(response);
    }
    else if (action == "addReader") {
        int id = m_manager->addReader(request["name"].toString(), request["phone"].toString());
        if (id < 0) setError(response);
    }
    else if (action == "removeReader") {
        if (!m_manager->removeReader(request["id"].toInt())) setError(response);
    }
    else if (action == "issueBook") {
        int id = m_manager->issueBook(request["bookId"].toInt(),
                                      request["readerId"].toInt(),
                                      today(),
                                      request["days"].toInt(14));
        if (id < 0) setError(response);
    }
    else if (action == "returnBook") {
        int fine = m_manager->returnBook(request["loanId"].toInt(), today());
        if (fine < 0) {
            setError(response);
        } else {
            response["fine"] = fine;
        }
    }
    else {
        response["ok"] = false;
        response["error"] = "Неизвестная команда: " + action;
    }
    return response;
}

// Все данные библиотеки для таблиц клиента
void CommandHandler::fillAllData(QJsonObject& response)
{
    QJsonArray booksArray;
    for (const Book& b : m_manager->books()) {
        QJsonObject obj;
        obj["id"] = b.id;
        obj["title"] = b.title;
        obj["author"] = b.author;
        obj["year"] = b.year;
        obj["copies"] = b.copies;
        obj["available"] = m_manager->availableCopies(b.id);
        booksArray.append(obj);
    }

    QJsonArray readersArray;
    for (const Reader& r : m_manager->readers()) {
        QJsonObject obj;
        obj["id"] = r.id;
        obj["name"] = r.name;
        obj["phone"] = r.phone;
        obj["loans"] = m_manager->activeLoansOf(r.id);
        readersArray.append(obj);
    }

    QJsonArray loansArray;
    for (const Loan& l : m_manager->loans()) {
        QJsonObject obj;
        obj["id"] = l.id;

        const Book* book = m_manager->findBook(l.bookId);
        if (book != nullptr) obj["title"] = book->title;
        else obj["title"] = "(книга удалена)";

        const Reader* reader = m_manager->findReader(l.readerId);
        if (reader != nullptr) obj["reader"] = reader->name;
        else obj["reader"] = "(читатель удалён)";

        obj["issueDate"] = l.issueDate.toString(Qt::ISODate);
        obj["dueDate"] = l.dueDate.toString(Qt::ISODate);
        obj["returnDate"] = l.returnDate.toString(Qt::ISODate);
        obj["returned"] = l.returned;
        obj["overdue"] = m_manager->isOverdue(l, today());

        // Штраф: для возвращённой книги - на дату возврата, для книги на руках - на сегодня
        QDate endDate = l.returned ? l.returnDate : today();
        obj["fine"] = FineCalculator::calculate(l.dueDate, endDate);
        loansArray.append(obj);
    }

    response["books"] = booksArray;
    response["readers"] = readersArray;
    response["loans"] = loansArray;
}
