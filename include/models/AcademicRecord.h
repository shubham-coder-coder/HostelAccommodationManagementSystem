#pragma once

#include <QString>
#include <QDateTime>

struct AcademicRecord {
    qint64 recordId = 0;
    qint64 studentId = 0;
    QString studentName;
    QString studentUsn;
    QString courseCode;
    QString courseName;
    double credits = 3.0;
    double marks = 0.0;
    double gradePoint = 0.0;
    QString letterGrade = "F";
    int semester = 1;
    QString academicYear = "2026-27";
    qint64 recordedByUserId = 0;
    QDateTime recordedAt;
};
