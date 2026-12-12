# EduMind Nexus — Final End-to-End Testing Report

**Test date:** 3 November 2026 (IST)  
**Project:** EduMind Nexus — AI Chatbot for Student Information and Queries  
**Test scope:** C++ REST API, React/Vite frontend, SQLite, authentication, student data APIs, FAQ matching, responsive layout, and submission documents.

## Test environment and data safety

- The backend was compiled from the current source with the MSYS2 UCRT64 MinGW
  toolchain (GCC/G++), C++14, SQLite, Argon2, and Windows libraries.
- The React production bundle was built with Vite 7.3.7.
- API and browser tests used a disposable database at
  `%TEMP%\edumind-final-verification\database\edumind-test.db`, on ports 18080
  and 15173. The test database was initialized by the application and
  contained seven sample students.
- Password reset tests used a read-only SQLite snapshot of the project database
  and changed only the temporary snapshot.
- At the user's request, unique credentials were subsequently generated for
  the seven sample Student accounts in the live demo database. All seven live
  login/logout checks passed. Passwords are intentionally omitted from this
  report.
- `PRAGMA integrity_check` returned `ok`; the database contained seven student
  rows. Authentication credentials used for these tests were temporary and
  are not the project's demo credentials.
- The original `database\edumind.db` was not used for test logins or changed.

## Results

