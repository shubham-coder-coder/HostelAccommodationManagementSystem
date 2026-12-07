#pragma once

#include "models/AttendanceRecord.h"

#include <QAbstractTableModel>
#include <vector>

// Qt model/view adapter for attendance records. It owns only the in-memory
// snapshot; database access stays in AttendanceRepository/AttendanceService.
class AttendanceTableModel final : public QAbstractTableModel
{
    Q_OBJECT
public:
    enum Column { StudentId = 0, StudentName, USN, Date, Status, Notes, ColumnCount };

    explicit AttendanceTableModel(QObject *parent = nullptr);
    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    int columnCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation,
                        int role = Qt::DisplayRole) const override;
    Qt::ItemFlags flags(const QModelIndex &index) const override;

    void setRecords(std::vector<AttendanceRecord> records);
    const AttendanceRecord *recordAt(int row) const noexcept;

private:
    std::vector<AttendanceRecord> records_;
};
