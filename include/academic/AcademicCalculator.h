#pragma once

#include <QVector>
#include <QString>
#include <optional>

// Small, deterministic academic calculations kept independent of the GUI/DB layer.
struct GradeResult {
    QString letter;
    double gradePoint = 0.0;
};

class AcademicCalculator final {
public:
    // Karnataka-style 10-point scale, configurable by replacing this mapping if
    // the institution's official regulations differ. Invalid marks are rejected.
    static std::optional<GradeResult> gradeForMarks(double marks)
    {
        if (marks < 0.0 || marks > 100.0) return std::nullopt;
        if (marks >= 90.0) return GradeResult{QStringLiteral("O"), 10.0};
        if (marks >= 80.0) return GradeResult{QStringLiteral("A+"), 9.0};
        if (marks >= 70.0) return GradeResult{QStringLiteral("A"), 8.0};
        if (marks >= 60.0) return GradeResult{QStringLiteral("B+"), 7.0};
        if (marks >= 55.0) return GradeResult{QStringLiteral("B"), 6.0};
        if (marks >= 50.0) return GradeResult{QStringLiteral("C"), 5.0};
        if (marks >= 40.0) return GradeResult{QStringLiteral("P"), 4.0};
        return GradeResult{QStringLiteral("F"), 0.0};
    }

    // GPA is credit-weighted. Returns nullopt for empty input, non-positive
    // credits, or invalid grade points (0..10 expected).
    static std::optional<double> calculateGpa(const QVector<double> &gradePoints,
                                                const QVector<double> &credits)
    {
        if (gradePoints.isEmpty() || gradePoints.size() != credits.size()) return std::nullopt;
        double weighted = 0.0;
        double totalCredits = 0.0;
        for (qsizetype i = 0; i < gradePoints.size(); ++i) {
            const double gp = gradePoints.at(i);
            const double credit = credits.at(i);
            if (gp < 0.0 || gp > 10.0 || credit <= 0.0) return std::nullopt;
            weighted += gp * credit;
            totalCredits += credit;
        }
        if (totalCredits <= 0.0) return std::nullopt;
        return weighted / totalCredits;
    }
};
