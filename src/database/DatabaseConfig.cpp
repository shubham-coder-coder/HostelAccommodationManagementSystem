#include "database/DatabaseConfig.h"

#include <QCoreApplication>
#include <QFileInfo>
#include <QSettings>

DatabaseConfig DatabaseConfig::load(const QString &filePath)
{
    DatabaseConfig config;
    config.configFilePath = filePath.isEmpty()
        ? QCoreApplication::applicationDirPath() + "/config/database.ini"
        : filePath;

    QSettings settings(config.configFilePath, QSettings::IniFormat);
    config.host = settings.value("mysql/host", "127.0.0.1").toString().trimmed();

    const int configuredPort = settings.value("mysql/port", 3306).toInt();
    if (configuredPort > 0 && configuredPort <= 65535) {
        config.port = static_cast<quint16>(configuredPort);
    } else {
        config.port = 0;
    }

    config.databaseName = settings.value("mysql/database").toString().trimmed();
    config.username = settings.value("mysql/username").toString().trimmed();
    config.password = settings.value("mysql/password").toString();

    return config;
}

bool DatabaseConfig::validate(QString *errorMessage) const
{
    QString problem;

    if (!QFileInfo::exists(configFilePath)) {
        problem = QString(
                      "Database configuration file was not found:\n%1\n\n"
                      "Create config/database.ini beside the application executable "
                      "and fill in your local MySQL settings.")
                      .arg(configFilePath);
    } else if (host.isEmpty()) {
        problem = "The MySQL host is empty in config/database.ini.";
    } else if (port == 0) {
        problem = "The MySQL port must be between 1 and 65535.";
    } else if (databaseName.isEmpty()) {
        problem = "The database name is empty in config/database.ini.";
    } else if (username.isEmpty()) {
        problem = "The MySQL username is empty in config/database.ini.";
    } else if (password.trimmed().isEmpty()) {
        problem = "The MySQL password is empty in config/database.ini.";
    } else if (password == "REPLACE_WITH_YOUR_LOCAL_DATABASE_PASSWORD") {
        problem = "Replace the example password in config/database.ini with your local MySQL application-user password.";
    }

    if (errorMessage) {
        *errorMessage = problem;
    }

    return problem.isEmpty();
}
