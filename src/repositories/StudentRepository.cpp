#include "repositories/StudentRepository.h"

#include "common/Types.h"

#include <memory>

namespace {
QString sqlError(const sql::SQLException &ex)
{
    (void)ex;
    return QStringLiteral("Database operation failed. Please try again or contact an administrator.");
}

std::optional<QDate> readDate(sql::ResultSet &rs, const char *col)
{
    if (rs.isNull(col)) return std::nullopt;
    const std::string s = rs.getString(col);
    const QDate d = QDate::fromString(QString::fromStdString(s), Qt::ISODate);
    return d.isValid() ? std::optional<QDate>(d) : std::nullopt;
}
}

StudentRepository::StudentRepository(DatabaseManager &db)
    : db_(db)
{
}

Student StudentRepository::mapRow(sql::ResultSet &rs)
{
    Student s;
    s.setId(rs.getInt64("student_id"));
    if (!rs.isNull("user_id")) {
        s.setUserId(rs.getInt64("user_id"));
    }
    s.setFullName(QString::fromStdString(rs.getString("full_name")));
    s.setUsn(QString::fromStdString(rs.getString("usn")));
    s.setGender(genderFromString(QString::fromStdString(rs.getString("gender")))
                    .value_or(Gender::PreferNotToSay));
    s.setDateOfBirth(readDate(rs, "date_of_birth"));
    s.setPhone(QString::fromStdString(rs.getString("phone")));
    if (!rs.isNull("email")) {
        s.setEmail(QString::fromStdString(rs.getString("email")));
    }
    if (!rs.isNull("address")) {
        s.setAddress(QString::fromStdString(rs.getString("address")));
    }
    s.setDepartment(QString::fromStdString(rs.getString("department")));
    if (!rs.isNull("semester")) {
        s.setSemester(rs.getInt("semester"));
    }
    if (!rs.isNull("guardian_name")) {
        s.setGuardianName(QString::fromStdString(rs.getString("guardian_name")));
    }
    if (!rs.isNull("guardian_phone")) {
        s.setGuardianPhone(QString::fromStdString(rs.getString("guardian_phone")));
    }
    const auto adm = readDate(rs, "admission_date");
    if (adm) s.setAdmissionDate(*adm);
    s.setStatus(studentStatusFromString(QString::fromStdString(rs.getString("status")))
                    .value_or(StudentStatus::Active));
    return s;
}

std::optional<Student> StudentRepository::findById(qint64 studentId, QString *error)
{
    try {
        if (!db_.isConnected() && !db_.connect(error)) return std::nullopt;
        std::unique_ptr<sql::PreparedStatement> stmt(
            db_.connection().prepareStatement(
                "SELECT * FROM students WHERE student_id = ? LIMIT 1"));
        stmt->setInt64(1, studentId);
        std::unique_ptr<sql::ResultSet> rs(stmt->executeQuery());
        if (!rs->next()) return std::nullopt;
        return mapRow(*rs);
    } catch (const sql::SQLException &ex) {
        if (error) *error = sqlError(ex);
        return std::nullopt;
    }
}

std::optional<Student> StudentRepository::findByUsn(const QString &usn, QString *error)
{
    try {
        if (!db_.isConnected() && !db_.connect(error)) return std::nullopt;
        std::unique_ptr<sql::PreparedStatement> stmt(
            db_.connection().prepareStatement(
                "SELECT * FROM students WHERE usn = ? LIMIT 1"));
        stmt->setString(1, usn.trimmed().toUpper().toStdString());
        std::unique_ptr<sql::ResultSet> rs(stmt->executeQuery());
        if (!rs->next()) return std::nullopt;
        return mapRow(*rs);
    } catch (const sql::SQLException &ex) {
        if (error) *error = sqlError(ex);
        return std::nullopt;
    }
}

std::optional<Student> StudentRepository::findByUserId(qint64 userId, QString *error)
{
    try {
        if (!db_.isConnected() && !db_.connect(error)) return std::nullopt;
        std::unique_ptr<sql::PreparedStatement> stmt(
            db_.connection().prepareStatement(
                "SELECT * FROM students WHERE user_id = ? LIMIT 1"));
        stmt->setInt64(1, userId);
        std::unique_ptr<sql::ResultSet> rs(stmt->executeQuery());
        if (!rs->next()) return std::nullopt;
        return mapRow(*rs);
    } catch (const sql::SQLException &ex) {
        if (error) *error = sqlError(ex);
        return std::nullopt;
    }
}

