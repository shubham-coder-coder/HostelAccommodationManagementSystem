#pragma once

#include <mysql/jdbc.h>

// Small RAII transaction helper for allocation, checkout, and transfer services.
// If commit() is not called, the destructor attempts to roll back the work.
class Transaction
{
public:
    explicit Transaction(sql::Connection &connection)
        : connection_(connection)
    {
        connection_.setAutoCommit(false);
    }

    Transaction(const Transaction &) = delete;
    Transaction &operator=(const Transaction &) = delete;

    ~Transaction() noexcept
    {
        if (!committed_) {
            try {
                connection_.rollback();
            } catch (...) {
                // Destructors must not throw during stack unwinding.
            }
        }
        try {
            connection_.setAutoCommit(true);
        } catch (...) {
            // Connection will be closed by its owner if restoring fails.
        }
    }

    void commit()
    {
        connection_.commit();
        committed_ = true;
    }

private:
    sql::Connection &connection_;
    bool committed_ = false;
};
