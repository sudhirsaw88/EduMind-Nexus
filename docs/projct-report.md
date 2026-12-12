# EduMind Nexus

## 1. Cover Page

## AI Chatbot for Student Information and Queries

### Project Idea 106

**Final College Project Report**

---

| Student details | Information |
|---|---|
| Student name | **Aarav Mehta** |
| Roll number | **25-CS-001** |
| Semester / programme | **5th Semester / B.Tech** |
| Department | **Computer Science** |
| College name | **ABC institute of technology** |
| Project guide | **Dr. Neha Verma** |
| Academic year | **2025–2027** |
| Submission date | **12 November 2025** |

> [!NOTE]
> **SAMPLE / DEMO DETAILS:** The student, faculty, and institutional information shown in this report (Aarav Mehta, ABC institute of technology, etc.) are fictional sample details used for format and template demonstration purposes, not verified personal or institutional information.

> **College logo placeholder:** Insert the approved college logo above the
> project title if required by the submission format.

---

## 2. Certificate Placeholder

> [!NOTE]
> **SAMPLE / DEMO DETAILS:** The names, designations, and institution below are fictional sample entries for demonstration. Replace with verified institutional details and signatures before final submission.

This is to certify that the project report entitled **“EduMind Nexus – AI
Chatbot for Student Information and Queries (Project Idea 106)”** has been
prepared by **Aarav Mehta**, Roll Number **25-CS-001**, of
**Department of Computer Science (B.Tech)**, **ABC institute of technology**, during the academic year
**2025–2027**.

The work is submitted in partial fulfilment of the requirements for
**B.Tech in Computer Science**. The project was completed under the guidance of
**Dr. Neha Verma**.

| Project guide | Head of department | Principal |
|---|---|---|
| Signature: __________ | Signature: __________ | Signature: __________ |
| Name: Dr. Neha Verma | Name: Dr. Rajesh Sharma | Name: Dr. Anil Kapoor |
| Date: 12 November 2025 | Date: 12 November 2025 | Date: 12 November 2025 |

> Replace this placeholder with the official certificate wording and
> signatures supplied by the college.

---

## 3. Declaration Placeholder

> [!NOTE]
> **SAMPLE / DEMO DETAILS:** Fictional sample student declaration for template preview.

I, **Aarav Mehta**, Roll Number **25-CS-001**, declare that this report,
entitled **“EduMind Nexus – AI Chatbot for Student Information and Queries
(Project Idea 106)”**, is submitted as part of my academic project work. The
report describes the implementation inspected in the project files. Sources
and references used in preparing this report are listed in the References
section.

**Student signature:** ____________________  
**Place:** Mohali, Punjab  
**Date:** 12 November 2025

> Complete this declaration only after checking the college's required
> academic integrity statement.

---

## 4. Acknowledgement

I would like to thank **Dr. Neha Verma**, the **Department of Computer Science**, and **ABC institute of technology**
for their guidance and support during this project. I also thank my
classmates, friends, and family for their encouragement.

This project helped me practise frontend development, C++ API development,
SQLite database design, session-based authentication, and software testing.

---

## 5. Abstract

EduMind Nexus is a student information and query system developed as a
college project. It provides a browser dashboard for student information,
attendance, examination results, fee records, timetable, and announcements.
It also includes a FAQ chatbot that helps users find answers to common campus
questions.

The frontend is built with React and Vite. It communicates with a C++ REST API
that reads application data from an SQLite database. Student and
Administrator sign-in is implemented using Argon2id password hashes and
server-side sessions delivered in an HttpOnly cookie. The API checks roles
and student IDs before returning private student data. Students are limited
to their own records, while an Administrator can view all sample student
records.

The chatbot is rule-based. It compares a question with locally stored FAQ
questions and keywords using text normalization, related terms, and keyword
relevance. It does not use a hosted AI model. The database contains nine
tables and fictional sample data. The project is intended for demonstration
and learning; it does not process payments or contain real institutional
records.

**Keywords:** student information system, C++, React, Vite, SQLite, REST API,
Argon2id, session authentication, role-based access, FAQ chatbot.

---

## 6. Introduction

