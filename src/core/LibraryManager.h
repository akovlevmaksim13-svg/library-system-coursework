#pragma once

#include <QDate>
#include <QString>
#include <QVector>

#include "Book.h"
#include "Loan.h"
#include "Reader.h"

// Главный класс логики: хранит книги, читателей и выдачи в памяти
// и проверяет правила библиотеки. С окном и сетью не связан.
class LibraryManager {
public:
    static constexpr int MAX_LOANS = 3;       // сколько книг может быть на руках у читателя
    static constexpr int MAX_DAYS = 60;       // максимальный срок выдачи, дней

    // --- книги ---
    int addBook(const QString& title, const QString& author, int year, int copies);
    bool removeBook(int bookId);
    int availableCopies(int bookId) const;      // свободные экземпляры

    // --- читатели ---
    int addReader(const QString& name, const QString& phone);
    bool removeReader(int readerId);
    int activeLoansOf(int readerId) const;      // сколько книг сейчас на руках

    // --- выдача и возврат ---
    int issueBook(int bookId, int readerId, const QDate& date, int days);
    int returnBook(int loanId, const QDate& date);   // возвращает штраф или -1
    bool isOverdue(const Loan& loan, const QDate& today) const;

    // --- доступ к данным ---
    const QVector<Book>& books() const { return m_books; }
    const QVector<Reader>& readers() const { return m_readers; }
    const QVector<Loan>& loans() const { return m_loans; }
    const Book* findBook(int bookId) const;
    const Reader* findReader(int readerId) const;
    void setData(const QVector<Book>& books, const QVector<Reader>& readers,
                 const QVector<Loan>& loans);

    // Текст последней ошибки (если операция вернула -1 или false)
    QString lastError() const { return m_lastError; }

private:
    int activeLoansOfBook(int bookId) const;

    QVector<Book> m_books;
    QVector<Reader> m_readers;
    QVector<Loan> m_loans;
    int m_nextBookId = 1;
    int m_nextReaderId = 1;
    int m_nextLoanId = 1;
    QString m_lastError;
};
