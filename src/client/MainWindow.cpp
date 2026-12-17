#include "MainWindow.h"

#include <QDate>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QMessageBox>
#include <QVBoxLayout>

#include "Config.h"

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent)
{
    m_client = new LibraryClient(this);
    m_infoService = new BookInfoService(this);

    buildUi();

    // Связываем сигналы объектов со слотами окна
    connect(m_client, &LibraryClient::connected, this, &MainWindow::onConnected);
    connect(m_client, &LibraryClient::disconnected, this, &MainWindow::onDisconnected);
    connect(m_client, &LibraryClient::connectionError, this, &MainWindow::onConnectionError);
    connect(m_client, &LibraryClient::responseReceived, this, &MainWindow::onResponse);
    connect(m_infoService, &BookInfoService::infoReady, this, &MainWindow::onBookInfoReady);
    connect(m_infoService, &BookInfoService::failed, this, &MainWindow::onBookInfoFailed);
    connect(m_reconnectButton, &QPushButton::clicked, this, &MainWindow::onReconnect);

    // Сразу пробуем подключиться к серверу
    m_tabs->setEnabled(false);
    m_client->connectToServer(DEFAULT_HOST, DEFAULT_PORT);
}

// ====================== Построение окна ======================

void MainWindow::buildUi()
{
    setWindowTitle("Учёт книг в библиотеке");
    resize(900, 600);

    QWidget* central = new QWidget(this);
    QVBoxLayout* mainLayout = new QVBoxLayout(central);

    // Верхняя строка: состояние соединения и кнопка
    QHBoxLayout* topLayout = new QHBoxLayout;
    m_statusLabel = new QLabel("Нет соединения с сервером", this);
    m_reconnectButton = new QPushButton("Подключиться", this);
    topLayout->addWidget(m_statusLabel, 1);
    topLayout->addWidget(m_reconnectButton);
    mainLayout->addLayout(topLayout);

    // Три вкладки
    m_tabs = new QTabWidget(this);
    m_tabs->addTab(createBooksTab(), "Книги");
    m_tabs->addTab(createReadersTab(), "Читатели");
    m_tabs->addTab(createLoansTab(), "Выдача и возврат");
    mainLayout->addWidget(m_tabs);

    setCentralWidget(central);
}

// Общие настройки всех таблиц
void MainWindow::setupTable(QTableWidget* table)
{
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);          // нельзя править ячейки
    table->setSelectionBehavior(QAbstractItemView::SelectRows);         // выделяется вся строка
    table->setSelectionMode(QAbstractItemView::SingleSelection);        // одна строка
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
}

QWidget* MainWindow::createBooksTab()
{
    QWidget* page = new QWidget(this);
    QVBoxLayout* layout = new QVBoxLayout(page);

    m_bookTable = new QTableWidget(0, 6, page);
    m_bookTable->setHorizontalHeaderLabels(
        QStringList() << "ID" << "Название" << "Автор" << "Год" << "Экземпляров" << "Свободно");
    setupTable(m_bookTable);
    layout->addWidget(m_bookTable);

    // Панель ввода данных новой книги
    m_titleEdit = new QLineEdit(page);
    m_authorEdit = new QLineEdit(page);
    m_yearSpin = new QSpinBox(page);
    m_yearSpin->setRange(0, 2100);
    m_yearSpin->setSpecialValueText("не указан");
    m_copiesSpin = new QSpinBox(page);
    m_copiesSpin->setRange(1, 100);

    QPushButton* findButton = new QPushButton("Найти в Open Library", page);
    QPushButton* addButton = new QPushButton("Добавить книгу", page);
    QPushButton* removeButton = new QPushButton("Удалить выбранную", page);

    QGridLayout* form = new QGridLayout;
    form->addWidget(new QLabel("Название:"), 0, 0);
    form->addWidget(m_titleEdit, 0, 1);
    form->addWidget(findButton, 0, 2);
    form->addWidget(new QLabel("Автор:"), 1, 0);
    form->addWidget(m_authorEdit, 1, 1);
    form->addWidget(new QLabel("Год:"), 2, 0);
    form->addWidget(m_yearSpin, 2, 1);
    form->addWidget(new QLabel("Экземпляров:"), 3, 0);
    form->addWidget(m_copiesSpin, 3, 1);
    form->addWidget(addButton, 3, 2);
    form->addWidget(removeButton, 4, 2);
    layout->addLayout(form);

    connect(findButton, &QPushButton::clicked, this, &MainWindow::onFindBookInfo);
    connect(addButton, &QPushButton::clicked, this, &MainWindow::onAddBook);
    connect(removeButton, &QPushButton::clicked, this, &MainWindow::onRemoveBook);
    return page;
}