Students often need to check several kinds of academic information, such as
attendance, marks, fees, class schedules, and campus notices. If this
information is available only through separate sources, students may need
extra time to find it. A common question may also be asked repeatedly by many
students.

EduMind Nexus brings sample student information and FAQ answers into one
dashboard. A user signs in through a web page. The frontend sends requests
to a C++ REST API, and the API reads the required rows from SQLite. The system
also uses authentication and role checks so a student can view only their
own records.

The project title includes “AI Chatbot” because it provides a conversational
question-and-answer interface. The implemented chatbot is a local,
rule-based FAQ matcher, not a generative AI model. This report describes only
the features found in the project source and database.

## 7. Problem Statement

Students need a simple way to view common academic information and get
answers to routine campus questions. A dashboard that returns private
student records must also verify the user's identity and restrict each
student to their own data.

The project therefore addresses the following problem:

> How can a small web application provide a unified view of sample student
> information and FAQ answers, while protecting student records through
> server-side Student and Administrator authentication?

## 8. Objectives

The objectives of EduMind Nexus are:

1. Provide a React dashboard for student academic information.
2. Display student profile, attendance, results, fee records, timetable, and
   announcements from SQLite data.
3. Offer a simple FAQ question-and-answer interface.
4. Provide separate Student and Administrator roles.
5. Store passwords as Argon2id hashes instead of plaintext.
6. Use server-side sessions and logout revocation.
7. Enforce record-level authorization in the C++ backend.
8. Use a lightweight local SQLite database for the demonstration.
9. Keep the system easy to build and run on Windows with MinGW/MSYS2.

## 9. Existing System

In a basic manual workflow, student information may be spread across paper
records, spreadsheets, notice boards, or separate applications. A student
may need to contact staff or search multiple locations to answer routine
questions.

This project does not claim that every college uses the same process. It
provides a small demonstration of how a dashboard and a local FAQ service
can bring selected sample information together.

## 10. Proposed System

EduMind Nexus proposes a three-part local application:

1. **Frontend:** React and Vite present the login page and role-aware
   dashboard in the browser.
2. **Backend:** A C++14 REST API validates requests, authenticates the
   session, applies role checks, queries SQLite, and returns JSON.
3. **Database:** SQLite stores sample student data, FAQ content, user
   password hashes, and session hashes.

The backend is authoritative for authorization. Hiding a student selector
from the Student UI is not treated as sufficient access control: each
private API request is checked by the server.

## 11. Hardware and Software Requirements

The following are practical development requirements, not benchmarked
minimums:

### Hardware

- 64-bit Windows computer.
- Dual-core processor or better.
- 4 GB RAM minimum; 8 GB recommended when running VS Code, Node.js, and the
  compiler together.
- Approximately 1 GB of free disk space for the project, compiler, and
  frontend dependencies.
- Keyboard, display, and pointing device.

### Software

| Software | Project use |
|---|---|
| Windows 11 | Development and local runtime environment used for this project |
| MSYS2 UCRT64 MinGW-w64 GCC/G++ | Builds the C++14 server and SQLite amalgamation |
| Argon2 library for MSYS2 UCRT64 | Password hash generation and verification |
| Node.js and npm | Installs frontend dependencies and runs Vite |
| React 19 | Frontend user interface |
| Vite 7 | Frontend development server and production build |
| SQLite 3.46.1 amalgamation | Embedded relational database |
| cpp-httplib 0.18.3 | C++ HTTP server and REST routes |
| nlohmann/json 3.11.3 | JSON parsing and serialization |
| VS Code (optional) | Editing and project tasks |
| Modern web browser | Uses the React application |

Exact dependency versions for the backend and Windows build commands are
recorded in [backend/README.md](../backend/README.md). Installed frontend
manifest versions are recorded in `frontend/package.json` and
`frontend/package-lock.json`.

## 12. Technology Description

### C++ REST API backend

The backend uses C++14 and cpp-httplib. It exposes JSON routes for login,
session lookup, logout, student data, announcements, FAQs, and chatbot
questions. It performs input validation, authentication, authorization, and
database access.

### React.js and Vite frontend

React renders the login screen and dashboard components. Vite provides the
frontend development server and production build. The frontend API helper
uses `fetch`, JSON request bodies, and `credentials: "include"` so the browser
sends the session cookie.

