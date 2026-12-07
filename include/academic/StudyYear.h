#pragma once

namespace StudyYear {
constexpr int firstSemester = 1;
constexpr int lastSemester = 8;

constexpr int fromSemester(int semester)
{
    return semester >= firstSemester && semester <= lastSemester ? (semester + 1) / 2 : 0;
}

constexpr const char *label(int semester)
{
    constexpr const char *years[] = {"Semester needs updating", "First year", "Second year", "Third year", "Fourth year"};
    return years[fromSemester(semester)];
}
}