std::vector<Student> StudentRepository::listAll(bool activeOnly, QString *error)
{
    std::vector<Student> result;
    try {
        if (!db_.isConnected() && !db_.connect(error)) return result;
        const char *sql = activeOnly
            ? "SELECT * FROM active_students WHERE status = 'ACTIVE' ORDER BY full_name"
            : "SELECT * FROM students ORDER BY full_name";
        std::unique_ptr<sql::Statement> stmt(db_.connection().createStatement());
        std::unique_ptr<sql::ResultSet> rs(stmt->executeQuery(sql));
        while (rs->next()) {
            result.push_back(mapRow(*rs));
        }
    } catch (const sql::SQLException &ex) {
        if (error) *error = sqlError(ex);
    }
    return result;
}

std::vector<Student> StudentRepository::search(const QString &query, QString *error)
{
    std::vector<Student> result;
    try {
        if (!db_.isConnected() && !db_.connect(error)) return result;
        std::unique_ptr<sql::PreparedStatement> stmt(
            db_.connection().prepareStatement(
                "SELECT * FROM active_students WHERE full_name LIKE ? OR usn LIKE ? "
                "OR department LIKE ? OR phone LIKE ? ORDER BY full_name LIMIT 200"));
        const std::string pattern = ("%" + query.trimmed() + "%").toStdString();
        stmt->setString(1, pattern);
        stmt->setString(2, pattern);
        stmt->setString(3, pattern);
        stmt->setString(4, pattern);
        std::unique_ptr<sql::ResultSet> rs(stmt->executeQuery());
        while (rs->next()) {
            result.push_back(mapRow(*rs));
        }
    } catch (const sql::SQLException &ex) {
        if (error) *error = sqlError(ex);
    }
    return result;
}

bool StudentRepository::insert(Student &student, QString *error)
{
    try {
        if (!db_.isConnected() && !db_.connect(error)) return false;
        std::unique_ptr<sql::PreparedStatement> stmt(
            db_.connection().prepareStatement(
                "INSERT INTO students (user_id, full_name, usn, gender, date_of_birth, phone, email, "
                "address, department, semester, academic_year, guardian_name, guardian_phone, "
                "admission_date, status) VALUES (?,?,?,?,?,?,?,?,?,?,?,?,?,?,?)"));
        int i = 1;
        if (student.userId()) {
            stmt->setInt64(i++, *student.userId());
        } else {
            stmt->setNull(i++, sql::DataType::BIGINT);
        }
        stmt->setString(i++, student.fullName().toStdString());
        stmt->setString(i++, student.usn().toStdString());
        stmt->setString(i++, genderToString(student.gender()).toStdString());
        if (student.dateOfBirth()) {
            stmt->setString(i++, student.dateOfBirth()->toString(Qt::ISODate).toStdString());
        } else {
            stmt->setNull(i++, sql::DataType::DATE);
        }
        stmt->setString(i++, student.phone().toStdString());
        if (!student.email().isEmpty()) {
            stmt->setString(i++, student.email().toStdString());
        } else {
            stmt->setNull(i++, sql::DataType::VARCHAR);
        }
        if (!student.address().isEmpty()) {
            stmt->setString(i++, student.address().toStdString());
        } else {
            stmt->setNull(i++, sql::DataType::VARCHAR);
        }
        stmt->setString(i++, student.department().toStdString());
        if (student.semester()) {
            stmt->setInt(i++, *student.semester());
        } else {
            stmt->setNull(i++, sql::DataType::TINYINT);
        }
        if (student.academicYear()) {
            stmt->setInt(i++, *student.academicYear());
        } else {
            stmt->setNull(i++, sql::DataType::TINYINT);
        }
        if (!student.guardianName().isEmpty()) {
            stmt->setString(i++, student.guardianName().toStdString());
        } else {
            stmt->setNull(i++, sql::DataType::VARCHAR);
        }
        if (!student.guardianPhone().isEmpty()) {
            stmt->setString(i++, student.guardianPhone().toStdString());
        } else {
            stmt->setNull(i++, sql::DataType::VARCHAR);
        }
        stmt->setString(i++, student.admissionDate().toString(Qt::ISODate).toStdString());
        stmt->setString(i++, studentStatusToString(student.status()).toStdString());
        stmt->executeUpdate();

        std::unique_ptr<sql::Statement> idStmt(db_.connection().createStatement());
        std::unique_ptr<sql::ResultSet> idRs(idStmt->executeQuery("SELECT LAST_INSERT_ID()"));
        if (idRs->next()) {
            student.setId(idRs->getInt64(1));
        }
        return true;
    } catch (const sql::SQLException &ex) {
        if (error) *error = sqlError(ex);
        return false;
    }
}

