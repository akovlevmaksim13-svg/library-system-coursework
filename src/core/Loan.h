#pragma once

#include <QDate>

// Выдача книги читателю
struct Loan {
    int id = 0;
    int bookId = 0;
    int readerId = 0;
    QDate issueDate;        // дата выдачи
    QDate dueDate;          // срок возврата
    QDate returnDate;       // дата возврата (пустая, пока книга на руках)
    bool returned = false;  // true, если книга уже возвращена
};
