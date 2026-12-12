# EduMind AI backend

This backend uses C++14, cpp-httplib, nlohmann/json, SQLite, Argon2id, and
Windows CNG. It is a local college-project demo and seeds fictional student
records the first time it runs. It does not process real payments or use a
hosted AI model. The rule-based FAQ chatbot uses SQLite FAQ entries,
case-insensitive text normalization, common academic/payment synonyms, and
keyword relevance scoring. Student and administrator APIs require a
server-side session; students can only read their own records.

## 1. Install the Windows dependencies

Use an MSYS2 UCRT64 MinGW-w64 compiler with the POSIX thread model. The older
`C:\MinGW` compiler with the `win32` thread model cannot compile cpp-httplib's
threaded server. Install/update MSYS2, then install GCC from an MSYS2 terminal:

```bash
pacman -Syu
pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-argon2
```

The required headers and SQLite amalgamation are in `backend\deps\`:
`httplib.h` (cpp-httplib 0.18.3), `json.hpp` (nlohmann/json 3.11.3), and
`sqlite3.c`/`sqlite3.h` (SQLite 3.46.1). SQLite is compiled into this server;
you do not need a separate SQLite DLL or library.

## 2. Compile from the project root

Open PowerShell in the project root (the folder containing `backend`,
`database`, and `frontend`). Add the MSYS2 UCRT64 runtime directories to `PATH`
so compiler sub-processes and the running server can find their DLLs:

```powershell
New-Item -ItemType Directory -Force build | Out-Null
$env:PATH = "C:\msys64\ucrt64\bin;C:\msys64\usr\bin;$env:PATH"
& "C:\msys64\ucrt64\bin\gcc.exe" -O2 -DSQLITE_THREADSAFE=1 `
  -c ".\backend\deps\sqlite3.c" -o ".\build\sqlite3.o"
if ($LASTEXITCODE -ne 0) { throw "SQLite compilation failed" }
& "C:\msys64\ucrt64\bin\g++.exe" -std=c++14 -O2 -Wall -Wextra `
  -I".\backend\deps" ".\backend\main.cpp" ".\build\sqlite3.o" `
  -lws2_32 -lwinpthread -largon2 -lbcrypt `
  -o ".\build\edumind_server.exe"
if ($LASTEXITCODE -ne 0) { throw "Backend compilation failed" }
```

If MSYS2 is installed in a different folder, update the compiler paths and
`PATH` above.

### Compile while your terminal is in `backend\`

The headers are inside `deps\`, so compiling `main.cpp` from this folder needs
`-I".\deps"`. SQLite also needs to be compiled and linked, and this threaded
server needs the MSYS2 POSIX-thread compiler and libraries:

```powershell
$env:PATH = "C:\msys64\ucrt64\bin;C:\msys64\usr\bin;$env:PATH"
& "C:\msys64\ucrt64\bin\gcc.exe" -O2 -DSQLITE_THREADSAFE=1 `
  -c ".\deps\sqlite3.c" -o "..\build\sqlite3.o"
if ($LASTEXITCODE -ne 0) { throw "SQLite compilation failed" }
& "C:\msys64\ucrt64\bin\g++.exe" -std=c++14 -O2 -Wall -Wextra `
  -I".\deps" ".\main.cpp" "..\build\sqlite3.o" `
  -lws2_32 -lwinpthread -largon2 -lbcrypt `
  -o "..\build\edumind_server.exe"