bool StudentRepository::update(const Student &student, QString *error)
{
    try {
        if (!db_.isConnected() && !db_.connect(error)) return false;
        std::unique_ptr<sql::PreparedStatement> stmt(
            db_.connection().prepareStatement(
                "UPDATE students SET full_name=?, usn=?, gender=?, date_of_birth=?, phone=?, "
                "email=?, address=?, department=?, semester=?, academic_year=?, "
                "guardian_name=?, guardian_phone=?, admission_date=?, status=? "
                "WHERE student_id=?"));
        int i = 1;
        stmt->setString(i++, student.fullName().toStdString());
        stmt->setString(i++, student.usn().toStdString());
        stmt->setString(i++, genderToString(student.gender()).toStdString());
        if (student.dateOfBirth()) {
            stmt->setString(i++, student.dateOfBirth()->toString(Qt::ISODate).toStdString());
        } else {
            stmt->setNull(i++, sql::DataType::DATE);
        }
        stmt->setString(i++, student.phone().toStdString());
        if (!student.email().isEmpty()) {
            stmt->setString(i++, student.email().toStdString());
        } else {
            stmt->setNull(i++, sql::DataType::VARCHAR);
        }
        if (!student.address().isEmpty()) {
            stmt->setString(i++, student.address().toStdString());
        } else {
            stmt->setNull(i++, sql::DataType::VARCHAR);
        }
        stmt->setString(i++, student.department().toStdString());
        if (student.semester()) {
            stmt->setInt(i++, *student.semester());
        } else {
            stmt->setNull(i++, sql::DataType::TINYINT);
        }
        if (student.academicYear()) {
            stmt->setInt(i++, *student.academicYear());
        } else {
            stmt->setNull(i++, sql::DataType::TINYINT);
        }
        if (!student.guardianName().isEmpty()) {
            stmt->setString(i++, student.guardianName().toStdString());
        } else {
            stmt->setNull(i++, sql::DataType::VARCHAR);
        }
        if (!student.guardianPhone().isEmpty()) {
            stmt->setString(i++, student.guardianPhone().toStdString());
        } else {
            stmt->setNull(i++, sql::DataType::VARCHAR);
        }
        stmt->setString(i++, student.admissionDate().toString(Qt::ISODate).toStdString());
        stmt->setString(i++, studentStatusToString(student.status()).toStdString());
        stmt->setInt64(i++, student.id());
        stmt->executeUpdate();
        return true;
    } catch (const sql::SQLException &ex) {
        if (error) *error = sqlError(ex);
        return false;
    }
}

bool StudentRepository::setStatus(qint64 studentId, StudentStatus status, QString *error)
{
    try {
        if (!db_.isConnected() && !db_.connect(error)) return false;
        std::unique_ptr<sql::PreparedStatement> stmt(
            db_.connection().prepareStatement(
                "UPDATE students SET status = ? WHERE student_id = ? AND "
                "(? = 'ACTIVE' OR NOT EXISTS (SELECT 1 FROM allocations a "
                "WHERE a.student_id=students.student_id AND a.status='ACTIVE'))"));
        stmt->setString(1, studentStatusToString(status).toStdString());
        stmt->setInt64(2, studentId);
        stmt->setString(3, studentStatusToString(status).toStdString());
        if (!stmt->executeUpdate()) {
            if (error) *error = QStringLiteral("Check the current student status and vacate any active allocation first.");
            return false;
        }
        return true;
    } catch (const sql::SQLException &ex) {
        if (error) *error = sqlError(ex);
        return false;
    }
}
