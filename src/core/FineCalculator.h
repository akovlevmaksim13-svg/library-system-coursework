#pragma once

#include <QDate>

// Расчёт штрафа за просрочку возврата книги
class FineCalculator {
public:
    static constexpr int RATE_PER_DAY = 5;   // рублей за каждый день просрочки

    // dueDate - срок возврата, actualDate - дата фактического возврата
    static int calculate(const QDate& dueDate, const QDate& actualDate);
};