if ($LASTEXITCODE -ne 0) { throw "Backend compilation failed" }
```

For just the `httplib.h` include error, `-I".\deps"` is the missing include
path. Use the complete command above to also link SQLite and the server's
Windows threading dependencies. Start the resulting server from the project
root (`cd ..; .\build\edumind_server.exe`) so the default database path works.

## 3. Start the server

To start both services together, run `.\start.bat` from the project root.
The launcher checks the backend health endpoint, starts each missing service
in its own console, and opens the frontend only after both are ready. If a
service is already healthy, it reuses it instead of terminating it or other
processes. Keep the backend and frontend service consoles open while using the
app; closing one of those consoles stops that service. Closing the original
launcher window does not stop either service.

Run from the project root so the default database is created at
`database\edumind.db`. For local development, create demo accounts with strong
passwords of at least 12 characters. Student usernames are their student
numbers; the administrator username is `admin`. All demo students use the
configured student password. Passwords are hashed with Argon2id and never
stored in plaintext. The server binds only to `127.0.0.1`.

These PowerShell commands prompt for process-only passwords without putting
the values in shell history:

```powershell
function Set-TransientSecret($name) {
  $secure = Read-Host "Enter $name (minimum 12 characters)" -AsSecureString
  $pointer = [Runtime.InteropServices.Marshal]::SecureStringToBSTR($secure)
  try {
    [Environment]::SetEnvironmentVariable(
      $name, [Runtime.InteropServices.Marshal]::PtrToStringBSTR($pointer), "Process")
  } finally {
    [Runtime.InteropServices.Marshal]::ZeroFreeBSTR($pointer)
  }
}
$env:EDUMIND_DEMO_MODE = "1"
Set-TransientSecret "EDUMIND_DEMO_ADMIN_PASSWORD"
Set-TransientSecret "EDUMIND_DEMO_STUDENT_PASSWORD"
```

Keep the UCRT64 directories on `PATH` and start the backend in the same
PowerShell process:

```powershell
$env:PATH = "C:\msys64\ucrt64\bin;C:\msys64\usr\bin;$env:PATH"
.\build\edumind_server.exe
```

The API listens on port `8080`. Optional environment variables:

```powershell
$env:EDUMIND_PORT = "8080"
$env:EDUMIND_DB = ".\database\edumind.db"
$env:EDUMIND_FRONTEND_ORIGIN = "http://127.0.0.1:5173"
.\build\edumind_server.exe
```

For an HTTPS deployment behind a TLS-terminating reverse proxy, set
`EDUMIND_COOKIE_SECURE=1` and set `EDUMIND_FRONTEND_ORIGIN` to the exact HTTPS
frontend origin. This server does not provide TLS itself. Never enable demo
mode in production.

In VS Code, use **Run Code** while `backend\main.cpp` is open to compile with
the MSYS2 UCRT64 toolchain and start the backend. Code Runner requires the demo
environment variables to be inherited by VS Code; otherwise, use the same
PowerShell process where you set them to build and start the server. Stop it
from PowerShell without affecting servers in other project folders:

```powershell
$serverPath = (Resolve-Path .\build\edumind_server.exe).Path
Get-CimInstance Win32_Process -Filter "name='edumind_server.exe'" |
  Where-Object { $_.ExecutablePath -eq $serverPath } |
  ForEach-Object { Stop-Process -Id $_.ProcessId }
```

If you opened `backend\` itself as the VS Code folder, its
`backend\.vscode\settings.json` points Code Runner to the same build script.
If Code Runner still prints a plain `g++ main.cpp ...` command, reload the
VS Code window so it picks up the folder settings, then use **Run Code** again.

The SQLite database and sample rows are initialized automatically. The server
uses only local sample data; the seed statements use `INSERT OR IGNORE` and
will not overwrite data on subsequent starts. Demo accounts are created only
when `EDUMIND_DEMO_MODE=1` and both password variables are set. Existing demo
account passwords are not overwritten on later starts.

### Generate unique passwords for sample Student accounts

If the original demo password is unknown, the project-root PowerShell command
below generates a separate cryptographically random password for each of the
seven sample Student accounts. It confirms the exact database path, stores
only Argon2id password hashes, does not change student records or the Admin
password, and revokes existing Student sessions. The names, usernames, and
passwords are printed once after a successful reset; save the list securely
because the plaintext passwords cannot be recovered later. Run it from a
local interactive PowerShell terminal:

```powershell
Set-Location "<path-to-project-root>"
.\backend\reset-student-passwords.ps1
```

Type `RESET` only after confirming the displayed database path. Each student
uses the unique password printed next to their registration-number username:
`EDU-2026-001`, `EDU-2026-002`, or `CS2024001` through `CS2024005`. The reset
program refuses to update a database unless it contains exactly seven student
rows and seven linked Student accounts. Do not use this demo-only utility with
production or real student accounts.

In another PowerShell window, check the student endpoint and FAQ chat:

```powershell
$session = New-Object Microsoft.PowerShell.Commands.WebRequestSession
$origin = @{ Origin = "http://127.0.0.1:5173" }
$login = Invoke-RestMethod -Method Post -Uri http://127.0.0.1:8080/api/auth/login `
  -WebSession $session -Headers $origin -ContentType "application/json" `
  -Body '{"username":"EDU-2026-001","password":"<your student password>"}'
Invoke-RestMethod -Uri http://127.0.0.1:8080/api/students/1 -WebSession $session
Invoke-RestMethod -Method Post -Uri http://127.0.0.1:8080/api/chat `
  -WebSession $session -Headers $origin -ContentType "application/json" `
  -Body '{"question":"When is the library open?"}'
Invoke-RestMethod -Method Post -Uri http://127.0.0.1:8080/api/auth/logout `
  -WebSession $session -Headers $origin
