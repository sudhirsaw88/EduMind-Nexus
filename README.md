# EduMind Nexus

**EduMind Nexus** is a local full-stack campus portal and rule-based student assistant demo built with a **C++14 REST API**, **SQLite**, and a **React + Vite** frontend.

> **Demo Project Notice:** This application is a college-project demonstration using **100% fictional sample data** (fictional students, faculty, marks, attendance, fees, timetables, and notices). It runs locally on `127.0.0.1`, does not use paid external AI APIs, and does not process real financial transactions.

---

## Key Features

- **Student & Admin Dashboards:** Role-based views for student profiles, Semester 1 attendance tracking, exam results, fee ledgers, weekly timetables, and campus announcements.
- **Offline Rule-Based Chatbot (`EduMind Assistant`):**
  - Supports **English**, **Hinglish**, and **Hindi (Devanagari)** queries with typo tolerance (Levenshtein edit-distance matching) and synonym canonicalization.
  - Answers personalized queries (`attendance`, `detention/shortage check`, `timetable`, `fees`, `results`, `student profile`) directly from authenticated SQLite records.
  - Answers general college structure queries (HODs, faculty, departments, subjects, classrooms) and 248 institutional FAQs.
- **Authentication & Privacy Controls:**
  - Password hashing with **Argon2id** (`libargon2`).
  - Cookie-based sessions (`edumind_session`) stored as **SHA-256** token hashes in SQLite (`sessions` table).
  - Server-side role checks (`student` vs. `admin`) preventing students from accessing other students' records.
- **Admin Usage Analytics:** Tracks login sessions, page views, and chatbot queries in SQLite (`user_sessions_log`, `user_activities`, `daily_usage_summaries`).

---

## Tech Stack

| Layer | Technologies |
|---|---|
| **Frontend** | React 19, Vite 7, CSS3 (`frontend/src/styles.css`) |
| **Backend** | C++14, `cpp-httplib` (0.18.3), `nlohmann/json` (3.11.3), Windows CNG (`bcrypt`) |
| **Database** | SQLite 3.46.1 (amalgamation in `backend/deps/sqlite3.c`) |
| **Security** | Argon2id (`-largon2`), SHA-256 session token hashing, HttpOnly `SameSite=Strict` cookies |

---

## Project Structure

```text
.
├── backend/
│   ├── deps/                  # Vendored headers & SQLite amalgamation (httplib.h, json.hpp, sqlite3.c/h, faqs_data.h)
│   ├── main.cpp               # C++14 HTTP server, auth, REST endpoints & rule-based chatbot engine
│   ├── reset-student-passwords.* # Local utility to randomize student demo password hashes
│   └── README.md              # Detailed backend build, API & security documentation
├── database/
│   └── demo_college_seed.sql  # Complete SQLite schema + fictional demo college dataset
├── docs/                      # Architecture diagrams, database schema & test/quality reports
├── frontend/
│   ├── src/                   # React components, API client (edumindApi.js) & styles
│   ├── index.html
│   ├── package.json
│   └── vite.config.js
├── start.bat / start.ps1      # Local Windows launcher for backend (port 8080) & frontend (port 5173)
└── stop.bat                   # Stops local backend and frontend processes
```

---

## Prerequisites (Windows)

1. **MSYS2 UCRT64 Toolchain** (GCC/G++ with POSIX threads + Argon2):
   ```bash
   pacman -Syu
   pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-argon2
   ```
2. **Node.js & npm** (for the React + Vite frontend).
3. *(Optional)* **SQLite CLI** (`sqlite3`) if you want to load `database/demo_college_seed.sql` manually into a `.db` file.

---

## Setup & Local Run Instructions

### 1. Install Frontend Dependencies
```powershell
cd frontend
npm install
cd ..
```

### 2. Compile the C++ Backend
From the project root in PowerShell:
```powershell
New-Item -ItemType Directory -Force build | Out-Null
$env:PATH = "C:\msys64\ucrt64\bin;C:\msys64\usr\bin;$env:PATH"

& "C:\msys64\ucrt64\bin\gcc.exe" -O2 -DSQLITE_THREADSAFE=1 `
  -c ".\backend\deps\sqlite3.c" -o ".\build\sqlite3.o"

& "C:\msys64\ucrt64\bin\g++.exe" -std=c++14 -O2 -Wall -Wextra `
  -I".\backend\deps" ".\backend\main.cpp" ".\build\sqlite3.o" `
  -lws2_32 -lwinpthread -largon2 -lbcrypt `
  -o ".\build\edumind_server.exe"
```

### 3. Initialize the Demo Database
SQLite `.db` files are excluded from version control. You can either:
- **Load the full fictional college dataset** (`8` departments, `20` teachers, `80` students, `248` FAQs) from the SQL seed script:
  ```powershell
  sqlite3 database\edumind.db ".read database/demo_college_seed.sql"
  ```
- **Or let the backend auto-create** a minimal starter database at `database\edumind.db` on first startup (set `EDUMIND_DEMO_MODE=1`, `EDUMIND_DEMO_ADMIN_PASSWORD`, and `EDUMIND_DEMO_STUDENT_PASSWORD` with 12+ character passwords to seed starter accounts).

### 4. Start the Application
Run the launcher from the project root:
```powershell
.\start.bat
```
- **Frontend:** `http://127.0.0.1:5173`
- **Backend API:** `http://127.0.0.1:8080`

To stop the servers:
```powershell
.\stop.bat
```

---

## Environment Variables (Optional)

| Variable | Default | Purpose |
|---|---|---|
| `EDUMIND_PORT` | `8080` | Backend listening port on `127.0.0.1` |
| `EDUMIND_DB` | `database/edumind.db` | Path to SQLite database file |
| `EDUMIND_FRONTEND_ORIGIN` | `http://127.0.0.1:5173` | Allowed CORS origin |
| `EDUMIND_COOKIE_SECURE` | `0` | Set to `1` behind an HTTPS reverse proxy |
| `EDUMIND_DEMO_MODE` | `0` | Set to `1` to seed starter accounts if missing |

---

## Security & Pre-Deployment Notice

- Never commit `.db` files, `.env` files, cookies, or real user data.
- Authentication in `/api/auth/login` strictly requires a non-empty password verified against the stored **Argon2id** hash (`argon2id_verify`).
- The demo SQL seed (`database/demo_college_seed.sql`) uses fictional identities and demo Argon2id hashes; **before deploying publicly or hosting online**, regenerate unique passwords/hashes for all accounts, set `EDUMIND_FRONTEND_ORIGIN` to your exact HTTPS origin, and run behind a TLS-terminating reverse proxy with `EDUMIND_COOKIE_SECURE=1`.

---

## Documentation

Additional design, schema, and testing reports are available in the [`docs/`](docs/) directory:
- [`docs/system-architecture.md`](docs/system-architecture.md)
- [`docs/database-schema.md`](docs/database-schema.md)
- [`docs/chatbot-quality-report.md`](docs/chatbot-quality-report.md)
- [`docs/demo-dataset-report.md`](docs/demo-dataset-report.md)
- [`backend/README.md`](backend/README.md)
