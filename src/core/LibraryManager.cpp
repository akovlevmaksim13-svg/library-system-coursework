#include "LibraryManager.h"

#include "FineCalculator.h"

// ====================== Книги ======================

int LibraryManager::addBook(const QString& title, const QString& author, int year, int copies)
{
    if (title.trimmed().isEmpty()) {
        m_lastError = "Название книги не может быть пустым";
        return -1;
    }
    if (year != 0 && (year < 1000 || year > 2100)) {
        m_lastError = "Некорректный год издания";
        return -1;
    }
    if (copies < 1 || copies > 100) {
        m_lastError = "Число экземпляров должно быть от 1 до 100";
        return -1;
    }

    Book book;
    book.id = m_nextBookId;
    m_nextBookId++;
    book.title = title.trimmed();
    book.author = author.trimmed();
    book.year = year;
    book.copies = copies;
    m_books.append(book);
    return book.id;
}

bool LibraryManager::removeBook(int bookId)
{
    for (int i = 0; i < m_books.size(); ++i) {
        if (m_books[i].id == bookId) {
            if (activeLoansOfBook(bookId) > 0) {
                m_lastError = "Нельзя удалить книгу: она выдана читателям";
                return false;
            }
            m_books.remove(i);
            return true;
        }
    }
    m_lastError = "Книга не найдена";
    return false;
}

int LibraryManager::availableCopies(int bookId) const
{
    const Book* book = findBook(bookId);
    if (book == nullptr) {
        return 0;
    }
    return book->copies - activeLoansOfBook(bookId);
}

// ====================== Читатели ======================

int LibraryManager::addReader(const QString& name, const QString& phone)
{
    if (name.trimmed().isEmpty()) {
        m_lastError = "ФИО читателя не может быть пустым";
        return -1;
    }

    Reader reader;
    reader.id = m_nextReaderId;
    m_nextReaderId++;
    reader.name = name.trimmed();
    reader.phone = phone.trimmed();
    m_readers.append(reader);
    return reader.id;
}

bool LibraryManager::removeReader(int readerId)
{
    for (int i = 0; i < m_readers.size(); ++i) {
        if (m_readers[i].id == readerId) {
            if (activeLoansOf(readerId) > 0) {
                m_lastError = "Нельзя удалить читателя: у него есть книги на руках";
                return false;
            }
            m_readers.remove(i);
            return true;
        }
    }
    m_lastError = "Читатель не найден";
    return false;
}

int LibraryManager::activeLoansOf(int readerId) const
{
    int count = 0;
    for (const Loan& loan : m_loans) {
        if (loan.readerId == readerId && !loan.returned) {
            count++;
        }
    }
    return count;
}

// ====================== Выдача и возврат ======================

int LibraryManager::issueBook(int bookId, int readerId, const QDate& date, int days)
{
    if (findBook(bookId) == nullptr) {
        m_lastError = "Книга не найдена";
        return -1;
    }
    if (findReader(readerId) == nullptr) {
        m_lastError = "Читатель не найден";
        return -1;
    }
    if (days < 1 || days > MAX_DAYS) {
        m_lastError = "Срок выдачи должен быть от 1 до 60 дней";
        return -1;
    }
    if (availableCopies(bookId) <= 0) {
        m_lastError = "Нет свободных экземпляров этой книги";
        return -1;
    }
    if (activeLoansOf(readerId) >= MAX_LOANS) {
        m_lastError = "У читателя уже 3 книги на руках";
        return -1;
    }
    for (const Loan& loan : m_loans) {
        if (loan.bookId == bookId && loan.readerId == readerId && !loan.returned) {
            m_lastError = "Эта книга уже выдана этому читателю";
            return -1;
        }
    }

    Loan loan;
    loan.id = m_nextLoanId;
    m_nextLoanId++;
    loan.bookId = bookId;
    loan.readerId = readerId;
    loan.issueDate = date;
    loan.dueDate = date.addDays(days);
    m_loans.append(loan);
    return loan.id;
}

int LibraryManager::returnBook(int loanId, const QDate& date)
{
    for (int i = 0; i < m_loans.size(); ++i) {
        if (m_loans[i].id == loanId) {
            if (m_loans[i].returned) {
                m_lastError = "Книга уже возвращена";
                return -1;
            }
            m_loans[i].returned = true;
            m_loans[i].returnDate = date;
            return FineCalculator::calculate(m_loans[i].dueDate, date);
        }
    }
    m_lastError = "Запись о выдаче не найдена";
    return -1;
}

bool LibraryManager::isOverdue(const Loan& loan, const QDate& today) const
{
    return !loan.returned && loan.dueDate < today;
}

// ====================== Доступ к данным ======================

const Book* LibraryManager::findBook(int bookId) const
{
    for (int i = 0; i < m_books.size(); ++i) {
        if (m_books[i].id == bookId) {
            return &m_books[i];
        }
    }
    return nullptr;
}

const Reader* LibraryManager::findReader(int readerId) const
{
    for (int i = 0; i < m_readers.size(); ++i) {
        if (m_readers[i].id == readerId) {
            return &m_readers[i];
        }
    }
    return nullptr;
}

void LibraryManager::setData(const QVector<Book>& books, const QVector<Reader>& readers,
                             const QVector<Loan>& loans)
{
    m_books = books;
    m_readers = readers;
    m_loans = loans;

    // Следующий номер = самый большой существующий + 1
    m_nextBookId = 1;
    for (const Book& b : m_books) {
        if (b.id >= m_nextBookId) m_nextBookId = b.id + 1;
    }
    m_nextReaderId = 1;
    for (const Reader& r : m_readers) {
        if (r.id >= m_nextReaderId) m_nextReaderId = r.id + 1;
    }
    m_nextLoanId = 1;
    for (const Loan& l : m_loans) {
        if (l.id >= m_nextLoanId) m_nextLoanId = l.id + 1;
    }
}

int LibraryManager::activeLoansOfBook(int bookId) const
{
    int count = 0;
    for (const Loan& loan : m_loans) {
        if (loan.bookId == bookId && !loan.returned) {
            count++;
        }
    }
    return count;
}