```

The password in the sample request is a placeholder, not a default credential.

To confirm authorization behavior, a request to `/api/students/2` with the
student session above must return HTTP 403. Without the `-WebSession` parameter,
any student data request must return HTTP 401. Sign in as `admin` with the
administrator password to read all student IDs; logout revokes that browser
session immediately.

## 4. API endpoints

| Method | Endpoint | Purpose |
| --- | --- | --- |
| GET | `/api/health` | Server health |
| POST | `/api/auth/login` | Sign in and issue an HttpOnly session cookie |
| GET | `/api/auth/me` | Current authenticated account |
| POST | `/api/auth/change-password` | Verify current password and replace its Argon2id hash |
| POST | `/api/auth/logout` | Revoke the current session |
| GET | `/api/students/{id}` | Student information (own record, or any record for Admin) |
| GET | `/api/students/{id}/attendance` | Attendance entries and percentage |
| GET | `/api/students/{id}/results` | Exam scores |
| GET | `/api/students/{id}/fees` | Fee entries and pending total |
| GET | `/api/students/{id}/timetable` | Timetable for the student's department/year |
| GET | `/api/announcements` | Announcements (authenticated) |
| GET | `/api/faqs` | FAQ entries (authenticated) |
| POST | `/api/chat` | Authenticated data-aware FAQ chatbot |

All data endpoints require a valid session. Unauthenticated requests receive
HTTP 401; students requesting a different student's record receive HTTP 403.
Administrators can view all sample student IDs. The HttpOnly, SameSite=Strict
cookie expires after eight hours and is revoked at logout. SQLite stores only
a SHA-256 hash of each session token; passwords use Argon2id (3 passes, 64 MiB
memory, one lane, random 16-byte salt). Login is limited to 10 attempts per
minute per client address.

### Change the signed-in account password

The authenticated `POST /api/auth/change-password` endpoint accepts the
current and new password in JSON. The account is identified exclusively from
the current server-side session; no user ID is accepted. The backend verifies
the current Argon2id hash, requires a new password of at least eight characters
(maximum 1,024 bytes), rejects reuse of the current password, and stores only a
new Argon2id hash using a bound SQL statement. The response never includes a
password or hash. A successful change revokes all other active sessions for
the account and keeps the current session active.

Example request (replace placeholders locally; never log or commit passwords):

```json
{
  "current_password": "<current password>",
  "new_password": "<new password of at least 8 characters>"
}
```

Successful requests return HTTP 200. Malformed input, a wrong current
password, a weak password, or reuse returns HTTP 400; absent or expired
sessions return HTTP 401. The Settings form additionally checks that the
confirmation matches before sending the request. Password-change requests are
restricted to the configured frontend origin.

Sample student IDs are `1` through `7`. IDs `3` through `7` are Rahul Kumar,
Priya Sharma, Aman Singh, Neha Verma, and Rohit Gupta. The existing schema
stores a department and numeric year rather than course and semester, so these
third-semester Computer Science samples use department `Computer Science` and
year `2`. Each has sample attendance, exam-result, and fee records; they share
the existing Computer Science year-2 timetable.

Send the chatbot a JSON body with `Content-Type: application/json`, for example:

```json
{"question":"When is the library open?"}
```

The local FAQ data includes 17 entries covering attendance, fees/payments,
exam results/dates, timetable, library, announcements, and student support.
The `/api/chat` route first detects student-data intents in English and
Hinglish, including timetable, attendance, marks, fees, upcoming exams,
profile information, and announcements. It reads the same SQLite records as
the student APIs and formats concise key-point answers. Day-specific and
follow-up timetable questions use the current chat history.

Students' data intent requests always use the student ID bound to their
authenticated session. The frontend sends a selected `student_id` only for an
authenticated Admin; the backend rejects that field from Student accounts.
No data is fabricated when schema fields are absent. For example, the current
database has no semester, grade/pass-status, attendance-policy, or upcoming
exam schedule field, so those answers say the information is unavailable.

Questions outside those data intents continue to use the saved FAQ matcher,
which prioritizes a matching saved FAQ question before comparing keywords.
Common variations such as `attended`/`present`, `payment`/`tuition`,
`test`/`result`, `schedule`/`timetable`, and `books`/`library` remain
supported. A question with no matching data intent or FAQ asks the user to
rephrase it; the chatbot does not call an external or hosted AI service.

`POST /api/chat` accepts `question` and an optional `history` array containing
up to six `{ "role": "student"|"assistant", "text": "..." }` messages.
For Admin sessions only, `student_id` can identify the selected sample student.
The browser sends the session cookie automatically.

## 5. Run the React frontend

The React/Vite app lives in `frontend\` and uses the API helpers in
`frontend\src\edumindApi.js`. When using `.\start.bat`, do not start a second
frontend manually. To run the frontend manually instead, start the backend
from the project root first, then open another PowerShell window:

```powershell
Set-Location .\frontend
npm.cmd install
npm.cmd run dev
```

Open the local URL printed by Vite (by default `http://127.0.0.1:5173`). The
dashboard verifies the server session before rendering. Students see only
their assigned records; administrators can use the student selector to switch
between sample students. Both roles can use the FAQ chat and other dashboard
data after signing in.