| Test case ID | Feature tested | Expected result | Actual result | PASS or FAIL | Date of testing |
|---|---|---|---|---|---|
| BUILD-01 | C++ backend MinGW build | SQLite compiles and C++ backend links successfully | GCC and G++ completed successfully; isolated executable launched and passed health check | PASS | 2026-11-03 (IST) |
| BUILD-02 | React production build | Vite creates a production bundle | `npm.cmd run build` succeeded; Vite 7.3.7 produced `frontend\dist\index.html` and assets | PASS | 2026-11-03 (IST) |
| DB-01 | SQLite connection and integrity | Backend connects; database is readable and valid | API initialized and queried the disposable SQLite DB; `integrity_check=ok`, 7 student rows | PASS | 2026-11-03 (IST) |
| API-01 | All student profile IDs | Admin can retrieve IDs 1–7 with matching IDs | IDs 1, 2, 3, 4, 5, 6, and 7 each returned HTTP 200 and the requested ID | PASS | 2026-11-03 (IST) |
| AUTH-01 | Student login | Correct student credentials return HTTP 200 and Student role | HTTP 200; role was `student` | PASS | 2026-11-03 (IST) |
| AUTH-02 | Invalid password | Incorrect password is rejected with HTTP 401 | HTTP 401 | PASS | 2026-11-03 (IST) |
| AUTH-03 | Admin login | Correct admin credentials return HTTP 200 and Admin role | HTTP 200; role was `admin` | PASS | 2026-11-03 (IST) |
| AUTHZ-01 | Student reads own record | Student can read their own student record | ID 1 request returned HTTP 200 and ID 1 | PASS | 2026-11-03 (IST) |
| AUTHZ-02 | Student cross-student access | Student cannot read another student's private record; HTTP 403 | ID 1 session requesting ID 2 attendance returned HTTP 403 | PASS | 2026-11-03 (IST) |
| AUTHZ-03 | Admin record access | Admin can read authorized student records | Admin profile requests for all IDs 1–7 returned HTTP 200 | PASS | 2026-11-03 (IST) |
| AUTH-04 | Student logout | Logout revokes session; subsequent private request returns HTTP 401 | Logout returned HTTP 204; next attendance request returned HTTP 401 | PASS | 2026-11-03 (IST) |
| AUTH-05 | Private API without login | Unauthenticated request returns HTTP 401 | HTTP 401 | PASS | 2026-11-03 (IST) |
| AUTH-06 | Admin logout | Logout revokes session; subsequent private request returns HTTP 401 | Logout returned HTTP 204; next student request returned HTTP 401 | PASS | 2026-11-03 (IST) |
| DATA-01 | Student attendance API | Student attendance request returns HTTP 200 and records | ID 1 returned HTTP 200 and 4 records | PASS | 2026-11-03 (IST) |
| DATA-02 | Attendance API, IDs 1–7 | Each student returns HTTP 200 and attendance rows | Rows by ID: 1=4, 2=1, 3=3, 4=3, 5=3, 6=3, 7=3 | PASS | 2026-11-03 (IST) |
| DATA-03 | Exam results API, IDs 1–7 | Each student returns HTTP 200 and result rows | Rows by ID: 1=2; IDs 2–7=1 each | PASS | 2026-11-03 (IST) |
| DATA-04 | Fees API, IDs 1–7 | Each student returns HTTP 200 and fee rows | Rows by ID: 1=2, 2=1, 3=2, 4=2, 5=2, 6=2, 7=2 | PASS | 2026-11-03 (IST) |
| DATA-05 | Timetable API, IDs 1–7 | Each student returns HTTP 200 and timetable rows | All seven IDs returned HTTP 200 and 3 rows each | PASS | 2026-11-03 (IST) |
| DATA-06 | Announcements API | Authenticated request returns HTTP 200 and announcements | HTTP 200; 2 announcement rows | PASS | 2026-11-03 (IST) |
| FAQ-01 | Supported FAQ | Supported question returns the matching answer | “When is the library open?” returned HTTP 200 and the library answer | PASS | 2026-11-03 (IST) |
| FAQ-02 | Unknown question with one overlapping keyword | Unsupported question returns the fallback, not an unrelated FAQ | After the matcher correction, “Can I borrow a spaceship tomorrow?” returned HTTP 200 and the no-match fallback | PASS | 2026-11-03 (IST) |
| FAQ-03 | Clearly unsupported question | Unsupported question returns the fallback | “Explain quantum entanglement in distant galaxies.” returned HTTP 200 and the no-match fallback | PASS | 2026-11-03 (IST) |
| INPUT-01 | Missing login field | Invalid login JSON returns HTTP 400 | HTTP 400 | PASS | 2026-11-03 (IST) |
| INPUT-02 | Blank FAQ question | Empty/blank question returns HTTP 400 | HTTP 400 | PASS | 2026-11-03 (IST) |
| WEB-01 | Frontend/API CORS configuration | Credentialed origin is explicitly allowed | Live API returned `Access-Control-Allow-Origin: http://127.0.0.1:5173` and `Access-Control-Allow-Credentials: true` | PASS | 2026-11-03 (IST) |
| UI-01 | Admin login and dashboard | Admin can sign in through React and see the dashboard | Browser login succeeded against the isolated API; Administrator dashboard rendered | PASS | 2026-11-03 (IST) |
| UI-02 | Student login and dashboard | Student can sign in through React and see the dashboard | Browser login succeeded against the isolated API; student dashboard rendered | PASS | 2026-11-03 (IST) |
| UI-03 | Mobile horizontal overflow | Dashboard has no document-level horizontal overflow on tested widths | At 320, 375, 390, and 768 CSS-pixel viewports, document width equaled viewport width | PASS | 2026-11-03 (IST) |
| DOC-01 | `docs/system-architecture.md` | Requested document exists | File exists | PASS | 2026-11-03 (IST) |
| DOC-02 | `docs/system-architecture.svg` | Requested SVG path exists | Exact path is absent; the architecture diagram exists as `docs/edumind-architecture.svg` | FAIL | 2026-11-03 (IST) |
| DOC-03 | `docs/database-schema.md` | Requested document exists | File exists | PASS | 2026-11-03 (IST) |
| DOC-04 | `docs/projct-report.md` | Requested report path exists | Exact path is absent; the report exists as `docs/project-report.md` (correct spelling) | FAIL | 2026-11-03 (IST) |
| DOC-05 | `docs/viva-questions.md` | Requested document exists | File exists | PASS | 2026-11-03 (IST) |
| RESET-01 | Local student-password reset utility build | Utility compiles with MinGW and Argon2id | G++ compiled and linked the reset utility successfully | PASS | 2026-11-03 (IST) |
| RESET-02 | Reset all seven demo Student password hashes on disposable DB snapshot | Seven unique Argon2id hashes verify; Admin hash and student data unchanged | All seven generated accounts logged in successfully on the snapshot API | PASS | 2026-11-03 (IST) |
| RESET-03 | Refuse reset on incomplete sample DB | Safety guard rejects the DB without changing remaining account hashes | Removed one Student account in a separate disposable copy; reset rejected it and remaining hash was unchanged | PASS | 2026-11-03 (IST) |
| RESET-04 | Reset and verify live demo Student accounts | Seven unique passwords work; records and Admin password remain unchanged | All seven accounts logged in (HTTP 200) and out (HTTP 204); student data tables and Admin hash match the pre-reset snapshot | PASS | 2026-11-03 (IST) |

## Corrections made during verification

The first out-of-domain FAQ probe shared only the word “borrow” with a
multi-word library keyword and received an unrelated library answer. The
matcher in `backend/main.cpp` was changed to reject a single-token overlap
against a multi-word keyword. The backend was rebuilt and the full API suite
was rerun: all 21 API test cases passed, including supported matching and both
fallback probes.

## Remaining submission items

1. If the college requires the exact paths listed in the request, provide the
   SVG as `docs/system-architecture.svg` and correct the report path to
   `docs/project-report.md` (or create a clearly named alias if a form requires
   the misspelled `projct-report.md`). The canonical files currently present
   are `docs/edumind-architecture.svg` and `docs/project-report.md`.
2. Fill the student, roll number, college, guide, certificate, and declaration
   placeholders in the project report and add the required screenshots.
