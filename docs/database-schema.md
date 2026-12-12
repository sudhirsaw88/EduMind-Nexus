# EduMind Nexus — Database Schema

**Inspection date:** 3 November 2026  
**Database inspected:** `database/edumind.db`  
**Schema source:** `backend/main.cpp`, `InitializeDatabase`

This document records the tables and constraints present in the SQLite
database, cross-checked against the C++ schema creation statements. No columns
or tables have been inferred. There are **9 application tables**:
`announcements`, `attendance`, `exam_results`, `faqs`, `fees`, `sessions`,
`students`, `timetable`, and `users`.

## Entity-relationship diagram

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

    students ||--o{ attendance : "student_id"
    students ||--o{ exam_results : "student_id"
    students ||--o{ fees : "student_id"
    students ||--o| users : "student_id (unique; nullable for Admin)"
    users ||--o{ sessions : "user_id"
```

The ER diagram shows only declared foreign-key relationships. `timetable`
has no foreign key to `students`: the C++ API finds timetable rows by matching
the student's `department` and `year`. `announcements` and `faqs` are standalone
tables without declared foreign keys.

## Constraint notation and SQLite details

- **PK** means declared primary key; **FK** means declared foreign key;
  **UNIQUE** means a unique constraint/index; **NOT NULL** means explicitly
  declared in the table definition.
- In the actual database, `id INTEGER PRIMARY KEY` columns are SQLite rowid
  aliases. SQLite reports `notnull=0` for these in `PRAGMA table_info`; they
  are still primary keys and SQLite assigns a rowid when an ID is omitted.
- `sessions.token_hash` is declared `TEXT PRIMARY KEY`, without an explicit
  `NOT NULL` clause. `PRAGMA table_info` likewise reports `notnull=0`. This is
  documented as declared rather than silently strengthening the stored
  schema. The application creates sessions using a generated token hash.
- No column in these tables has a declared default value.
- The tables `attendance`, `fees`, and `users` also have `CHECK` constraints;
  these are listed with their respective tables.
- `users.username` has `UNIQUE COLLATE NOCASE`; uniqueness is
  case-insensitive.
- `users.student_id` is nullable and UNIQUE. A student user must have a
  student ID under the role `CHECK`; an Admin must have `student_id IS NULL`.
  SQLite permits multiple NULLs in a UNIQUE column.
- The explicitly named index is `idx_sessions_expires_at` on
  `sessions(expires_at)`. Unique constraints and primary keys also have
  SQLite-managed indexes.

## Table definitions

### `students`

**Purpose:** Stores each sample student's profile and the department/year
values used by the dashboard and timetable lookup.

| Column | Declared type | PK | FK | NOT NULL | UNIQUE | Notes |
|---|---|:---:|---|:---:|:---:|---|
| `id` | `INTEGER` | Yes | — | Not explicitly declared; rowid alias | Yes, as PK | Student record ID |
| `student_number` | `TEXT` | — | — | Yes | Yes | Login username for demo student accounts |
| `full_name` | `TEXT` | — | — | Yes | — | Student name |
| `email` | `TEXT` | — | — | Yes | — | Email value |
| `department` | `TEXT` | — | — | Yes | — | Used to select timetable |
| `year` | `INTEGER` | — | — | Yes | — | Academic year; used to select timetable |
| `phone` | `TEXT` | — | — | Yes | — | Phone value |

**Relationships:** Parent of `attendance`, `exam_results`, and `fees`
through each table's `student_id`. Optional parent of at most one `users` row
through `users.student_id`.

### `attendance`

**Purpose:** Stores dated attendance entries by student and course.

| Column | Declared type | PK | FK | NOT NULL | UNIQUE | Notes |
|---|---|:---:|---|:---:|:---:|---|
| `id` | `INTEGER` | Yes | — | Not explicitly declared; rowid alias | Yes, as PK | Attendance row ID |
| `student_id` | `INTEGER` | — | `students(id)` | Yes | — | Student who attended the class |
| `course_code` | `TEXT` | — | — | Yes | — | Course identifier |
| `course_name` | `TEXT` | — | — | Yes | — | Course display name |
| `class_date` | `TEXT` | — | — | Yes | — | Class date |
| `status` | `TEXT` | — | — | Yes | — | `CHECK`: `present`, `absent`, or `late` |

**Relationships:** Many attendance rows refer to one `students` row.
Foreign-key delete/update actions are `NO ACTION`.

### `exam_results`

**Purpose:** Stores a student's course assessment, date, score, and maximum
score.

| Column | Declared type | PK | FK | NOT NULL | UNIQUE | Notes |
|---|---|:---:|---|:---:|:---:|---|
| `id` | `INTEGER` | Yes | — | Not explicitly declared; rowid alias | Yes, as PK | Result row ID |
| `student_id` | `INTEGER` | — | `students(id)` | Yes | — | Student who received the result |
| `course_code` | `TEXT` | — | — | Yes | — | Course identifier |
| `course_name` | `TEXT` | — | — | Yes | — | Course display name |
| `exam_name` | `TEXT` | — | — | Yes | — | Assessment name |
| `exam_date` | `TEXT` | — | — | Yes | — | Exam date |
| `score` | `REAL` | — | — | Yes | — | Achieved score |
| `max_score` | `REAL` | — | — | Yes | — | Maximum possible score |

**Relationships:** Many result rows refer to one `students` row.
Foreign-key delete/update actions are `NO ACTION`.

### `fees`

**Purpose:** Stores sample fee items and their payment status. This table is
for dashboard display; the project does not process payments.

| Column | Declared type | PK | FK | NOT NULL | UNIQUE | Notes |
|---|---|:---:|---|:---:|:---:|---|
| `id` | `INTEGER` | Yes | — | Not explicitly declared; rowid alias | Yes, as PK | Fee row ID |
| `student_id` | `INTEGER` | — | `students(id)` | Yes | — | Student responsible for the fee |
| `description` | `TEXT` | — | — | Yes | — | Fee description |
| `amount` | `REAL` | — | — | Yes | — | Sample fee amount |
| `due_date` | `TEXT` | — | — | Yes | — | Due date |
| `status` | `TEXT` | — | — | Yes | — | `CHECK`: `paid` or `pending` |

**Relationships:** Many fee rows refer to one `students` row.
Foreign-key delete/update actions are `NO ACTION`.

### `timetable`

**Purpose:** Stores schedule entries selected by the API using department
and year.

| Column | Declared type | PK | FK | NOT NULL | UNIQUE | Notes |
|---|---|:---:|---|:---:|:---:|---|
| `id` | `INTEGER` | Yes | — | Not explicitly declared; rowid alias | Yes, as PK | Timetable row ID |
| `department` | `TEXT` | — | — | Yes | — | Matching department |
| `year` | `INTEGER` | — | — | Yes | — | Matching academic year |
| `day_of_week` | `TEXT` | — | — | Yes | — | Scheduled day |
| `start_time` | `TEXT` | — | — | Yes | — | Class start time |
| `end_time` | `TEXT` | — | — | Yes | — | Class end time |
| `course_code` | `TEXT` | — | — | Yes | — | Course identifier |
| `course_name` | `TEXT` | — | — | Yes | — | Course display name |
| `room` | `TEXT` | — | — | Yes | — | Room label |

**Relationships:** No declared foreign keys. The C++ API associates
timetable rows to students by `department` and `year`; this is an application
lookup, not a relational constraint.

### `announcements`

**Purpose:** Stores published campus notices.

| Column | Declared type | PK | FK | NOT NULL | UNIQUE | Notes |
|---|---|:---:|---|:---:|:---:|---|
| `id` | `INTEGER` | Yes | — | Not explicitly declared; rowid alias | Yes, as PK | Announcement row ID |
| `title` | `TEXT` | — | — | Yes | — | Notice title |
| `message` | `TEXT` | — | — | Yes | — | Notice body |
| `published_at` | `TEXT` | — | — | Yes | — | Publication timestamp text |

**Relationships:** No declared foreign keys.

### `faqs`

**Purpose:** Stores FAQ question/answer text and pipe-delimited keywords used
by the local rule-based chatbot matcher.

| Column | Declared type | PK | FK | NOT NULL | UNIQUE | Notes |
|---|---|:---:|---|:---:|:---:|---|
| `id` | `INTEGER` | Yes | — | Not explicitly declared; rowid alias | Yes, as PK | FAQ row ID |
| `question` | `TEXT` | — | — | Yes | — | Stored question |
| `answer` | `TEXT` | — | — | Yes | — | Stored response |
| `keywords` | `TEXT` | — | — | Yes | — | Matching keywords |

**Relationships:** No declared foreign keys.

### `users`

**Purpose:** Stores login identities, roles, Argon2id-encoded password hashes,
and the optional student identity attached to a Student account.

| Column | Declared type | PK | FK | NOT NULL | UNIQUE | Notes |
|---|---|:---:|---|:---:|:---:|---|
| `id` | `INTEGER` | Yes | — | Not explicitly declared; rowid alias | Yes, as PK | User row ID |
| `username` | `TEXT` | — | — | Yes | Yes, case-insensitive | `UNIQUE COLLATE NOCASE` |
| `password_hash` | `TEXT` | — | — | Yes | — | Encoded password hash; not plaintext |
| `role` | `TEXT` | — | — | Yes | — | `CHECK`: `student` or `admin` |
| `student_id` | `INTEGER` | — | `students(id)` | No | Yes, nullable | Role `CHECK`: required for Student, NULL for Admin |

**Relationships:** A Student row may be associated with zero or one user
account; the association is unique by `student_id`. An Admin account has a
NULL student ID. A user may have multiple `sessions` rows.
`student_id` foreign-key delete/update actions are `NO ACTION`.

### `sessions`

**Purpose:** Stores server-side sessions using a hash of the issued random
token and Unix-epoch integer timestamps.

| Column | Declared type | PK | FK | NOT NULL | UNIQUE | Notes |
|---|---|:---:|---|:---:|:---:|---|
| `token_hash` | `TEXT` | Yes | — | Not explicitly declared | Yes, as PK | SHA-256 hash of token; primary key |
| `user_id` | `INTEGER` | — | `users(id)` | Yes | — | Account owning the session |
| `created_at` | `INTEGER` | — | — | Yes | — | Creation time in Unix seconds |
| `expires_at` | `INTEGER` | — | — | Yes | — | Expiry time in Unix seconds |

**Relationships:** Many sessions may refer to one `users` row. Deleting a
user cascades to its sessions (`ON DELETE CASCADE`); update action is
`NO ACTION`. The named index `idx_sessions_expires_at` supports expiry-based
session cleanup.

## Relationships summary

| Parent | Child | Relationship | Enforced by |
|---|---|---|---|
| `students` | `attendance` | One student to zero or many attendance rows | `attendance.student_id` FK |
| `students` | `exam_results` | One student to zero or many exam-result rows | `exam_results.student_id` FK |
| `students` | `fees` | One student to zero or many fee rows | `fees.student_id` FK |
| `students` | `users` | One student to zero or one linked account | Nullable UNIQUE `users.student_id` FK |
| `users` | `sessions` | One user to zero or many sessions | `sessions.user_id` FK, cascade on user delete |
| `students` | `timetable` | API lookup by department and year | No FK; not enforced as a relationship |

## Sample SQL queries

The following queries use only columns and tables in the inspected database.
`?` denotes a value that the application should bind as a prepared-statement
parameter. Do not concatenate user input into SQL text.

### SELECT

```sql
SELECT id, student_number, full_name, email, department, year, phone
FROM students
WHERE id = ?;
```

### INSERT

```sql
INSERT INTO attendance
    (student_id, course_code, course_name, class_date, status)
VALUES
    (?, ?, ?, ?, ?);
```

The status must be one of `present`, `absent`, or `late`, and `student_id`
must refer to an existing student.

### UPDATE

```sql
UPDATE fees
SET status = ?
WHERE id = ? AND student_id = ?;
```

The status must be `paid` or `pending`. For application use, bind all three
values and authorize the caller for the target student before executing the
update.

### JOIN

```sql
SELECT
    s.student_number,
    s.full_name,
    a.course_code,
    a.course_name,
    a.class_date,
    a.status
FROM students AS s
JOIN attendance AS a
    ON a.student_id = s.id
WHERE s.id = ?
ORDER BY a.class_date, a.id;
```

This JOIN uses the declared `attendance.student_id` foreign key.

## How React reaches SQLite through C++

React does **not** open SQLite or connect to its file directly.

1. `frontend/src/edumindApi.js` sends HTTP requests to the configured API base
   URL (by default `http://127.0.0.1:8080/api`). It sends JSON bodies where
   needed and sets `credentials: "include"` so the browser sends the session
   cookie.
2. The C++14 server in `backend/main.cpp`, using cpp-httplib, receives each
   request. It validates inputs and, for protected routes, verifies the
   session and checks Student/Admin authorization before accessing student
   data.
3. Database helpers open SQLite connections, prepare statements with
   `sqlite3_prepare_v2`, bind values with SQLite bind functions, and read
   results into JSON. This keeps user-provided values separate from SQL text.
4. Route handlers execute queries against the appropriate tables and send
   JSON responses back over HTTP. React renders the response in the dashboard.
5. Authentication uses `users` and `sessions`; student routes use
   `students`, `attendance`, `exam_results`, `fees`, and `timetable`;
   announcements use `announcements`; and the FAQ chatbot reads `faqs`.

### Current read/write scope

The current dashboard data routes for student information, attendance,
results, fees, timetable, announcements, and FAQs are reads. The FAQ chatbot
reads FAQ rows and matches a question in C++. Startup seeding uses
`INSERT OR IGNORE`; authentication inserts user/session rows and logout
deletes a session. The attendance INSERT and fee UPDATE examples above are
schema-valid examples for database maintenance or future authorized features;
they are **not** currently exposed as React/API write operations.

## Inspection snapshot

These are row counts at the time the local database was inspected, not
constraints or guaranteed counts:

| Table | Rows at inspection |
|---|---:|
| `announcements` | 2 |
| `attendance` | 20 |
| `exam_results` | 8 |
| `faqs` | 72 |
| `fees` | 13 |
| `sessions` | 0 |
| `students` | 7 |
| `timetable` | 3 |
| `users` | 8 |