QWidget* MainWindow::createReadersTab()
{
    QWidget* page = new QWidget(this);
    QVBoxLayout* layout = new QVBoxLayout(page);

    m_readerTable = new QTableWidget(0, 4, page);
    m_readerTable->setHorizontalHeaderLabels(
        QStringList() << "ID" << "ФИО" << "Телефон" << "Книг на руках");
    setupTable(m_readerTable);
    layout->addWidget(m_readerTable);

    m_nameEdit = new QLineEdit(page);
    m_phoneEdit = new QLineEdit(page);
    QPushButton* addButton = new QPushButton("Добавить читателя", page);
    QPushButton* removeButton = new QPushButton("Удалить выбранного", page);

    QGridLayout* form = new QGridLayout;
    form->addWidget(new QLabel("ФИО:"), 0, 0);
    form->addWidget(m_nameEdit, 0, 1);
    form->addWidget(addButton, 0, 2);
    form->addWidget(new QLabel("Телефон:"), 1, 0);
    form->addWidget(m_phoneEdit, 1, 1);
    form->addWidget(removeButton, 1, 2);
    layout->addLayout(form);

    connect(addButton, &QPushButton::clicked, this, &MainWindow::onAddReader);
    connect(removeButton, &QPushButton::clicked, this, &MainWindow::onRemoveReader);
    return page;
}

QWidget* MainWindow::createLoansTab()
{
    QWidget* page = new QWidget(this);
    QVBoxLayout* layout = new QVBoxLayout(page);

    m_loanTable = new QTableWidget(0, 7, page);
    m_loanTable->setHorizontalHeaderLabels(
        QStringList() << "ID" << "Книга" << "Читатель" << "Выдана" << "Вернуть до"
                      << "Возвращена" << "Штраф, руб.");
    setupTable(m_loanTable);
    layout->addWidget(m_loanTable);

    m_bookCombo = new QComboBox(page);
    m_readerCombo = new QComboBox(page);
    m_daysSpin = new QSpinBox(page);
    m_daysSpin->setRange(1, 60);
    m_daysSpin->setValue(14);
    m_daysSpin->setSuffix(" дн.");
    QPushButton* issueButton = new QPushButton("Выдать книгу", page);
    QPushButton* returnButton = new QPushButton("Принять возврат (выбранная строка)", page);

    QGridLayout* form = new QGridLayout;
    form->addWidget(new QLabel("Книга:"), 0, 0);
    form->addWidget(m_bookCombo, 0, 1);
    form->addWidget(new QLabel("Читатель:"), 1, 0);
    form->addWidget(m_readerCombo, 1, 1);
    form->addWidget(new QLabel("Срок:"), 2, 0);
    form->addWidget(m_daysSpin, 2, 1);
    form->addWidget(issueButton, 2, 2);
    form->addWidget(returnButton, 3, 2);
    layout->addLayout(form);

    connect(issueButton, &QPushButton::clicked, this, &MainWindow::onIssueBook);
    connect(returnButton, &QPushButton::clicked, this, &MainWindow::onReturnBook);
    return page;
}

// ====================== Соединение с сервером ======================

void MainWindow::onReconnect()
{
    m_statusLabel->setText("Подключение...");
    m_client->connectToServer(DEFAULT_HOST, DEFAULT_PORT);
}

void MainWindow::onConnected()
{
    m_statusLabel->setText("Подключено к серверу " + DEFAULT_HOST + ":" + QString::number(DEFAULT_PORT));
    m_tabs->setEnabled(true);
    requestAll();
}

void MainWindow::onDisconnected()
{
    m_statusLabel->setText("Соединение с сервером потеряно");
    m_tabs->setEnabled(false);
}

