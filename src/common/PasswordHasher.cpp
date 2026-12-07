#include "common/PasswordHasher.h"

#include <QByteArray>
#include <QCryptographicHash>
#include <QPasswordDigestor>
#include <QRandomGenerator>
#include <QStringList>

namespace {

QByteArray base64Decode(const QString &s)
{
    return QByteArray::fromBase64(s.toUtf8(), QByteArray::Base64Encoding);
}

QString base64Encode(const QByteArray &bytes)
{
    return QString::fromLatin1(bytes.toBase64(QByteArray::Base64Encoding));
}

} // namespace

bool PasswordHasher::verify(const QString &plainPassword, const QString &storedHash)
{
    // Canonical format: pbkdf2_sha256$iterations$salt$hash.
    // The hyphenated prefix is accepted for accounts created by the earlier
    // AuthDialog implementation; new hashes always use the canonical prefix.
    const QStringList parts = storedHash.split(QLatin1Char('$'));
    if (parts.size() != 4 ||
        (parts[0] != QLatin1String("pbkdf2_sha256") &&
         parts[0] != QLatin1String("pbkdf2-sha256"))) {
        return false;
    }

    bool ok = false;
    const int iterations = parts[1].toInt(&ok);
    if (!ok || iterations < 100000 || iterations > 2000000) {
        return false;
    }

    const QByteArray salt = base64Decode(parts[2]);
    const QByteArray expected = base64Decode(parts[3]);
    if (salt.size() < 16 || expected.size() != 32) {
        return false;
    }

    const QByteArray derived = QPasswordDigestor::deriveKeyPbkdf2(
        QCryptographicHash::Sha256,
        plainPassword.toUtf8(),
        salt,
        iterations,
        expected.size());

    // Constant-time comparison avoids an early exit on the first mismatch.
    unsigned char difference = 0;
    for (qsizetype i = 0; i < expected.size(); ++i) {
        difference |= static_cast<unsigned char>(derived.at(i)) ^
                      static_cast<unsigned char>(expected.at(i));
    }
    return difference == 0;
}

QString PasswordHasher::hash(const QString &plainPassword)
{
    QByteArray salt(16, Qt::Uninitialized);
    // Fill as bytes rather than writing through a reinterpreted integer pointer.
    // QRandomGenerator::system() uses the platform's system random source.
    auto *random = QRandomGenerator::system();
    for (qsizetype i = 0; i < salt.size(); ++i) {
        salt[i] = static_cast<char>(random->generate() & 0xffu);
    }

    const QByteArray derived = QPasswordDigestor::deriveKeyPbkdf2(
        QCryptographicHash::Sha256,
        plainPassword.toUtf8(),
        salt,
        DefaultIterations,
        32);

    return QStringLiteral("pbkdf2_sha256$%1$%2$%3")
        .arg(DefaultIterations)
        .arg(base64Encode(salt), base64Encode(derived));
}
