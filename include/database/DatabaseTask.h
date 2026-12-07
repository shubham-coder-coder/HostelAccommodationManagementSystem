#pragma once

#include "database/DatabaseConfig.h"
#include "database/DatabaseManager.h"

#include <QFutureWatcher>
#include <QObject>
#include <QtConcurrent/QtConcurrentRun>
#include <functional>
#include <exception>
#include <utility>

// Executes each database operation with a fresh connection owned by its worker
// thread. Completion callbacks always run on the QObject context's thread.
template <typename T>
struct DatabaseTaskResult
{
    T value{};
    QString error;
};

template <typename T>
void runDatabaseTask(const DatabaseConfig &config,
                     QObject *context,
                     std::function<T(DatabaseManager &, QString *)> operation,
                     std::function<void(T, const QString &)> completion)
{
    if (!context)
        return;

    using Result = DatabaseTaskResult<T>;
    auto *watcher = new QFutureWatcher<Result>(context);
    QObject::connect(watcher, &QFutureWatcher<Result>::finished, context,
        [watcher, completion = std::move(completion)]() mutable {
            const Result result = watcher->result();
            watcher->deleteLater();
            completion(result.value, result.error);
        });

    watcher->setFuture(QtConcurrent::run([config, operation = std::move(operation)]() mutable {
        Result result;
        try {
            DatabaseManager workerDb(config);
            if (!workerDb.connect(&result.error))
                return result;
            result.value = operation(workerDb, &result.error);
            workerDb.disconnect();
        } catch (const std::exception &e) {
            result.error = QString::fromUtf8(e.what());
        } catch (...) {
            result.error = QStringLiteral("Unknown error in background database task.");
        }
        return result;
    }));
}
