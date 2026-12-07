#pragma once

#include <QMainWindow>
#include <memory>
#include <functional>
#include <QStringList>
#include "database/DatabaseConfig.h"

class DatabaseManager;
class QStackedWidget;
class QListWidget;
class QLabel;

class MainWindow final : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(DatabaseManager &db, QWidget *parent = nullptr);

signals:
    void logoutRequested();

private:
    void buildUi();
    void onNavChanged(int index);
    void doLogout();
    QWidget *buildStudentsPage();
    QWidget *buildRoomsPage();
    QWidget *buildAllocationsPage();
    QWidget *buildPaymentsPage();
    QWidget *buildComplaintsPage();
    QWidget *buildVisitorsPage();
    QWidget *buildLeaveRequestsPage();
    QWidget *buildReportsPage();
    QWidget *buildDataTablePage(
        const QString &title,
        const QStringList &headers,
        const std::function<QList<QStringList>(DatabaseManager &, QString *)> &loader);
    QWidget *buildPlaceholderPage(const QString &title, const QString &description);

    DatabaseManager &db_;
    QListWidget *navList_ = nullptr;
    QStackedWidget *stack_ = nullptr;
    QLabel *userLabel_ = nullptr;
};