### SQLite database

SQLite is embedded into the C++ server from the supplied amalgamation. It
stores the sample data and authentication records in
`database/edumind.db`. The backend prepares SQL statements and binds user
values rather than joining untrusted input into query strings.

### Rule-based FAQ and student-data chatbot

The authenticated chatbot detects common English, Hindi, and Hinglish
student-data intents such as timetable, attendance, results, fees, student
details, and announcements. It reads the signed-in student's records from the
same SQLite tables used by the dashboard APIs and answers with direct key
points. Day-specific and short follow-up questions can use the current chat
history. Other campus questions continue through the local FAQ question and
keyword matcher. If no data intent or FAQ matches, the chatbot asks the user
to rephrase; it does not call a hosted AI model or invent missing records.

### Argon2id and session authentication

Passwords are stored as Argon2id encoded hashes with a random salt. A
successful login creates a random session token. The browser receives the
token only in an HttpOnly cookie; SQLite stores its SHA-256 hash and expiry
time. Logout deletes the server-side session and clears the cookie.

## 13. System Architecture

The system has a browser frontend, a local C++ API, and a local SQLite
database. The frontend does not open the database file directly.

![EduMind Nexus system architecture](./edumind-architecture.svg)

The detailed architecture, request flow, route list, component definitions,
and deployment notes are in
[docs/system-architecture.md](./system-architecture.md).

### Main request flow

1. Student or Administrator enters credentials in the React login page.
2. React submits the username and password as JSON to the login endpoint.
3. C++ verifies the user's Argon2id hash and issues an HttpOnly session
   cookie.
4. React checks the current session and requests dashboard data.
5. C++ verifies the session and role, queries SQLite, and returns JSON.
6. React renders the response.
7. Logout deletes the session in SQLite and clears the browser cookie.

## 14. Module Description

| Module | Description |
|---|---|
| Login and session | Signs in a user, restores the browser session, and logs out |
| Student role | Views profile and academic data only for its linked student ID |
| Administrator role | Uses the dashboard student selector to view the seven sample students |
| Student information | Displays name, student number, department, year, email, and phone |
| Attendance | Displays attendance rows and a summary including total classes, present count, and percentage |
| Examination results | Displays recorded course assessments, dates, scores, and maximum marks |
| Fees | Displays sample fee descriptions, amounts, due dates, and paid/pending status |
| Timetable | Displays entries selected by the student's department and year |
| Announcements | Displays the seeded campus notices |
| FAQ chatbot | Matches a submitted question against local FAQ text and returns a saved answer |
| Search and navigation | Provides dashboard navigation and in-page search/navigation controls |

The fee module is a display of sample data; it does not initiate or record
real financial transactions. The chatbot does not call an external or hosted
AI service.

## 15. Database Design

The inspected SQLite database contains nine application tables:

| Table | Purpose |
|---|---|
| `students` | Student profile and department/year values |
| `attendance` | Per-student, per-course attendance entries |
| `exam_results` | Per-student exam and assessment scores |
| `fees` | Sample fee items and status |
| `timetable` | Schedule rows keyed by department and year |
| `announcements` | Published campus notices |
| `faqs` | FAQ prompts, answers, and matching keywords |
| `users` | Username, role, Argon2id password hash, and optional student link |
| `sessions` | Hashed session token, owning user, creation time, and expiry time |

The database has declared foreign keys from attendance, results, and fees to
students; from users to students; and from sessions to users. The timetable
is selected by department and year in application logic and has no declared
foreign key to `students`.

The full inspected column dictionary, constraints, relationships, SQL
examples, and ER model are documented in
[docs/database-schema.md](./database-schema.md).

### Data snapshot

The following counts were observed in the local database during report
preparation. Counts describe the current demo database and may change if
records are added:

| Table | Observed rows |
|---|---:|
| `students` | 7 |
| `attendance` | 20 |
| `exam_results` | 8 |
| `fees` | 13 |
| `timetable` | 3 |
| `announcements` | 2 |
| `faqs` | 72 |
| `users` | 8 |
| `sessions` | 0 at inspection |

