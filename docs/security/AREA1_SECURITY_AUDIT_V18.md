# Area 1 Security Audit — v18

## Build correction: Room test API mismatch

The workflow test uses the public `Room` API defined in `include/models/Room.h`. That API provides `availableBeds()` and `hasCapacity()` and does not define `isFull()`. The test now uses those existing methods for partially occupied and full-room scenarios.

Expected assertions:
- Capacity 3, occupied beds 2: `availableBeds() == 1` and `hasCapacity()` is true.
- Capacity 3, occupied beds 3: `availableBeds() == 0` and `hasCapacity()` is false.

## Important build note

If MSVC still reports `Room::isFull` at line 140, Qt Creator is compiling a stale or different copy of `tests/workflow_and_validation_tests.cpp`. Replace the project file with the one in this archive, save it, then run **Build > Run CMake** (or reconfigure) and rebuild the `workflow_and_validation_tests` target. Do not add an `isFull()` method unless the project design specifically requires it.

Build and runtime tests were not run while packaging this archive.
