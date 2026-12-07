#pragma once

#include <QDate>
#include <QString>
#include <optional>

// Domain model for one student's attendance on one calendar day.
enum class AttendanceStatus { Present, Absent, Late, Excused };

inline QString attendanceStatusToString(AttendanceStatus status)
{
    switch (status) {
    case AttendanceStatus::Present: return QStringLiteral("PRESENT");
    case AttendanceStatus::Absent: return QStringLiteral("ABSENT");
    case AttendanceStatus::Late: return QStringLiteral("LATE");
    case AttendanceStatus::Excused: return QStringLiteral("EXCUSED");
    }
    return QStringLiteral("ABSENT");
}

inline std::optional<AttendanceStatus> attendanceStatusFromString(const QString &value)
{
    const QString normalized = value.trimmed().toUpper();
    if (normalized == QLatin1String("PRESENT")) return AttendanceStatus::Present;
    if (normalized == QLatin1String("ABSENT")) return AttendanceStatus::Absent;
    if (normalized == QLatin1String("LATE")) return AttendanceStatus::Late;
    if (normalized == QLatin1String("EXCUSED")) return AttendanceStatus::Excused;
    return std::nullopt;
}

struct AttendanceRecord {
    qint64 id = 0;
    qint64 studentId = 0;
    QDate date;
    AttendanceStatus status = AttendanceStatus::Present;
    std::optional<qint64> recordedByUserId;
    QString notes;
    QString studentName; // populated by joined read queries for display
    QString studentUsn;
};
