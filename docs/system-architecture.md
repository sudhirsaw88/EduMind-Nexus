# EduMind Nexus — System Architecture

**Project report edition · 3 November 2026**

## Architecture diagram

![EduMind Nexus system architecture](./edumind-architecture.svg)

The diagram reflects the implemented application: a React/Vite browser client,
a local C++ REST API, and a SQLite database. Student and administrator API
requests use a server-issued session cookie. The FAQ chatbot is a local,
rule-based feature that matches questions to SQLite FAQ entries; it does not
call a hosted AI service.

## Mermaid flowchart

```mermaid
flowchart LR
    U[Student] --> UI
    A[Administrator] --> UI

    subgraph FE["Browser · React + Vite"]
        UI[Login screen and protected dashboard]
        UI --> RESTCALL[Credentialed JSON requests<br/>HttpOnly session cookie]
        RESTCALL --> RESTRESP[JSON responses]
    end

    subgraph BE["C++14 REST API · cpp-httplib"]
        API[API routes and input validation]
        AUTH[Authentication<br/>Argon2id password verification<br/>session issue, expiry and logout]
        AUTHZ[Authorization<br/>401 unauthenticated<br/>403 forbidden<br/>Student: own ID · Admin: all sample IDs]
        SERVICES[Student information · Attendance · Results<br/>Fees · Timetable · Announcements]
        FAQ[FAQ chatbot<br/>local question normalization<br/>synonyms and keyword relevance]
        API --> AUTH
        API --> AUTHZ
        AUTH --> AUTHZ
        AUTHZ --> SERVICES
        AUTHZ --> FAQ
    end

    subgraph DB["Local SQLite database"]
        USERS[(users<br/>Argon2id password hashes)]
        SESSIONS[(sessions<br/>hashed session tokens and expiry)]
        DATA[(students · attendance · exam_results<br/>fees · timetable · announcements)]
        FAQDATA[(faqs<br/>question, answer, keywords)]
    end

    RESTCALL -->|request| API
    AUTH -->|verify account and session| USERS
    AUTH -->|create, validate or revoke session| SESSIONS
    SERVICES <-->|parameterized queries / results| DATA
    FAQ <-->|FAQ lookup / matching rows| FAQDATA
    SERVICES --> RESTRESP
    FAQ --> RESTRESP
    RESTRESP -->|response| UI
```

## Request and response flow

1. A Student or Administrator opens the React/Vite application and submits the
   login form.
2. The frontend sends the credentials as JSON to `POST /api/auth/login`.
   Credentials are sent over the local development connection; the C++ API
   verifies the stored Argon2id password hash and issues an HttpOnly,
   SameSite=Strict session cookie.
3. On startup, the dashboard checks `GET /api/auth/me`. Subsequent API calls
   include the cookie. The browser does not persist the password or session
   token in local or session storage.
4. The C++ API checks the session and role on the server. Missing or invalid
   authentication returns HTTP 401. A student requesting another student's
   record returns HTTP 403. An Administrator may request any existing sample
   student's record.
5. Authorized route handlers validate inputs, use parameterized SQLite
   queries, and return JSON. The frontend renders the result in the dashboard.
6. FAQ questions are submitted to `POST /api/chat`. The API matches them
   against locally stored FAQ text and keywords and returns the selected
   answer as JSON.
7. Logout calls `POST /api/auth/logout`; the server revokes the database
   session and clears the browser cookie. Sessions expire after eight hours.

## Component descriptions

| Component | Implemented responsibility |
|---|---|
| Student user | Signs in with the assigned student number and can view only their own student record, attendance, results, fees, and timetable. |
| Administrator user | Signs in with the administrator account and can use the dashboard's student selector to view all existing sample student records. |
| React + Vite frontend | Provides the login screen, session restore, protected dashboard, role-specific student selection, dashboard modules, FAQ chat interface, and logout. The API client includes cookies with requests. |
| Authentication | The C++ API verifies Argon2id password hashes and manages server-side sessions. Session tokens are stored in SQLite as hashes. The cookie is HttpOnly and SameSite=Strict, with an eight-hour lifetime. |
| Authorization | Runs in the API, not just in the UI. Student routes compare the requested student ID with the authenticated student's ID; Administrator access is permitted across sample student IDs. |
| C++ REST API | Uses C++14 and cpp-httplib to serve JSON routes, validate request data, authenticate and authorize requests, and coordinate reads from SQLite. The local server binds to loopback. |
| Student information | Returns an existing student's profile through `GET /api/students/{id}`. |
| Attendance | Returns a student's attendance records and summary through `GET /api/students/{id}/attendance`. |
| Examination results | Returns exam-result records through `GET /api/students/{id}/results`. |
| Fees | Returns fee entries and pending-fee summary through `GET /api/students/{id}/fees`. This is sample tracking; it does not process payments. |
| Timetable | Returns the timetable associated with the student's department and year through `GET /api/students/{id}/timetable`. |
| Announcements | Returns published announcement data through `GET /api/announcements`. |
| FAQ chatbot | Accepts a question at `POST /api/chat` and performs local, rule-based matching using saved FAQs, normalized text, synonyms, and keyword relevance. It is not a hosted LLM or external AI service. |
| SQLite database | Persists the student, attendance, exam, fees, timetable, announcement, FAQ, user, and session tables on the local host. The server uses parameterized SQL for user-supplied values. |

## Implemented API surface

| Method | Route | Purpose |
|---|---|---|
| `GET` | `/api/health` | Local server health check; public. |
| `POST` | `/api/auth/login` | Verify credentials and issue a session cookie. |
| `GET` | `/api/auth/me` | Return the identity associated with the current valid session. |
| `POST` | `/api/auth/logout` | Revoke the current session and clear its cookie. |
| `GET` | `/api/students/{id}` | Student profile. |
| `GET` | `/api/students/{id}/attendance` | Attendance entries and summary. |
| `GET` | `/api/students/{id}/results` | Examination results. |
| `GET` | `/api/students/{id}/fees` | Fee records and pending total. |
| `GET` | `/api/students/{id}/timetable` | Department/year timetable. |
| `GET` | `/api/announcements` | Announcement records. |
| `GET` | `/api/faqs` | FAQ records. |
| `POST` | `/api/chat` | Rule-based FAQ response. |

All data routes require a valid session. Cross-origin browser access is limited
to the configured frontend origin; login and logout validate the request
origin. The API's preflight `OPTIONS` handler and health endpoint do not expose
student data.

## Data model shown in the diagram

- `students` is the parent for student-specific records.
- `attendance`, `exam_results`, and `fees` each reference a student ID.
- `timetable` entries are selected by department and academic year.
- `announcements` stores published campus messages.
- `faqs` stores prompt/answer text and matching keywords.
- `users` stores the role, optional student association, and encoded Argon2id
  password hash.
- `sessions` stores a hash of the random session token, its user association,
  creation time, and expiration time.

## Deployment and scope notes

- The documented local setup serves the frontend on `127.0.0.1:5173` and the
  API on `127.0.0.1:8080`. The frontend can override its API base URL with
  `VITE_API_BASE_URL`.
- The C++ server does not implement TLS itself. The diagram describes a local
  development/demo deployment and should not be interpreted as a complete
  production network-security design.
- Demo users are provisioned only when demo mode is enabled. Demo credentials
  and sample data are for local testing, not real institutional accounts or
  student records.
- The project does not currently implement a separate Admin API namespace,
  payment processing, hosted AI inference, or a separate timetable
  administration workflow; none is represented as a completed feature.
