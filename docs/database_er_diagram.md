# Database ER diagram

The diagram below shows the main foreign-key relationships. `FeeCharge` and `PaymentAllocation` are included because a payment history alone cannot calculate outstanding dues reliably.

```mermaid
erDiagram
    USERS ||--o| STUDENTS : "portal account"
    STUDENTS ||--o{ ALLOCATIONS : receives
    ROOMS ||--o{ ALLOCATIONS : contains
    STUDENTS ||--o{ FEE_CHARGES : owes
    STUDENTS ||--o{ PAYMENTS : makes
    PAYMENTS ||--o{ PAYMENT_ALLOCATIONS : applies
    FEE_CHARGES ||--o{ PAYMENT_ALLOCATIONS : settled_by
    STUDENTS ||--o{ COMPLAINTS : submits
    ROOMS o|--o{ COMPLAINTS : concerns
    VISITORS ||--o{ VISITOR_ENTRIES : visits
    STUDENTS ||--o{ VISITOR_ENTRIES : hosts
    STUDENTS ||--o{ LEAVE_REQUESTS : requests
    STUDENTS ||--o{ ROOM_TRANSFERS : transfers
    ALLOCATIONS ||--o{ ROOM_TRANSFERS : allocation_history
    ROOMS ||--o{ ROOM_TRANSFERS : from_or_to
    USERS o|--o{ ALLOCATIONS : allocated_by
    USERS o|--o{ PAYMENTS : recorded_by
    USERS o|--o{ COMPLAINTS : assigned_to
    USERS o|--o{ LEAVE_REQUESTS : reviewed_by
```

The SQL column names and constraints in `schema.sql` are authoritative. The diagram communicates conceptual relationships and does not show every administrative foreign key for readability.
