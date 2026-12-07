#pragma once
#include <QString>
#include <QRegularExpression>

namespace PersonValidation {
inline bool validName(const QString &value) {
    static const QRegularExpression pattern(QStringLiteral(R"(^\p{L}[\p{L}\p{M} .'’-]*$)"));
    return value.trimmed().size() <= 120 && pattern.match(value.trimmed()).hasMatch();
}

inline QString contact(const QString &name, const QString &phone, const QString &email = {}) {
    if (!validName(name)) return "Please enter a valid full name using letters, spaces, initials, apostrophes or hyphens.";
    const QString number = phone.trimmed();
    static const QRegularExpression phonePattern(QStringLiteral(R"(^\+?[0-9]+(?:[ -][0-9]+)*$)"));
    const int digits = number.count(QRegularExpression("[0-9]"));
    if (number.size() > 25 || digits < 7 || digits > 15 || !phonePattern.match(number).hasMatch())
        return "Please enter a valid phone number with 7 to 15 digits. Spaces, hyphens and a leading + are allowed.";
    static const QRegularExpression emailPattern(QStringLiteral(R"(^[^\s@]+@[^\s@.]+(?:\.[^\s@.]+)+$)"));
    if (!email.trimmed().isEmpty() && (email.trimmed().size() > 120 || !emailPattern.match(email.trimmed()).hasMatch()))
        return "Please enter a valid email address, such as student@example.com.";
    return {};
}

inline QString student(const QString &name, const QString &usn, const QString &phone,
                       const QString &email, const QString &department, const QString &guardian,
                       const QString &guardianPhone = {}) {
    const QString error = contact(name, phone, email);
    if (!error.isEmpty()) return error;
    static const QRegularExpression id(QStringLiteral("^[A-Za-z0-9][A-Za-z0-9/_-]{0,29}$"));
    if (!id.match(usn.trimmed()).hasMatch()) return "Please enter a valid USN (up to 30 letters, digits, /, - or _).";
    if (department.trimmed().size() > 80 || !department.contains(QRegularExpression(QStringLiteral(R"(\p{L})"))))
        return "Please enter a valid department name (up to 80 characters).";
    if (guardian.trimmed().isEmpty()) return "Guardian name is required.";
    if (!validName(guardian)) return "Please enter a valid guardian name.";
    if (!guardianPhone.trimmed().isEmpty() && !contact(name, guardianPhone).isEmpty())
        return "Please enter a valid guardian phone number with 7 to 15 digits.";
    return {};
}
}
