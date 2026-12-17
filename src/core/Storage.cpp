#include "Storage.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

bool Storage::save(const LibraryManager& manager, const QString& fileName)
{
    // Книги -> массив JSON
    QJsonArray booksArray;
    for (const Book& b : manager.books()) {
        QJsonObject obj;
        obj["id"] = b.id;
        obj["title"] = b.title;
        obj["author"] = b.author;
        obj["year"] = b.year;
        obj["copies"] = b.copies;
        booksArray.append(obj);
    }

    // Читатели -> массив JSON
    QJsonArray readersArray;
    for (const Reader& r : manager.readers()) {
        QJsonObject obj;
        obj["id"] = r.id;
        obj["name"] = r.name;
        obj["phone"] = r.phone;
        readersArray.append(obj);
    }

    // Выдачи -> массив JSON (даты хранятся строками "гггг-мм-дд")
    QJsonArray loansArray;
    for (const Loan& l : manager.loans()) {
        QJsonObject obj;
        obj["id"] = l.id;
        obj["bookId"] = l.bookId;
        obj["readerId"] = l.readerId;
        obj["issueDate"] = l.issueDate.toString(Qt::ISODate);
        obj["dueDate"] = l.dueDate.toString(Qt::ISODate);
        obj["returnDate"] = l.returnDate.toString(Qt::ISODate);
        obj["returned"] = l.returned;
        loansArray.append(obj);
    }

    QJsonObject root;
    root["books"] = booksArray;
    root["readers"] = readersArray;
    root["loans"] = loansArray;

    QFile file(fileName);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        return false;
    }
    file.write(QJsonDocument(root).toJson());
    file.close();
    return true;
}

bool Storage::load(LibraryManager& manager, const QString& fileName)
{
    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly)) {
        return false;       // файла нет - это не страшно, начнём с пустой библиотеки
    }
    QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    file.close();
    if (!doc.isObject()) {
        return false;       // файл повреждён
    }
    QJsonObject root = doc.object();

    QVector<Book> books;
    QJsonArray booksArray = root["books"].toArray();
    for (int i = 0; i < booksArray.size(); ++i) {
        QJsonObject obj = booksArray.at(i).toObject();
        Book b;
        b.id = obj["id"].toInt();
        b.title = obj["title"].toString();
        b.author = obj["author"].toString();
        b.year = obj["year"].toInt();
        b.copies = obj["copies"].toInt(1);
        books.append(b);
    }

    QVector<Reader> readers;
    QJsonArray readersArray = root["readers"].toArray();
    for (int i = 0; i < readersArray.size(); ++i) {
        QJsonObject obj = readersArray.at(i).toObject();
        Reader r;
        r.id = obj["id"].toInt();
        r.name = obj["name"].toString();
        r.phone = obj["phone"].toString();
        readers.append(r);
    }

    QVector<Loan> loans;
    QJsonArray loansArray = root["loans"].toArray();
    for (int i = 0; i < loansArray.size(); ++i) {
        QJsonObject obj = loansArray.at(i).toObject();
        Loan l;
        l.id = obj["id"].toInt();
        l.bookId = obj["bookId"].toInt();
        l.readerId = obj["readerId"].toInt();
        l.issueDate = QDate::fromString(obj["issueDate"].toString(), Qt::ISODate);
        l.dueDate = QDate::fromString(obj["dueDate"].toString(), Qt::ISODate);
        l.returnDate = QDate::fromString(obj["returnDate"].toString(), Qt::ISODate);
        l.returned = obj["returned"].toBool();
        loans.append(l);
    }

    manager.setData(books, readers, loans);
    return true;
}