The current user table contains one Administrator and seven Student accounts.
The session count is time-dependent and was zero when inspected.

## 16. ER Diagram

The following Mermaid ER diagram shows the declared database relationships.
The complete database documentation includes column constraints as well.

```mermaid
erDiagram
    students {
        INTEGER id PK
        TEXT student_number UK
        TEXT full_name
        TEXT email
        TEXT department
        INTEGER year
        TEXT phone
    }

    attendance {
        INTEGER id PK
        INTEGER student_id FK
        TEXT course_code
        TEXT course_name
        TEXT class_date
        TEXT status
    }

    exam_results {
        INTEGER id PK
        INTEGER student_id FK
        TEXT course_code
        TEXT course_name
        TEXT exam_name
        TEXT exam_date
        REAL score
        REAL max_score
    }

    fees {
        INTEGER id PK
        INTEGER student_id FK
        TEXT description
        REAL amount
        TEXT due_date
        TEXT status
    }

    timetable {
        INTEGER id PK
        TEXT department
        INTEGER year
        TEXT day_of_week
        TEXT start_time
        TEXT end_time
        TEXT course_code
        TEXT course_name
        TEXT room
    }

    announcements {
        INTEGER id PK
        TEXT title
        TEXT message
        TEXT published_at
    }

    faqs {
        INTEGER id PK
        TEXT question
        TEXT answer
        TEXT keywords
    }

    users {
        INTEGER id PK
        TEXT username UK
        TEXT password_hash
        TEXT role
        INTEGER student_id FK, UK
    }

    sessions {
        TEXT token_hash PK
        INTEGER user_id FK
        INTEGER created_at
        INTEGER expires_at
    }

    students ||--o{ attendance : records
    students ||--o{ exam_results : receives
    students ||--o{ fees : owes
    students ||--o| users : authenticates
    users ||--o{ sessions : owns
```

`timetable`, `announcements`, and `faqs` have no declared foreign-key
relationships. The student-to-timetable association is an application lookup
by department and year.

## 17. Data Flow Diagrams

### DFD Level 0 — Context diagram

```mermaid
flowchart LR
    S[Student] -->|Login, own-data request, FAQ question| E((EduMind Nexus))
    A[Administrator] -->|Login, sample-student selection, dashboard request| E
    E -->|Dashboard data, FAQ answer, login result| S
    E -->|Selected student data, FAQ answer, login result| A
    E <-->|Read/write application records and authentication sessions| DB[(SQLite database)]
```

### DFD Level 1 — Main processes and data stores

```mermaid
flowchart LR
    P1[1. Authenticate user<br/>Argon2id and session handling]
    P1 -->|Valid session cookie| P2[2. Authorize request<br/>role and student-ID check]
    P2 -->|Student / Administrator request| P3[3. Retrieve student dashboard data]
    P3 <-->|Profile, attendance, results, fees, timetable| D2[(student data tables)]
    P2 -->|Authenticated question and short chat history| P4[4. Detect intent]
    P4 -->|Student-data intent| P5[5. Read matching records]
    P5 <-->|Own records or Admin-selected student| D2
    P4 -->|Other campus question| P6[6. Match local FAQ]
    P6 <-->|Questions, answers, keywords| D3[(faqs)]
    S[Student] -->|Credentials| P1
    A[Administrator] -->|Credentials| P1
    P1 <-->|Read user hash / create or revoke session| D1[(users and sessions)]
    P3 -->|JSON dashboard data| S
    P3 -->|JSON selected student data| A
    P5 -->|Key-point answer from stored records| S
    P5 -->|Key-point answer for selected student| A
    P6 -->|Saved FAQ answer or rephrase prompt| S
    P6 -->|Saved FAQ answer or rephrase prompt| A
    D4[(announcements)] --> P3
    P1 -->|401 invalid or missing session| S
    P2 -->|403 Student requests another ID| S
```

## 18. API Documentation

All routes below are implemented by the C++ server. All data routes require a
valid session except the public health endpoint and preflight requests.