3. Use your assigned local demo credentials for an in-person demonstration;
   the temporary verification passwords are not stored in the repository.
4. No separate `/api/admin` route namespace exists. The implemented API uses
   shared routes with server-side role and student-ownership checks.

## Password-change feature verification

These checks used a separate disposable SQLite database and an isolated API
instance. The project database and existing student records were not modified.

| Test case ID | Feature tested | Expected result | Actual result | PASS or FAIL | Date of testing |
|---|---|---|---|---|---|
| PWD-BUILD-01 | C++ backend build | MinGW links the backend with the password-change route | The backend compiled to a separate test executable; the isolated API started and returned a healthy status | PASS | 2026-11-03 (IST) |
| PWD-BUILD-02 | React production build | Vite creates a production bundle | `npm.cmd run build` succeeded; Vite 7.3.7 generated the production assets | PASS | 2026-11-03 (IST) |
| PWD-API-01 | Unauthenticated password change | Request is rejected with HTTP 401 | HTTP 401 | PASS | 2026-11-03 (IST) |
| PWD-API-02 | Incorrect current password | Password change is rejected with HTTP 400 | HTTP 400 | PASS | 2026-11-03 (IST) |
| PWD-API-03 | Weak new password | Password shorter than 8 characters is rejected with HTTP 400 | HTTP 400 | PASS | 2026-11-03 (IST) |
| PWD-API-04 | Reuse current password | Reusing the current password is rejected with HTTP 400 | HTTP 400 | PASS | 2026-11-03 (IST) |
| PWD-API-05 | Successful password change | New Argon2id hash is stored; current session stays valid | HTTP 200; current session could still access its authorized student record | PASS | 2026-11-03 (IST) |
| PWD-API-06 | Other-session invalidation | Other active session is rejected after password change | Second session's private-record request returned HTTP 401 | PASS | 2026-11-03 (IST) |
| PWD-API-07 | New password login | New password is accepted | Login returned HTTP 200 | PASS | 2026-11-03 (IST) |
| PWD-API-08 | Old password login | Old password is rejected after change | Login returned HTTP 401 | PASS | 2026-11-03 (IST) |
| PWD-API-09 | Password response secrecy | Response excludes password and password hash | Response contained neither a password nor a password-hash field | PASS | 2026-11-03 (IST) |
| PWD-UI-01 | Confirmation mismatch | Clear validation is shown and no API request is sent | Mismatch message appeared; zero password-change requests were sent | PASS | 2026-11-03 (IST) |
| PWD-UI-02 | Show/hide and Cancel controls | Visibility toggle works; Cancel clears entered passwords | New-password input switched to text; Cancel cleared the current and new password fields | PASS | 2026-11-03 (IST) |

No schema change was needed, so `docs/database-schema.md` was not modified.
5. The seven sample Student passwords have now been reset in the live demo
   database and verified. Keep the one-time credential list secure; the
   database stores only Argon2id hashes, so plaintext passwords cannot be
   recovered later.

## Windows run commands

Run these commands from a PowerShell window at the project root. Close or stop
the existing project backend first if it is already using the executable or
port 8080.

```powershell
Set-Location "<path-to-project-root>"
$env:PATH = "C:\msys64\ucrt64\bin;C:\msys64\usr\bin;$env:PATH"
New-Item -ItemType Directory -Force .\build | Out-Null

& "C:\msys64\ucrt64\bin\gcc.exe" -O2 -DSQLITE_THREADSAFE=1 `
  -c ".\backend\deps\sqlite3.c" -o ".\build\sqlite3.o"
if ($LASTEXITCODE -ne 0) { throw "SQLite compilation failed" }

& "C:\msys64\ucrt64\bin\g++.exe" -std=c++14 -O2 -Wall -Wextra `
  -I".\backend\deps" ".\backend\main.cpp" ".\build\sqlite3.o" `
  -lws2_32 -lwinpthread -largon2 -lbcrypt `
  -o ".\build\edumind_server.exe"
if ($LASTEXITCODE -ne 0) { throw "Backend compilation failed" }

$env:EDUMIND_PORT = "8080"
$env:EDUMIND_DB = ".\database\edumind.db"
$env:EDUMIND_FRONTEND_ORIGIN = "http://127.0.0.1:5173"
.\build\edumind_server.exe
```

In a second PowerShell window, build the production bundle if needed and start
the frontend at the exact origin allowed by the backend:

```powershell
Set-Location "<path-to-project-root>\frontend"
npm.cmd run build
npm.cmd run dev -- --host 127.0.0.1 --port 5173
```

Open `http://127.0.0.1:5173/`. For initial local account provisioning only,
follow the demo-mode setup in [`../backend/README.md`](../backend/README.md);
existing demo-account passwords are intentionally not overwritten.
