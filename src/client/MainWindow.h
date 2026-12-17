#pragma once

#include <QComboBox>
#include <QJsonArray>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QMainWindow>
#include <QPushButton>
#include <QSpinBox>
#include <QTabWidget>
#include <QTableWidget>

#include "BookInfoService.h"
#include "LibraryClient.h"

// Главное окно. Только показывает данные и передаёт действия пользователя:
// вся логика находится на сервере, обмен с ним выполняет LibraryClient.
class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);

private slots:
    // соединение с сервером
    void onReconnect();
    void onConnected();
    void onDisconnected();
    void onConnectionError(const QString& message);
    void onResponse(const QJsonObject& response);

    // действия пользователя
    void onFindBookInfo();
    void onBookInfoReady(const BookInfo& info);
    void onBookInfoFailed(const QString& message);
    void onAddBook();
    void onRemoveBook();
    void onAddReader();
    void onRemoveReader();
    void onIssueBook();
    void onReturnBook();

private:
    // построение окна
    void buildUi();
    QWidget* createBooksTab();
    QWidget* createReadersTab();
    QWidget* createLoansTab();
    void setupTable(QTableWidget* table);

    // показ данных
    void requestAll();
    void showBooks(const QJsonArray& books);
    void showReaders(const QJsonArray& readers);
    void showLoans(const QJsonArray& loans);
    int selectedId(QTableWidget* table);

    LibraryClient* m_client;
    BookInfoService* m_infoService;

    QLabel* m_statusLabel;
    QPushButton* m_reconnectButton;
    QTabWidget* m_tabs;

    // вкладка «Книги»
    QTableWidget* m_bookTable;
    QLineEdit* m_titleEdit;
    QLineEdit* m_authorEdit;
    QSpinBox* m_yearSpin;
    QSpinBox* m_copiesSpin;

    // вкладка «Читатели»
    QTableWidget* m_readerTable;
    QLineEdit* m_nameEdit;
    QLineEdit* m_phoneEdit;

    // вкладка «Выдача и возврат»
    QTableWidget* m_loanTable;
    QComboBox* m_bookCombo;
    QComboBox* m_readerCombo;
    QSpinBox* m_daysSpin;
};
