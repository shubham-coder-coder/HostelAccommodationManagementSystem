#pragma once

#include <QString>
#include <optional>

// Shared enums and small value types used across models, repositories and services.

enum class UserRole {
    Admin,
    Warden,
    Student
};

inline QString userRoleToString(UserRole role)
{
    switch (role) {
    case UserRole::Admin:   return QStringLiteral("ADMIN");
    case UserRole::Warden:  return QStringLiteral("WARDEN");
    case UserRole::Student: return QStringLiteral("STUDENT");
    }
    return QStringLiteral("STUDENT");
}

inline std::optional<UserRole> userRoleFromString(const QString &value)
{
    const QString v = value.trimmed().toUpper();
    if (v == QLatin1String("ADMIN"))   return UserRole::Admin;
    if (v == QLatin1String("WARDEN") || v == QLatin1String("STAFF"))  return UserRole::Warden;
    if (v == QLatin1String("STUDENT")) return UserRole::Student;
    return std::nullopt;
}

enum class StudentStatus {
    Active,
    Inactive,
    Graduated,
    Withdrawn
};

inline QString studentStatusToString(StudentStatus s)
{
    switch (s) {
    case StudentStatus::Active:     return QStringLiteral("ACTIVE");
    case StudentStatus::Inactive:   return QStringLiteral("INACTIVE");
    case StudentStatus::Graduated:  return QStringLiteral("GRADUATED");
    case StudentStatus::Withdrawn:  return QStringLiteral("WITHDRAWN");
    }
    return QStringLiteral("ACTIVE");
}

inline std::optional<StudentStatus> studentStatusFromString(const QString &value)
{
    const QString v = value.trimmed().toUpper();
    if (v == QLatin1String("ACTIVE"))     return StudentStatus::Active;
    if (v == QLatin1String("INACTIVE"))   return StudentStatus::Inactive;
    if (v == QLatin1String("GRADUATED"))  return StudentStatus::Graduated;
    if (v == QLatin1String("WITHDRAWN"))  return StudentStatus::Withdrawn;
    return std::nullopt;
}

enum class Gender {
    Male,
    Female,
    Other,
    PreferNotToSay
};

inline QString genderToString(Gender g)
{
    switch (g) {
    case Gender::Male:           return QStringLiteral("MALE");
    case Gender::Female:         return QStringLiteral("FEMALE");
    case Gender::Other:          return QStringLiteral("OTHER");
    case Gender::PreferNotToSay: return QStringLiteral("PREFER_NOT_TO_SAY");
    }
    return QStringLiteral("PREFER_NOT_TO_SAY");
}

inline std::optional<Gender> genderFromString(const QString &value)
{
    const QString v = value.trimmed().toUpper();
    if (v == QLatin1String("MALE"))              return Gender::Male;
    if (v == QLatin1String("FEMALE"))            return Gender::Female;
    if (v == QLatin1String("OTHER"))             return Gender::Other;
    if (v == QLatin1String("PREFER_NOT_TO_SAY")) return Gender::PreferNotToSay;
    return std::nullopt;
}

enum class RoomType {
    Single,
    Double,
    Triple,
    FourSharing
};

inline QString roomTypeToString(RoomType t)
{
    switch (t) {
    case RoomType::Single:      return QStringLiteral("SINGLE");
    case RoomType::Double:      return QStringLiteral("DOUBLE");
    case RoomType::Triple:      return QStringLiteral("TRIPLE");
    case RoomType::FourSharing: return QStringLiteral("FOUR_SHARING");
    }
    return QStringLiteral("DOUBLE");
}

inline std::optional<RoomType> roomTypeFromString(const QString &value)
{
    const QString v = value.trimmed().toUpper();
    if (v == QLatin1String("SINGLE"))       return RoomType::Single;
    if (v == QLatin1String("DOUBLE"))       return RoomType::Double;
    if (v == QLatin1String("TRIPLE"))       return RoomType::Triple;
    if (v == QLatin1String("FOUR_SHARING")) return RoomType::FourSharing;
    return std::nullopt;
}

enum class RoomStatus {
    Available,
    Full,
    Maintenance
};

inline QString roomStatusToString(RoomStatus s)
{
    switch (s) {
    case RoomStatus::Available:   return QStringLiteral("AVAILABLE");
    case RoomStatus::Full:        return QStringLiteral("FULL");
    case RoomStatus::Maintenance: return QStringLiteral("MAINTENANCE");
    }
    return QStringLiteral("AVAILABLE");
}

inline std::optional<RoomStatus> roomStatusFromString(const QString &value)
{
    const QString v = value.trimmed().toUpper();
    if (v == QLatin1String("AVAILABLE"))   return RoomStatus::Available;
    if (v == QLatin1String("FULL"))        return RoomStatus::Full;
    if (v == QLatin1String("MAINTENANCE")) return RoomStatus::Maintenance;
    return std::nullopt;
}

enum class AllocationStatus {
    Active,
    Vacated
};