To create a production build, run `npm.cmd run build` from `frontend\`; the
generated files are written to `frontend\dist\`.

## Troubleshooting compiler errors

- **`httplib.h` or `json.hpp: No such file or directory`**: verify both files
  are in `backend\deps\` and that the compile command includes
  `-I".\backend\deps"`.
- **`sqlite3.h: No such file or directory`**: verify `sqlite3.h` is in
  `backend\deps\` and the include path is present.
- **`std::thread`, `std::mutex`, or `std::condition_variable` is not a member
  of `std`**: use the MSYS2 UCRT64 POSIX-thread compiler, not the older
  `C:\MinGW` win32-thread compiler.
- **Missing compiler sub-process/DLL errors**: add
  `C:\msys64\ucrt64\bin` and `C:\msys64\usr\bin` to `PATH` before building.
- **`argon2.h` or Argon2 linker errors**: install
  `mingw-w64-ucrt-x86_64-argon2` in the MSYS2 UCRT64 environment and link with
  `-largon2`.
- **Demo login is unavailable**: set `EDUMIND_DEMO_MODE=1` and both
  `EDUMIND_DEMO_ADMIN_PASSWORD` and `EDUMIND_DEMO_STUDENT_PASSWORD` before the
  first backend start. Existing demo account hashes are not replaced.
- **Winsock/linker errors**: keep `-lws2_32 -lwinpthread` after the source and
  SQLite object file.
- **Port already in use**: set `$env:EDUMIND_PORT = "8081"` before starting,
  then set `$env:VITE_API_BASE_URL = "http://127.0.0.1:8081/api"` before
  starting Vite from the same PowerShell window.
- **Database path cannot be opened**: start from the project root, or pass an
  explicit database path as the executable's first argument.
