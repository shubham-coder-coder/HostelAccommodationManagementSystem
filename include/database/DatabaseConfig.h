#pragma once

#include <QString>
#include <QtGlobal>

// Holds connection settings only. Passwords are loaded from a local INI file,
// never embedded in C++ source code.
struct DatabaseConfig
{
    QString host;
    quint16 port = 3306;
    QString databaseName;
    QString username;
    QString password;
    QString configFilePath;

    static DatabaseConfig load(const QString &filePath = QString());
    bool validate(QString *errorMessage = nullptr) const;
};