| Method | Endpoint | Purpose | Access |
|---|---|---|---|
| `GET` | `/api/health` | Health check | Public |
| `POST` | `/api/auth/login` | Verify credentials and issue session cookie | Public; validates login body |
| `GET` | `/api/auth/me` | Return the current authenticated user | Authenticated |
| `POST` | `/api/auth/change-password` | Verify current password, store a new Argon2id hash, revoke other sessions | Authenticated; current session remains active |
| `POST` | `/api/auth/logout` | Revoke session and clear cookie | Authenticated |
| `GET` | `/api/students/{id}` | Return student profile | Own student or Admin |
| `GET` | `/api/students/{id}/attendance` | Attendance entries and summary | Own student or Admin |
| `GET` | `/api/students/{id}/results` | Exam result entries | Own student or Admin |
| `GET` | `/api/students/{id}/fees` | Fee rows and pending total | Own student or Admin |
| `GET` | `/api/students/{id}/timetable` | Department/year timetable | Own student or Admin |
| `GET` | `/api/announcements` | Published notices | Authenticated |
| `GET` | `/api/faqs` | FAQ entries | Authenticated |
| `POST` | `/api/chat` | Detect a data intent and return the authenticated student's records, or answer from local FAQs | Authenticated |

### Request examples

Login request:

```json
{
  "username": "EDU-2026-001",
  "password": "<locally configured demo password>"
}
```

Chat request:

```json
{
  "question": "Mujhe mera time table do",
  "history": [
    { "role": "student", "text": "Mujhe mera time table do" }
  ]
}
```

Chat history is optional and limited to the last six student/assistant
messages. The frontend sends a selected `student_id` only for an Admin
session; the backend rejects that field from Students. Student requests use
the student ID from the authenticated session. If the stored schema does not
include a requested value (for example, semester, grade/pass status, or an
upcoming exam timetable), the answer says that it is unavailable. The
`announcements` table has no category field.

Change-password request (the session cookie is sent automatically by the
frontend):

```json
{
  "current_password": "<current password>",
  "new_password": "<new password of at least 8 characters>"
}
```

Login returns a public user object with `id`, `username`, `role`, and
`student_id` (null for an Admin). The session token is delivered in a cookie,
not in the JSON body.

### Response and error behavior

- `200 OK`: successful login, identity lookup, or data response.
- `200 OK`: successful password change; response contains only a status
  message, never a password hash.
- `204 No Content`: successful logout.
- `400 Bad Request`: missing or malformed login/chat/password-change data,
  incorrect current password, new password shorter than eight characters,
  reuse of the current password, confirmation mismatch in the frontend,
  invalid student ID, or empty question.
- `401 Unauthorized`: absent, invalid, or expired session, or invalid
  username/password.
- `403 Forbidden`: disallowed request origin or a Student requests a
  different student's record.
- `404 Not Found`: route or student record does not exist.
- `429 Too Many Requests`: login rate limit reached.
- `500 Internal Server Error`: unexpected server/database failure.

The backend limits login attempts to ten per minute per client address.
Detailed endpoint behavior is also documented in
[backend/README.md](../backend/README.md).

The password-change route derives the account ID from the authenticated
HttpOnly session. It verifies the current Argon2id hash, writes a new Argon2id
hash using a parameterized SQLite update, revokes that account's other active
sessions, and preserves the current session.

## 19. Authentication and Security

1. **Password hashing:** Passwords are processed with Argon2id, using a
   random 16-byte salt, time cost 3, memory cost 65,536 KiB, parallelism 1,
   and a 32-byte output. The encoded hash is stored in `users.password_hash`;
   plaintext passwords are not stored.
2. **Session token:** The server generates a random 32-byte token using
   Windows CNG. The browser receives its hexadecimal form only in an
   HttpOnly cookie. SQLite stores a SHA-256 hash of the token.
3. **Cookie properties:** `HttpOnly`, `SameSite=Strict`, `Path=/`, and an
   eight-hour `Max-Age` are set. `Secure` is added when
   `EDUMIND_COOKIE_SECURE=1`.
4. **Session validation:** Each private request looks up the token hash and
   checks that the session expiry time is in the future.
5. **Logout:** The current session row is deleted, and the cookie is cleared.
6. **Authorization:** Students are restricted to their linked `student_id`.
   Admin role can read records for all existing sample student IDs.
7. **SQL input handling:** Database query values are bound to prepared
   SQLite statements.
