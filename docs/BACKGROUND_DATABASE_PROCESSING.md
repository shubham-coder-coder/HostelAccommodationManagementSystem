# Background database processing

The main administration UI now runs its database work away from the GUI thread.

## Design

- `include/database/DatabaseTask.h` provides `runDatabaseTask<T>()` using Qt Concurrent and `QFutureWatcher`.
- Every task creates a fresh `DatabaseManager` inside the worker thread, opens the connection there, runs the operation, and disconnects before returning. The main UI's connection is never shared across threads.
- Completion callbacks are delivered to the supplied QObject context's thread. Widgets are updated only in those callbacks.
- The shared database task accepts a copied `DatabaseConfig`; credentials remain sourced from the existing local configuration file, not source literals.
- Read tasks disable the associated table while loading. Write actions disable their action button(s) until completion and then refresh the affected list.

## Covered UI workflows

- Payments, complaints, visitors, leave requests and occupancy/fee report table loads.
- Student, room and active-allocation table loads and student search.
- Record payment, update complaint, visitor check-in/check-out, approve/reject leave, add student, add room, allocate room and vacate room.

## Operational notes

- Qt Concurrent is now a required Qt component (`Qt6::Concurrent`). Ensure it is installed for the selected Qt kit.
- Database operations use a new connection per task; this avoids sharing a Connector/C++ connection across threads and is safer than a shared connection. For very high concurrency, add a bounded queue/connection pool rather than increasing the global thread pool without limits.
- Application shutdown/context destruction prevents queued UI callbacks from targeting deleted widgets. Each worker owns its own `DatabaseManager` and connection.
- This environment does not include the configured Qt 6 development package or MySQL Connector/C++ development package, so a native Windows compile/runtime test could not be performed here. Build and test with the project's Qt 6.12 MSVC kit and the installed Connector/C++ package before deployment.
