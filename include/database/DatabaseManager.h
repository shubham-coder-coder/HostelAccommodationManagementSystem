#pragma once

#include "database/DatabaseConfig.h"

#include <memory>
#include <QString>
#include <QThread>

#include <mysql/jdbc.h>

// Owns the MySQL connection. Repositories/services will use this class in
// later phases instead of opening independent connections inside GUI handlers.
class DatabaseManager
{
public:
    explicit DatabaseManager(DatabaseConfig config);
    ~DatabaseManager();

    DatabaseManager(const DatabaseManager &) = delete;
    DatabaseManager &operator=(const DatabaseManager &) = delete;

    bool connect(QString *errorMessage = nullptr);
    bool testConnection(QString *successMessage = nullptr,
                        QString *errorMessage = nullptr);
    bool isConnected() const noexcept;
    DatabaseConfig config() const { return config_; }
    void disconnect() noexcept;

    // Only call this after connect() succeeds. The reference remains owned by
    // DatabaseManager and must not be deleted by callers. Connections are
    // thread-affine: this method rejects access from any thread other than the
    // one that opened the connection. Create a separate DatabaseManager per
    // worker thread; never share a Connector/C++ connection across threads.
    sql::Connection &connection();

private:
    DatabaseConfig config_;
    std::unique_ptr<sql::Connection> connection_;
    QThread *ownerThread_ = nullptr;
};
