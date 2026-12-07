#include "models/AttendanceTableModel.h"

#include <QBrush>
#include <QColor>
#include <utility>

AttendanceTableModel::AttendanceTableModel(QObject *parent)
    : QAbstractTableModel(parent)
{
}

int AttendanceTableModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : static_cast<int>(records_.size());
}

int AttendanceTableModel::columnCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : ColumnCount;
}

QVariant AttendanceTableModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= rowCount() ||
        index.column() < 0 || index.column() >= ColumnCount)
        return {};

    const auto &record = records_.at(static_cast<std::size_t>(index.row()));
    if (role == Qt::TextAlignmentRole && index.column() == StudentId)
        return static_cast<int>(Qt::AlignRight | Qt::AlignVCenter);
    if (role == Qt::ToolTipRole && index.column() == Notes)
        return record.notes;
    if (role == Qt::BackgroundRole && index.column() == Status) {
        switch (record.status) {
        case AttendanceStatus::Present: return QBrush(QColor(209, 231, 221));
        case AttendanceStatus::Absent: return QBrush(QColor(248, 215, 218));
        case AttendanceStatus::Late: return QBrush(QColor(255, 243, 205));
        case AttendanceStatus::Excused: return QBrush(QColor(207, 226, 255));
        }
    }
    if (role != Qt::DisplayRole) return {};

    switch (index.column()) {
    case StudentId: return record.studentId;
    case StudentName: return record.studentName;
    case USN: return record.studentUsn;
    case Date: return record.date.isValid() ? record.date.toString(Qt::ISODate) : QString();
    case Status: return attendanceStatusToString(record.status);
    case Notes: return record.notes;
    default: return {};
    }
}

QVariant AttendanceTableModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (role != Qt::DisplayRole) return {};
    if (orientation == Qt::Vertical) return section + 1;
    static const char *headers[] = {"Student ID", "Student name", "USN", "Date", "Attendance", "Notes"};
    if (section < 0 || section >= ColumnCount) return {};
    return QString::fromLatin1(headers[section]);
}

Qt::ItemFlags AttendanceTableModel::flags(const QModelIndex &index) const
{
    if (!index.isValid()) return Qt::NoItemFlags;
    return Qt::ItemIsEnabled | Qt::ItemIsSelectable;
}

void AttendanceTableModel::setRecords(std::vector<AttendanceRecord> records)
{
    beginResetModel();
    records_ = std::move(records);
    endResetModel();
}

const AttendanceRecord *AttendanceTableModel::recordAt(int row) const noexcept
{
    if (row < 0 || row >= static_cast<int>(records_.size())) return nullptr;
    return &records_[static_cast<std::size_t>(row)];
}
