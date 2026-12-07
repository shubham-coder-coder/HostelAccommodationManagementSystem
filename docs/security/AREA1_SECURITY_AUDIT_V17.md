# Area 1 Security and QA Update — v17

## Build-error correction

Fixed `tests/workflow_and_validation_tests.cpp` to match the actual `Room` model API. The tests no longer call the nonexistent `Room::isFull()` method. They assert occupancy using `availableBeds()` and `hasCapacity()`, both of which are defined by `include/models/Room.h`.

## Manual verification

1. Build the `workflow_and_validation_tests` target with the project's configured Qt/MSVC kit.
2. Run the test executable and confirm the 2-of-3 occupancy case has one available bed and capacity.
3. Confirm the 3-of-3 occupancy case has zero available beds and no capacity.
4. Run the remaining test targets and application build.

## Status

This is a source-level correction based on the reported MSVC C2039 error. The application and tests were not built or executed in this environment; a successful compile is not claimed.