inline QString allocationStatusToString(AllocationStatus s)
{
    return s == AllocationStatus::Active ? QStringLiteral("ACTIVE")
                                         : QStringLiteral("VACATED");
}

inline std::optional<AllocationStatus> allocationStatusFromString(const QString &value)
{
    const QString v = value.trimmed().toUpper();
    if (v == QLatin1String("ACTIVE"))  return AllocationStatus::Active;
    if (v == QLatin1String("VACATED")) return AllocationStatus::Vacated;
    return std::nullopt;
}

enum class FeeType {
    HostelFee,
    MessFee,
    Fine,
    Other
};

inline QString feeTypeToString(FeeType t)
{
    switch (t) {
    case FeeType::HostelFee: return QStringLiteral("HOSTEL_FEE");
    case FeeType::MessFee:   return QStringLiteral("MESS_FEE");
    case FeeType::Fine:      return QStringLiteral("FINE");
    case FeeType::Other:     return QStringLiteral("OTHER");
    }
    return QStringLiteral("OTHER");
}

inline std::optional<FeeType> feeTypeFromString(const QString &value)
{
    const QString v = value.trimmed().toUpper();
    if (v == QLatin1String("HOSTEL_FEE")) return FeeType::HostelFee;
    if (v == QLatin1String("MESS_FEE"))   return FeeType::MessFee;
    if (v == QLatin1String("FINE"))       return FeeType::Fine;
    if (v == QLatin1String("OTHER"))      return FeeType::Other;
    return std::nullopt;
}

enum class ChargeStatus {
    Open,
    PartiallyPaid,
    Paid,
    Cancelled
};

inline QString chargeStatusToString(ChargeStatus s)
{
    switch (s) {
    case ChargeStatus::Open:          return QStringLiteral("OPEN");
    case ChargeStatus::PartiallyPaid: return QStringLiteral("PARTIALLY_PAID");
    case ChargeStatus::Paid:          return QStringLiteral("PAID");
    case ChargeStatus::Cancelled:     return QStringLiteral("CANCELLED");
    }
    return QStringLiteral("OPEN");
}

inline std::optional<ChargeStatus> chargeStatusFromString(const QString &value)
{
    const QString v = value.trimmed().toUpper();
    if (v == QLatin1String("OPEN"))           return ChargeStatus::Open;
    if (v == QLatin1String("PARTIALLY_PAID")) return ChargeStatus::PartiallyPaid;
    if (v == QLatin1String("PAID"))           return ChargeStatus::Paid;
    if (v == QLatin1String("CANCELLED"))      return ChargeStatus::Cancelled;
    return std::nullopt;
}

enum class PaymentMethod {
    Cash,
    Upi,
    Card,
    BankTransfer,
    Other
};

inline QString paymentMethodToString(PaymentMethod m)
{
    switch (m) {
    case PaymentMethod::Cash:         return QStringLiteral("CASH");
    case PaymentMethod::Upi:          return QStringLiteral("UPI");
    case PaymentMethod::Card:         return QStringLiteral("CARD");
    case PaymentMethod::BankTransfer: return QStringLiteral("BANK_TRANSFER");
    case PaymentMethod::Other:        return QStringLiteral("OTHER");
    }
    return QStringLiteral("OTHER");
}

inline std::optional<PaymentMethod> paymentMethodFromString(const QString &value)
{
    const QString v = value.trimmed().toUpper();
    if (v == QLatin1String("CASH"))          return PaymentMethod::Cash;
    if (v == QLatin1String("UPI"))           return PaymentMethod::Upi;
    if (v == QLatin1String("CARD"))          return PaymentMethod::Card;
    if (v == QLatin1String("BANK_TRANSFER")) return PaymentMethod::BankTransfer;
    if (v == QLatin1String("OTHER"))         return PaymentMethod::Other;
    return std::nullopt;
}

enum class PaymentStatus {
    Completed,
    Pending,
    Failed,
    Refunded
};

inline QString paymentStatusToString(PaymentStatus s)
{
    switch (s) {
    case PaymentStatus::Completed: return QStringLiteral("COMPLETED");
    case PaymentStatus::Pending:   return QStringLiteral("PENDING");
    case PaymentStatus::Failed:    return QStringLiteral("FAILED");
    case PaymentStatus::Refunded:  return QStringLiteral("REFUNDED");
    }
    return QStringLiteral("COMPLETED");
}

inline std::optional<PaymentStatus> paymentStatusFromString(const QString &value)
{
    const QString v = value.trimmed().toUpper();
    if (v == QLatin1String("COMPLETED")) return PaymentStatus::Completed;
    if (v == QLatin1String("PENDING"))   return PaymentStatus::Pending;
    if (v == QLatin1String("FAILED"))    return PaymentStatus::Failed;
    if (v == QLatin1String("REFUNDED"))  return PaymentStatus::Refunded;
    return std::nullopt;
}

enum class ComplaintCategory {
    Electrical,
    Plumbing,
    Cleaning,
    Furniture,
    Internet,
    Other
};