8. **Origin and CORS:** The server allows the configured frontend origin and
   validates Origin on login and logout. Cookies are sent with frontend
   requests.
9. **Demo provisioning:** Demo accounts are created only when demo mode is
   explicitly enabled and process environment passwords are provided.
   Existing account hashes are not overwritten on later starts.
10. **Deployment limit:** The C++ server binds to `127.0.0.1` and does not
    implement TLS. The documented configuration is for local development.
    Any remote deployment needs a properly configured TLS-terminating
    reverse proxy and production account provisioning. Demo mode must not be
    enabled in production.

## 20. Implementation

The application is implemented in two main parts:

### Backend

- `backend/main.cpp` contains the HTTP routes, schema initialization, sample
  data seeding, database helpers, authentication, authorization, and FAQ
  matching.
- SQLite is compiled into the server from `backend/deps/sqlite3.c`.
- User-provided SQL values use prepared statements and bound parameters.
- Demo seed statements use `INSERT OR IGNORE` so repeated initialization does
  not overwrite existing sample rows.

### Frontend

- `frontend/src/main.jsx` mounts the React application.
- `frontend/src/App.jsx` contains the login page, session restore flow,
  dashboard, role-specific student selection, and logout action.
- `frontend/src/edumindApi.js` centralizes JSON HTTP requests and includes
  browser credentials.
- `frontend/src/styles.css` provides the responsive dashboard and login
  styles.

### Build and run

The frontend is built with `npm.cmd run build` from `frontend`. The backend
uses MSYS2 UCRT64 MinGW-w64; detailed dependency installation and PowerShell
commands are in [backend/README.md](../backend/README.md).

## 21. Testing with Actual Test Results

Tests were executed against the actual C++ source. Authentication regression
tests used a temporary copy of the SQLite database; the original database
was not used for test credential changes. The test copy was removed after
the run.

| Test | Expected result | Observed result | Status |
|---|---|---|---|
| Compile current C++ backend using MinGW UCRT64 | Build succeeds | Build completed and isolated server started | Pass |
| Valid Student login | `200`, Student role and linked student ID | `200`; `EDU-2026-001` authenticated as student ID 1 | Pass |
| Valid Admin login | `200`, Admin role | `200`; authenticated as Admin | Pass |
| Invalid password | `401` | `401` | Pass |
| Student reads own profile | `200` | `200` | Pass |
| Student reads own attendance | `200` | `200` | Pass |
| Student requests a different student's record | `403` | `403` | Pass |
| Admin reads sample student records | `200` for IDs 1–7 | All seven requests returned `200` | Pass |
| Private request with no login | `401` | Attendance request returned `401` | Pass |
| Logout | `204` and session invalidated | `204`; following private request returned `401` | Pass |
| Logout database effect | Session row is removed | Session row count changed from 1 to 0 | Pass |
| Missing login field | `400` | `400` | Pass |
| Invalid student ID `0` | `400` | `400` in the isolated security test | Pass |
| SQL injection-style login input | Must not bypass authentication | Returned `401` in the isolated security test | Pass |
| Expired session | `401` | Expired session returned `401` in the isolated security test | Pass |
| Password and token storage | Argon2id password hashes and hashed session tokens | User hashes had `$argon2id$` prefix; stored session tokens were checked as 64-character SHA-256 hex hashes in the isolated security test | Pass |
| Preserve database structure and existing non-auth data | Existing business tables/data unchanged | Test copy retained all nine table definitions and original business-table data digests | Pass |
| React production build | Vite build succeeds | `npm.cmd run build` succeeded; Vite 7.3.7 transformed 25 modules | Pass |
| Live local API health | Health response is `ok` | `http://127.0.0.1:8080/api/health` returned `ok` | Pass |

The test credentials were temporary process-only values and are intentionally
not printed in this report. The live database was inspected separately:
it contained nine tables, seven students, one Admin and seven Student
accounts. All eight live password hashes were verified to have the Argon2id
encoded prefix. Counts are an inspection snapshot, not a permanent test
fixture.

These are component and integration checks for the demonstrated local
configuration. They do not constitute a formal penetration test, load test,
or production deployment certification.

