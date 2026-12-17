#include "FineCalculator.h"

int FineCalculator::calculate(const QDate& dueDate, const QDate& actualDate)
{
    // Сколько дней прошло после срока возврата
    int daysLate = static_cast<int>(dueDate.daysTo(actualDate));
    if (daysLate <= 0) {
        return 0;       // вернули вовремя - штрафа нет
    }
    return daysLate * RATE_PER_DAY;
}