void MainWindow::onConnectionError(const QString& message)
{
    m_statusLabel->setText("Ошибка соединения: " + message);
    m_tabs->setEnabled(false);
}

// Запросить у сервера все данные для таблиц
void MainWindow::requestAll()
{
    QJsonObject request;
    request["action"] = "getAll";
    m_client->sendRequest(request);
}

// Пришёл ответ сервера
void MainWindow::onResponse(const QJsonObject& response)
{
    if (!response["ok"].toBool()) {
        QMessageBox::warning(this, "Ошибка", response["error"].toString());
        return;
    }

    QString action = response["action"].toString();
    if (action == "getAll") {
        showBooks(response["books"].toArray());
        showReaders(response["readers"].toArray());
        showLoans(response["loans"].toArray());
        return;
    }

    // Остальные команды изменили данные: очищаем поля ввода и обновляем таблицы
    if (action == "addBook") {
        m_titleEdit->clear();
        m_authorEdit->clear();
        m_yearSpin->setValue(0);
        m_copiesSpin->setValue(1);
    } else if (action == "addReader") {
        m_nameEdit->clear();
        m_phoneEdit->clear();
    } else if (action == "returnBook") {
        int fine = response["fine"].toInt();
        if (fine > 0) {
            QMessageBox::information(this, "Возврат",
                                     "Книга возвращена с просрочкой. Штраф: "
                                     + QString::number(fine) + " руб.");
        }
    }
    requestAll();
}

// ====================== Показ данных в таблицах ======================

// Дата из строки "гггг-мм-дд" в вид "дд.мм.гггг"
static QString formatDate(const QString& iso)
{
    QDate date = QDate::fromString(iso, Qt::ISODate);
    if (!date.isValid()) {
        return "";
    }
    return date.toString("dd.MM.yyyy");
}

void MainWindow::showBooks(const QJsonArray& books)
{
    m_bookTable->setRowCount(books.size());
    m_bookCombo->clear();

    for (int row = 0; row < books.size(); ++row) {
        QJsonObject b = books.at(row).toObject();
        int year = b["year"].toInt();
        int available = b["available"].toInt();

        m_bookTable->setItem(row, 0, new QTableWidgetItem(QString::number(b["id"].toInt())));
        m_bookTable->setItem(row, 1, new QTableWidgetItem(b["title"].toString()));
        m_bookTable->setItem(row, 2, new QTableWidgetItem(b["author"].toString()));
        m_bookTable->setItem(row, 3, new QTableWidgetItem(year > 0 ? QString::number(year) : ""));
        m_bookTable->setItem(row, 4, new QTableWidgetItem(QString::number(b["copies"].toInt())));
        m_bookTable->setItem(row, 5, new QTableWidgetItem(QString::number(available)));

        // Если свободных экземпляров нет - строка оранжевая
        if (available == 0) {
            for (int col = 0; col < 6; ++col) {
                m_bookTable->item(row, col)->setBackground(QColor(255, 220, 170));
                m_bookTable->item(row, col)->setForeground(QColor(Qt::black));
            }
        }

        // Список книг для выдачи (второй параметр - ID книги)
        m_bookCombo->addItem(b["title"].toString() + " (свободно: " + QString::number(available) + ")",
                             b["id"].toInt());
    }
}

void MainWindow::showReaders(const QJsonArray& readers)
{
    m_readerTable->setRowCount(readers.size());
    m_readerCombo->clear();

    for (int row = 0; row < readers.size(); ++row) {
        QJsonObject r = readers.at(row).toObject();
        m_readerTable->setItem(row, 0, new QTableWidgetItem(QString::number(r["id"].toInt())));
        m_readerTable->setItem(row, 1, new QTableWidgetItem(r["name"].toString()));
        m_readerTable->setItem(row, 2, new QTableWidgetItem(r["phone"].toString()));
        m_readerTable->setItem(row, 3, new QTableWidgetItem(QString::number(r["loans"].toInt())));

        m_readerCombo->addItem(r["name"].toString(), r["id"].toInt());
    }
}

