# EduMind Nexus — College Submission Checklist

**Verification date:** 3 November 2026 (IST)

## Build and end-to-end verification

- [x] C++ backend compiled and linked using MSYS2 UCRT64 MinGW.
- [x] React/Vite production build completed successfully.
- [x] Disposable SQLite database initialized; `PRAGMA integrity_check` returned
      `ok` and all seven sample students were present.
- [x] Student and Admin login, invalid password, role authorization, logout,
      HTTP 401/403 behavior, and input validation tested.
- [x] Student information, attendance, exam results, fees, and timetable APIs
      tested for student IDs 1–7.
- [x] Announcements, supported FAQ matching, and unknown-question fallback
      tested.
- [x] Student and Admin login/dashboard flows exercised in the browser.
- [x] No document-level horizontal overflow observed at viewport widths 320,
      375, 390, and 768 CSS pixels.
- [x] Tests used a temporary database; the original
      `database\edumind.db` was not modified during those tests. A separately
      requested demo Student password reset changed only the seven password
      hashes and cleared their sessions; student data and Admin credentials
      were verified unchanged.
- [x] New unique demo Student credentials logged in successfully; save the
      one-time list securely. The passwords are not recoverable from SQLite.
- [x] Final detailed results are in
      [`final-testing-report.md`](./final-testing-report.md).

## Required project documents and paths

- [x] [`system-architecture.md`](./system-architecture.md)
- [x] Exact requested path `docs/system-architecture.svg` is present as an
      alias of [`edumind-architecture.svg`](./edumind-architecture.svg).
- [x] [`database-schema.md`](./database-schema.md)
- [x] Exact requested path `docs/projct-report.md` is present as an alias of
      [`project-report.md`](./project-report.md). This keeps the required
      filename available even though the canonical report is spelled
      correctly as `project-report.md`.
- [x] [`viva-questions.md`](./viva-questions.md)
- [x] [`final-testing-report.md`](./final-testing-report.md)

## Complete before handing in

- [ ] Replace the report's name, roll number, college, guide, certificate, and
      declaration placeholders.
- [ ] Add actual project screenshots to the report.
- [x] Resolved the two filename discrepancies by creating the exact aliases
      required by the submission portal.
- [x] Demo Student account credentials are available for the presentation.
      Do not use the temporary test credentials from the test report.
- [ ] Perform a final presentation on the college machine and confirm MSYS2
      UCRT64, Argon2, Node.js/npm, and the required ports are available.
- [ ] Keep real student records and passwords out of screenshots and printed
      documents.

## Windows commands for the demonstration

In the backend PowerShell window:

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

In a second PowerShell window:

```powershell
Set-Location "<path-to-project-root>\frontend"
npm.cmd run build
npm.cmd run dev -- --host 127.0.0.1 --port 5173
```

Open `http://127.0.0.1:5173/`. Account creation and local demo setup
instructions are in [`../backend/README.md`](../backend/README.md).
