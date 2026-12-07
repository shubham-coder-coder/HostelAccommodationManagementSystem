#pragma once

#include <QString>

// PBKDF2-SHA256 password hashing compatible with the seed data format:
// pbkdf2_sha256$<iterations>$<base64-salt>$<base64-hash>
// Uses Qt Network's QPasswordDigestor (available with Qt6::Network).
class PasswordHasher
{
public:
    // Verify a plain-text password against a stored hash string.
    static bool verify(const QString &plainPassword, const QString &storedHash);

    // Create a new hash suitable for storage (uses random salt + 310000 iterations).
    static QString hash(const QString &plainPassword);

    static constexpr int DefaultIterations = 310000;
};
