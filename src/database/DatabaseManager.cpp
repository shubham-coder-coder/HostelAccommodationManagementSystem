#include "database/DatabaseManager.h"

#include <stdexcept>
#include <string>
#include <utility>

namespace {
std::string toUtf8StdString(const QString &value)
{
    const QByteArray bytes = value.toUtf8();
    return std::string(bytes.constData(), static_cast<std::size_t>(bytes.size()));
}

QString connectorError(const sql::SQLException &exception)
{
    (void)exception;
    return QStringLiteral("Unable to connect to the database. Please verify the configuration and try again.");
}
}

DatabaseManager::DatabaseManager(DatabaseConfig config)
    : config_(std::move(config))
{
}

DatabaseManager::~DatabaseManager()
{
    disconnect();
}

bool DatabaseManager::connect(QString *errorMessage)
{
    disconnect();

    QString configurationError;
    if (!config_.validate(&configurationError)) {
        if (errorMessage) {
            *errorMessage = configurationError;
        }
        return false;
    }

    try {
        // Connector/C++ owns the driver singleton. Do not delete this pointer.
        sql::Driver *driver = sql::mysql::get_driver_instance();
        const QString url = QString("tcp://%1:%2").arg(config_.host).arg(config_.port);

        connection_.reset(driver->connect(toUtf8StdString(url),
                                          toUtf8StdString(config_.username),
                                          toUtf8StdString(config_.password)));
        connection_->setSchema(toUtf8StdString(config_.databaseName));
        connection_->setAutoCommit(true);
        ownerThread_ = QThread::currentThread();

        if (errorMessage) {
            errorMessage->clear();
        }
        return true;
    } catch (const sql::SQLException &exception) {
        connection_.reset();
        if (errorMessage) {
            *errorMessage = connectorError(exception);
        }
        return false;
    } catch (const std::exception &exception) {
        connection_.reset();
        if (errorMessage) {
            *errorMessage = QStringLiteral("Unable to connect to the database. Please verify the configuration and try again.");
        }
        return false;
    }
}

bool DatabaseManager::testConnection(QString *successMessage, QString *errorMessage)
{
    if (!connect(errorMessage)) {
        return false;
    }

    try {
        std::unique_ptr<sql::PreparedStatement> statement(
            connection_->prepareStatement("SELECT VERSION() AS server_version, DATABASE() AS database_name"));
        std::unique_ptr<sql::ResultSet> result(statement->executeQuery());

        if (!result->next()) {
            if (errorMessage) {
                *errorMessage = "MySQL connected, but the test query returned no result.";
            }
            disconnect();
            return false;
        }

        const QString version = QString::fromStdString(result->getString("server_version"));
        const QString database = QString::fromStdString(result->getString("database_name"));
        if (successMessage) {
            *successMessage = QString("Connection successful.\nMySQL server: %1\nDatabase: %2")
                                  .arg(version, database);
        }
        if (errorMessage) {
            errorMessage->clear();
        }
        return true;
    } catch (const sql::SQLException &exception) {
        if (errorMessage) {
            *errorMessage = connectorError(exception);
        }
        disconnect();
        return false;
    } catch (const std::exception &exception) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("Unable to connect to the database. Please verify the configuration and try again.");
        }
        disconnect();
        return false;
    }
}

bool DatabaseManager::isConnected() const noexcept
{
    return connection_ != nullptr;
}

void DatabaseManager::disconnect() noexcept
{
    // Application shutdown should call disconnect() in the owner thread.
    connection_.reset();
    ownerThread_ = nullptr;
}

sql::Connection &DatabaseManager::connection()
{
    if (!connection_) {
        throw std::logic_error("DatabaseManager::connection() called before connect().");
    }
    if (!ownerThread_ || QThread::currentThread() != ownerThread_) {
        throw std::logic_error(
            "MySQL connection accessed from a different thread. Create a separate DatabaseManager per thread.");
    }
    return *connection_;
}
