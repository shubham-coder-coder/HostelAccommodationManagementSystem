# Unit and Integration Tests

This directory contains automated unit and integration tests for HostelOS Pro.

## Available Test Targets

### 1. `hostel_password_hasher_tests`
- **Source**: `tests/password_hasher_tests.cpp`
- **Component Under Test**: `PasswordHasher` (`src/common/PasswordHasher.cpp`, `include/common/PasswordHasher.h`)
- **Dependencies**: Qt6 Core and Network only. Does NOT require a running MySQL database server or network connectivity.
- **Verification Coverage**:
  - Verification of canonical `pbkdf2_sha256$` format with 310,000 iterations.
  - Backward compatibility with legacy hyphenated `pbkdf2-sha256$` prefix.
  - Rejection of invalid, incorrect, and empty passwords.
  - Rejection of malformed or truncated hashes.
  - Constant-time verification timing resistance.
  - Unique random 16-byte salt generation per hash.

## Running Tests via CTest

After configuring and building the project in Release mode:
```cmd
ctest --test-dir build -C Release --output-on-failure
```

Or run the test executable directly:
```cmd
.\build\Desktop_Qt_6_12_0_MSVC2022_64bit_Release\hostel_password_hasher_tests.exe
```
Exit code `0` indicates all test assertions passed.