## 22. Advantages

- Combines several student information views in one dashboard.
- Uses a small local database suitable for an academic demonstration.
- Provides a clear separation between browser UI, REST API, and database.
- Applies authorization in the backend rather than relying only on UI
  visibility.
- Uses Argon2id password hashes instead of plaintext password storage.
- Uses expiring, revocable sessions and an HttpOnly cookie.
- Provides a local FAQ matcher for common questions.
- Uses prepared statements for bound database values.
- Can be built with MinGW/MSYS2 and run locally on Windows.

## 23. Limitations

- Data is fictional sample data and is not connected to a live college
  information system.
- The FAQ chatbot is rule-based and cannot generate answers outside the
  stored FAQ knowledge.
- The backend is local-only, binds to loopback, and does not provide TLS.
- The demo fee module displays sample data only; it does not process
  payments.
- There is no separate Admin API namespace; Admin access is enforced by role
  checks on the existing routes.
- The timetable is associated by department and year rather than a declared
  student-to-timetable foreign key.
- No production account lifecycle, password reset, multi-factor
  authentication, or centralized identity provider is implemented.
- The project has not been evaluated for production-scale load or deployment
  reliability.

## 24. Future Scope

Possible future work, not claimed as currently implemented, includes:

1. Connect the API to an institution-approved, maintained student database.
2. Add secure account creation, password change, and account recovery
   workflows.
3. Add HTTPS deployment, centralized logging, backups, and monitoring.
4. Add a dedicated Admin management interface with carefully scoped write
   operations.
5. Add real timetable relationships and academic term/semester data if
   required by the college.
6. Expand FAQ content through an authorized content-management workflow.
7. Evaluate whether a hosted or locally deployed language model is suitable
   for chatbot responses, while retaining access control and verified
   information sources.
8. Add automated test suites and deployment checks for supported platforms.

## 25. Conclusion

EduMind Nexus demonstrates a web-based approach to presenting student
information and answering common queries. React and Vite provide the
dashboard, a C++ REST API handles requests and access checks, and SQLite
stores the sample application data. The implemented Student/Admin roles,
Argon2id password hashing, and expiring server-side sessions provide the
authentication foundation for the demonstration.

The FAQ chatbot is intentionally described as rule-based because that is
what the current source implements. Tests executed for the local demo
verified login, role-based record access, logout revocation, database
preservation in an isolated test copy, and a successful frontend build. The
project is a learning prototype and needs further security, operational,
and data-governance work before any production use.

## 26. References

1. EduMind Nexus project source: `backend/main.cpp`.
2. EduMind Nexus setup and API notes:
   [backend/README.md](../backend/README.md).
3. EduMind Nexus system architecture:
   [docs/system-architecture.md](./system-architecture.md) and
   [architecture SVG](./edumind-architecture.svg).
4. EduMind Nexus inspected database schema:
   [docs/database-schema.md](./database-schema.md).
5. React documentation, https://react.dev/ .
6. Vite documentation, https://vite.dev/ .
7. SQLite documentation, https://www.sqlite.org/docs.html .
8. Argon2 specification, RFC 9106, https://www.rfc-editor.org/rfc/rfc9106 .
9. cpp-httplib project documentation,
   https://github.com/yhirose/cpp-httplib .
10. nlohmann/json documentation,
    https://json.nlohmann.me/ .

---

## Screenshot Placeholders

Replace each placeholder with a screenshot captured from the submitted build.
Use fictional/demo records only and do not include passwords, session tokens,
or private real student data.

### Screenshot 1 — Login page

> **[Insert screenshot of the EduMind Nexus login page here]**

### Screenshot 2 — Student dashboard

> **[Insert screenshot of a Student dashboard showing only that student's
> sample information here]**

### Screenshot 3 — Administrator dashboard

> **[Insert screenshot of the Administrator dashboard and student selector
> here]**

### Screenshot 4 — FAQ chatbot

> **[Insert screenshot showing a sample FAQ question and response here]**

### Screenshot 5 — Attendance or results module

> **[Insert screenshot of one academic data module here]**

### Screenshot 6 — Announcements and timetable

> **[Insert screenshot showing the timetable and/or campus announcements
> here]**