inline QString complaintCategoryToString(ComplaintCategory c)
{
    switch (c) {
    case ComplaintCategory::Electrical: return QStringLiteral("ELECTRICAL");
    case ComplaintCategory::Plumbing:   return QStringLiteral("PLUMBING");
    case ComplaintCategory::Cleaning:   return QStringLiteral("CLEANING");
    case ComplaintCategory::Furniture:  return QStringLiteral("FURNITURE");
    case ComplaintCategory::Internet:   return QStringLiteral("INTERNET");
    case ComplaintCategory::Other:      return QStringLiteral("OTHER");
    }
    return QStringLiteral("OTHER");
}

inline std::optional<ComplaintCategory> complaintCategoryFromString(const QString &value)
{
    const QString v = value.trimmed().toUpper();
    if (v == QLatin1String("ELECTRICAL")) return ComplaintCategory::Electrical;
    if (v == QLatin1String("PLUMBING"))   return ComplaintCategory::Plumbing;
    if (v == QLatin1String("CLEANING"))   return ComplaintCategory::Cleaning;
    if (v == QLatin1String("FURNITURE"))  return ComplaintCategory::Furniture;
    if (v == QLatin1String("INTERNET"))   return ComplaintCategory::Internet;
    if (v == QLatin1String("OTHER"))      return ComplaintCategory::Other;
    return std::nullopt;
}

enum class ComplaintPriority {
    Low,
    Medium,
    High,
    Urgent
};

inline QString complaintPriorityToString(ComplaintPriority p)
{
    switch (p) {
    case ComplaintPriority::Low:    return QStringLiteral("LOW");
    case ComplaintPriority::Medium: return QStringLiteral("MEDIUM");
    case ComplaintPriority::High:   return QStringLiteral("HIGH");
    case ComplaintPriority::Urgent: return QStringLiteral("URGENT");
    }
    return QStringLiteral("MEDIUM");
}

inline std::optional<ComplaintPriority> complaintPriorityFromString(const QString &value)
{
    const QString v = value.trimmed().toUpper();
    if (v == QLatin1String("LOW"))    return ComplaintPriority::Low;
    if (v == QLatin1String("MEDIUM")) return ComplaintPriority::Medium;
    if (v == QLatin1String("HIGH"))   return ComplaintPriority::High;
    if (v == QLatin1String("URGENT")) return ComplaintPriority::Urgent;
    return std::nullopt;
}

enum class ComplaintStatus {
    Submitted,
    InProgress,
    Resolved,
    Rejected
};

inline QString complaintStatusToString(ComplaintStatus s)
{
    switch (s) {
    case ComplaintStatus::Submitted:  return QStringLiteral("SUBMITTED");
    case ComplaintStatus::InProgress: return QStringLiteral("IN_PROGRESS");
    case ComplaintStatus::Resolved:   return QStringLiteral("RESOLVED");
    case ComplaintStatus::Rejected:   return QStringLiteral("REJECTED");
    }
    return QStringLiteral("SUBMITTED");
}

inline std::optional<ComplaintStatus> complaintStatusFromString(const QString &value)
{
    const QString v = value.trimmed().toUpper();
    if (v == QLatin1String("SUBMITTED"))   return ComplaintStatus::Submitted;
    if (v == QLatin1String("IN_PROGRESS")) return ComplaintStatus::InProgress;
    if (v == QLatin1String("RESOLVED"))    return ComplaintStatus::Resolved;
    if (v == QLatin1String("REJECTED"))    return ComplaintStatus::Rejected;
    return std::nullopt;
}

enum class VisitorEntryStatus {
    Inside,
    Exited
};

inline QString visitorEntryStatusToString(VisitorEntryStatus s)
{
    return s == VisitorEntryStatus::Inside ? QStringLiteral("INSIDE")
                                           : QStringLiteral("EXITED");
}

inline std::optional<VisitorEntryStatus> visitorEntryStatusFromString(const QString &value)
{
    const QString v = value.trimmed().toUpper();
    if (v == QLatin1String("INSIDE")) return VisitorEntryStatus::Inside;
    if (v == QLatin1String("EXITED")) return VisitorEntryStatus::Exited;
    return std::nullopt;
}

enum class LeaveStatus {
    Pending,
    Approved,
    Rejected
};

inline QString leaveStatusToString(LeaveStatus s)
{
    switch (s) {
    case LeaveStatus::Pending:  return QStringLiteral("PENDING");
    case LeaveStatus::Approved: return QStringLiteral("APPROVED");
    case LeaveStatus::Rejected: return QStringLiteral("REJECTED");
    }
    return QStringLiteral("PENDING");
}

inline std::optional<LeaveStatus> leaveStatusFromString(const QString &value)
{
    const QString v = value.trimmed().toUpper();
    if (v == QLatin1String("PENDING"))  return LeaveStatus::Pending;
    if (v == QLatin1String("APPROVED")) return LeaveStatus::Approved;
    if (v == QLatin1String("REJECTED")) return LeaveStatus::Rejected;
    return std::nullopt;
}