void MainWindow::showLoans(const QJsonArray& loans)
{
    m_loanTable->setRowCount(loans.size());

    for (int row = 0; row < loans.size(); ++row) {
        QJsonObject l = loans.at(row).toObject();
        m_loanTable->setItem(row, 0, new QTableWidgetItem(QString::number(l["id"].toInt())));
        m_loanTable->setItem(row, 1, new QTableWidgetItem(l["title"].toString()));
        m_loanTable->setItem(row, 2, new QTableWidgetItem(l["reader"].toString()));
        m_loanTable->setItem(row, 3, new QTableWidgetItem(formatDate(l["issueDate"].toString())));
        m_loanTable->setItem(row, 4, new QTableWidgetItem(formatDate(l["dueDate"].toString())));
        m_loanTable->setItem(row, 5, new QTableWidgetItem(formatDate(l["returnDate"].toString())));
        m_loanTable->setItem(row, 6, new QTableWidgetItem(QString::number(l["fine"].toInt())));

        // Просроченные выдачи подсвечиваем красным
        if (l["overdue"].toBool()) {
            for (int col = 0; col < 7; ++col) {
                m_loanTable->item(row, col)->setBackground(QColor(255, 200, 200));
                m_loanTable->item(row, col)->setForeground(QColor(Qt::black));
            }
        }
    }
}

// ID из первой ячейки выделенной строки (или -1, если ничего не выбрано)
int MainWindow::selectedId(QTableWidget* table)
{
    int row = table->currentRow();
    if (row < 0) {
        return -1;
    }
    return table->item(row, 0)->text().toInt();
}

// ====================== Действия пользователя ======================

void MainWindow::onFindBookInfo()
{
    if (m_titleEdit->text().trimmed().isEmpty()) {
        QMessageBox::information(this, "Поиск", "Сначала введите название книги.");
        return;
    }
    m_statusLabel->setText("Запрос к Open Library...");
    m_infoService->search(m_titleEdit->text().trimmed());
}

void MainWindow::onBookInfoReady(const BookInfo& info)
{
    m_titleEdit->setText(info.title);
    m_authorEdit->setText(info.author);
    m_yearSpin->setValue(info.year);
    m_statusLabel->setText("Поля заполнены по данным Open Library");
}

void MainWindow::onBookInfoFailed(const QString& message)
{
    m_statusLabel->setText(message);
}

void MainWindow::onAddBook()
{
    QJsonObject request;
    request["action"] = "addBook";
    request["title"] = m_titleEdit->text();
    request["author"] = m_authorEdit->text();
    request["year"] = m_yearSpin->value();
    request["copies"] = m_copiesSpin->value();
    m_client->sendRequest(request);
}

void MainWindow::onRemoveBook()
{
    int id = selectedId(m_bookTable);
    if (id < 0) {
        QMessageBox::information(this, "Удаление", "Выберите книгу в таблице.");
        return;
    }
    QJsonObject request;
    request["action"] = "removeBook";
    request["id"] = id;
    m_client->sendRequest(request);
}

void MainWindow::onAddReader()
{
    QJsonObject request;
    request["action"] = "addReader";
    request["name"] = m_nameEdit->text();
    request["phone"] = m_phoneEdit->text();
    m_client->sendRequest(request);
}

void MainWindow::onRemoveReader()
{
    int id = selectedId(m_readerTable);
    if (id < 0) {
        QMessageBox::information(this, "Удаление", "Выберите читателя в таблице.");
        return;
    }
    QJsonObject request;
    request["action"] = "removeReader";
    request["id"] = id;
    m_client->sendRequest(request);
}

void MainWindow::onIssueBook()
{
    if (m_bookCombo->count() == 0 || m_readerCombo->count() == 0) {
        QMessageBox::information(this, "Выдача", "Добавьте хотя бы одну книгу и одного читателя.");
        return;
    }
    QJsonObject request;
    request["action"] = "issueBook";
    request["bookId"] = m_bookCombo->currentData().toInt();
    request["readerId"] = m_readerCombo->currentData().toInt();
    request["days"] = m_daysSpin->value();
    m_client->sendRequest(request);
}

void MainWindow::onReturnBook()
{
    int id = selectedId(m_loanTable);
    if (id < 0) {
        QMessageBox::information(this, "Возврат", "Выберите запись о выдаче в таблице.");
        return;
    }
    QJsonObject request;
    request["action"] = "returnBook";
    request["loanId"] = id;
    m_client->sendRequest(request);
}
