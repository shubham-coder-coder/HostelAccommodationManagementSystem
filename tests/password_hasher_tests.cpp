#include "common/PasswordHasher.h"

#include <QCoreApplication>
#include <QDebug>
#include <QString>

namespace {
int failures = 0;
void check(bool condition, const char *description)
{
    if (!condition) {
        qCritical() << "FAIL:" << description;
        ++failures;
    } else {
        qInfo() << "PASS:" << description;
    }
}
}

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    const QString password = QStringLiteral("Example-Strong-Passphrase-2026!");
    const QString encoded = PasswordHasher::hash(password);

    check(encoded.startsWith(QStringLiteral("pbkdf2_sha256$")), "new hashes use canonical PBKDF2-SHA256 prefix");
    check(PasswordHasher::verify(password, encoded), "generated hash verifies for the correct password");
    check(!PasswordHasher::verify(QStringLiteral("wrong-password"), encoded), "wrong password is rejected");

    QString legacy = encoded;
    legacy.replace(QStringLiteral("pbkdf2_sha256$"), QStringLiteral("pbkdf2-sha256$"));
    check(PasswordHasher::verify(password, legacy), "legacy hyphenated prefix remains verifiable");
    check(!PasswordHasher::verify(password, QStringLiteral("")), "empty stored hash is rejected");
    check(!PasswordHasher::verify(password, QStringLiteral("pbkdf2_sha256$1$abc$def")), "malformed hash is rejected");

    const QString second = PasswordHasher::hash(password);
    check(encoded != second, "random salt produces distinct hashes for the same password");

    if (failures != 0) {
        qCritical() << failures << "password-hasher test(s) failed";
        return 1;
    }
    qInfo() << "All password-hasher tests passed.";
    return 0;
}
