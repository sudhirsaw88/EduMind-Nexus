# EduMind Nexus — Viva Questions and Answers

## AI Chatbot for Student Information and Queries · Project Idea 106

**Viva preparation guide**

This guide is based on the implemented source code and project documents. The
FAQ chatbot is rule-based; the application does not use a hosted AI model or
connect to a real college ERP. Student data and demo accounts are local sample
data.

Each answer has two parts:

- **A. Simple explanation:** A reminder to help understand the concept.
- **B. Professional answer:** A short answer suitable for speaking to the
  examiner.

---

## Part I — Core Viva Questions

### 1. Project introduction and objectives

#### 1. What is EduMind Nexus?

- **A. Simple explanation:** It is a web dashboard that displays sample
  student information and answers common questions from a saved FAQ list.
- **B. Professional answer:** EduMind Nexus is a student information and
  query application with a React/Vite frontend, a C++ REST API, an SQLite
  database, and a rule-based FAQ chatbot.

#### 2. What is Project Idea 106 about?

- **A. Simple explanation:** The idea is to make student information and
  common answers easier to access in one application.
- **B. Professional answer:** Project Idea 106 is implemented here as a
  student information dashboard with role-based access and a local FAQ
  question-matching feature.

#### 3. What problem does the project address?

- **A. Simple explanation:** Students often need to look in different places
  for attendance, marks, fees, schedules, and notices.
- **B. Professional answer:** The project demonstrates a unified interface
  for viewing sample academic information and finding answers to routine
  questions, while restricting access to private student records.

#### 4. What are the main objectives?

- **A. Simple explanation:** Show student data, answer FAQs, and keep each
  student's records private.
- **B. Professional answer:** The objectives are to provide a student
  dashboard, connect it to a C++ API and SQLite, support Student and Admin
  roles, and enforce secure server-side authentication and authorization.

#### 5. Who are the users of the system?

- **A. Simple explanation:** There are two roles: a student and an
  administrator.
- **B. Professional answer:** The system supports Student accounts linked
  to a student record and an Admin account that can view all sample student
  records.

#### 6. What is the scope of the implemented project?

- **A. Simple explanation:** It is a local demo with fictional records, not
  a live school system.
- **B. Professional answer:** The current scope includes a local dashboard,
  sample academic data, authentication, authorization, announcements, and
  rule-based FAQ matching. It is not integrated with a production ERP.

### 2. Problem statement

#### 7. Why is a unified student dashboard useful?

- **A. Simple explanation:** It puts several kinds of information in one
  place instead of requiring separate searches.
- **B. Professional answer:** A unified dashboard reduces navigation between
  information sources and presents selected student information through one
  consistent interface.

#### 8. Why does student data need access control?

- **A. Simple explanation:** A student should not be able to see another
  student's private marks or fee records.
- **B. Professional answer:** Student data is user-specific, so the backend
  validates the authenticated role and requested student ID before returning
  private records.

#### 9. What issue does the chatbot address?

- **A. Simple explanation:** It helps users find a saved answer to common
  questions without browsing every page.
- **B. Professional answer:** The FAQ matcher provides a conversational entry
  point for common academic and campus queries by matching user text to
  stored FAQ content.

### 3. C++ backend

#### 10. What is the backend's role?

- **A. Simple explanation:** It receives frontend requests, checks access,
  reads the database, and sends results back.
- **B. Professional answer:** The C++ backend implements the REST endpoints,
  validates requests, authenticates sessions, applies authorization, queries
  SQLite, and returns JSON responses.

#### 11. Which C++ standard and HTTP library are used?

- **A. Simple explanation:** The project uses C++14 and cpp-httplib to run
  its HTTP server.
- **B. Professional answer:** The backend is compiled as C++14 and uses
  cpp-httplib for the HTTP server and route handlers.

#### 12. What is the use of nlohmann/json?

- **A. Simple explanation:** It helps the backend read JSON requests and
  create JSON responses.
- **B. Professional answer:** nlohmann/json is used to parse incoming JSON
  bodies and serialize API data and error responses.

#### 13. How does the backend connect to SQLite?

- **A. Simple explanation:** The C++ code opens the database and sends SQL
  commands through SQLite's C API.
- **B. Professional answer:** The backend uses the SQLite C API, opens
  database connections, prepares statements, binds values, and converts query
  rows into JSON.

#### 14. How does the backend handle failures?

- **A. Simple explanation:** It returns an HTTP error rather than showing
  database or server errors as successful data.
- **B. Professional answer:** Route handlers map expected invalid inputs and
  authentication failures to client status codes, while unexpected database
  or server failures are logged and returned as HTTP 500.

### 4. React frontend

#### 15. What is the frontend built with?

- **A. Simple explanation:** It uses React to build the interface and Vite
  to run and bundle it.
- **B. Professional answer:** The browser application uses React with Vite
  as its development server and production build tool.

#### 16. What does the login page do?

- **A. Simple explanation:** It collects the username and password and sends
  them to the backend for verification.
- **B. Professional answer:** The login form validates required fields in
  the browser and submits credentials as JSON to the C++ login endpoint.

#### 17. How does React get data from the backend?

- **A. Simple explanation:** It sends HTTP requests using `fetch` and then
  renders returned JSON.
- **B. Professional answer:** API helper functions in
  `frontend/src/edumindApi.js` send credentialed HTTP requests and expose
  parsed JSON data to the React dashboard.

#### 18. How does the frontend remember a login after page refresh?

- **A. Simple explanation:** It asks the backend whether the browser's
  session cookie is still valid.
- **B. Professional answer:** On startup, the app calls `GET /api/auth/me`;
  the browser automatically includes the HttpOnly cookie and the API returns
  the authenticated user if the session is valid.

#### 19. What changes in the dashboard for Admin?

- **A. Simple explanation:** Admin sees a student selector; a student does
  not.
- **B. Professional answer:** The React UI displays the student selector
  only for Admin users. This is a user-interface feature; authorization is
  still enforced by the backend.

#### 20. Does hiding a control provide security?

- **A. Simple explanation:** No. Someone could still call the API directly.
- **B. Professional answer:** No. The frontend improves usability, but
  security depends on server-side session and role checks for every private
  request.

### 5. SQLite database

#### 21. Why is SQLite used?

- **A. Simple explanation:** It is lightweight and stores data in a local
  file, which is convenient for a small demo.
- **B. Professional answer:** SQLite provides a compact relational database
  for this local academic project without requiring a separate database
  server process.

#### 22. How many application tables are present?

- **A. Simple explanation:** There are nine tables, including the
  authentication tables.
- **B. Professional answer:** The inspected database has nine application
  tables: students, attendance, exam_results, fees, timetable, announcements,
  faqs, users, and sessions.

#### 23. Which table stores student profiles?

- **A. Simple explanation:** The `students` table stores a student's number,
  name, contact details, department, and year.
- **B. Professional answer:** The `students` table is the parent student
  entity and stores the profile fields used by the dashboard and timetable
  lookup.

#### 24. How are attendance rows linked to a student?

- **A. Simple explanation:** Each attendance row contains the student's ID.
- **B. Professional answer:** `attendance.student_id` is a foreign key to
  `students.id`, creating a one-to-many relationship from a student to
  attendance records.

#### 25. What tables store results and fees?

- **A. Simple explanation:** Results go into `exam_results`, and sample fee
  items go into `fees`.
- **B. Professional answer:** `exam_results` stores assessments and scores;
  `fees` stores fee descriptions, amounts, due dates, and paid/pending
  status. These are sample records, not payment processing.

#### 26. How is the timetable related to a student?

- **A. Simple explanation:** The API matches a student's department and
  year to timetable rows.
- **B. Professional answer:** `timetable` has no declared student foreign
  key. The C++ API selects timetable records using the student's department
  and year.

#### 27. What do the `users` and `sessions` tables store?

- **A. Simple explanation:** `users` stores account details and password
  hashes; `sessions` stores hashed login tokens and expiry times.
- **B. Professional answer:** `users` stores username, role, Argon2id hash,
  and optional student association. `sessions` stores the token hash, user
  ID, creation time, and expiration time.

#### 28. What is a foreign key?

- **A. Simple explanation:** It is a column that points to a row in another
  table.
- **B. Professional answer:** A foreign key enforces a relationship between
  tables. For example, `fees.student_id` references `students.id`.

### 6. REST API

#### 29. What is a REST API?

- **A. Simple explanation:** It is a way for programs to exchange resources
  over HTTP using routes and methods.
- **B. Professional answer:** A REST API exposes resources through HTTP
  endpoints, uses standard methods, and in this project exchanges JSON
  between React and the C++ backend.

#### 30. Give an example of a student data endpoint.

- **A. Simple explanation:** `/api/students/1/attendance` asks for
  attendance for student ID 1.
- **B. Professional answer:** `GET /api/students/{id}/attendance` returns
  the selected student's attendance records and summary after authentication
  and authorization.

#### 31. What does the API return to React?

- **A. Simple explanation:** It returns JSON containing data or an error.
- **B. Professional answer:** The API returns JSON responses for successful
  data operations and structured error responses with appropriate HTTP
  status codes.

#### 32. Is there a separate Admin API?

- **A. Simple explanation:** No. The same student routes check whether the
  signed-in user is a student or an Admin.
- **B. Professional answer:** There is no separate `/api/admin` namespace.
  Admin access is granted by role checks on the existing student routes.

### 7. HTTP methods and status codes

#### 33. What is the difference between GET and POST?

- **A. Simple explanation:** GET normally retrieves data; POST sends data to
  the server for an operation.
- **B. Professional answer:** GET is used for read endpoints such as student
  records. POST is used for operations such as login, logout, and submitting
  a chatbot question.

#### 34. What does HTTP 200 mean?

- **A. Simple explanation:** The request succeeded.
- **B. Professional answer:** HTTP 200 indicates that the server processed
  the request successfully and returned the requested response.

#### 35. What does HTTP 204 mean in this project?

- **A. Simple explanation:** Logout succeeded and there is no response body.
- **B. Professional answer:** The logout endpoint returns HTTP 204 after
  deleting the session and clearing the session cookie.

#### 36. When does the API return HTTP 400?

- **A. Simple explanation:** The request is missing required data or contains
  invalid input.
- **B. Professional answer:** HTTP 400 is used for invalid request bodies,
  missing login fields, empty FAQ questions, and invalid student IDs.

#### 37. What is the difference between 401 and 403?

- **A. Simple explanation:** 401 means the user is not logged in; 403 means
  the user is logged in but not allowed to perform that action.
- **B. Professional answer:** HTTP 401 represents missing or invalid
  authentication; HTTP 403 represents an authenticated request that is
  forbidden, such as a student accessing another student's record.

#### 38. What do HTTP 404 and 429 mean here?

- **A. Simple explanation:** 404 means a route or record was not found. 429
  means too many login attempts.
- **B. Professional answer:** The API uses 404 for missing routes or
  student records and 429 when the login rate limit is exceeded.

### 8. Rule-based chatbot

#### 39. Is this a generative AI chatbot?

- **A. Simple explanation:** No. It finds a saved FAQ answer using text
  matching.
- **B. Professional answer:** The implemented chatbot is rule-based. It
  normalizes a question, scores it against stored FAQ questions and
  keywords, and returns the best matching answer; it does not call a hosted
  AI model.

#### 40. Where are chatbot answers stored?

- **A. Simple explanation:** The FAQ table stores questions, answers, and
  keywords.
- **B. Professional answer:** FAQ content is stored in the SQLite `faqs`
  table and read by the C++ `/api/chat` handler.

#### 41. What happens when the chatbot cannot match a question?

- **A. Simple explanation:** It returns a fallback message suggesting common
  topics.
- **B. Professional answer:** If no FAQ question or keyword receives a
  positive match score, the API returns a fallback answer that suggests
  supported topics.

#### 42. What are the benefits of the rule-based approach?

- **A. Simple explanation:** It is predictable, local, and does not need an
  AI service or internet connection.
- **B. Professional answer:** The approach is lightweight, deterministic,
  and suitable for a local demonstration with a fixed FAQ knowledge base.

### 9. FAQ matching

#### 43. How does FAQ matching work?

- **A. Simple explanation:** The backend compares the user's question with
  saved FAQ questions and keywords and chooses the strongest match.
- **B. Professional answer:** The chatbot canonicalizes question text,
  scores it against each saved question and pipe-separated keyword, and
  returns the answer associated with the highest positive score.

#### 44. Why normalize text?

- **A. Simple explanation:** Normalizing helps treat differences in letter
  case, spacing, or punctuation more consistently.
- **B. Professional answer:** Text normalization reduces superficial
  differences before scoring, improving matching for naturally phrased
  questions.

#### 45. Does the chatbot understand every possible question?

- **A. Simple explanation:** No. It can only answer questions that match the
  stored FAQ content.
- **B. Professional answer:** No. It is limited to its local FAQ dataset and
  matching rules; unmatched questions receive a fallback response.

### 10. Authentication and authorization

#### 46. What is authentication?

- **A. Simple explanation:** Authentication checks who the user is.
- **B. Professional answer:** Authentication verifies the supplied
  credentials and establishes a server-side session for the account.

#### 47. What is authorization?

- **A. Simple explanation:** Authorization checks what an authenticated user
  is allowed to see or do.
- **B. Professional answer:** Authorization applies the account's role and
  student association to decide whether the requested record is accessible.

#### 48. What happens during login?

- **A. Simple explanation:** The API finds the username, verifies the
  password hash, and creates a session if the password is correct.
- **B. Professional answer:** The login handler validates JSON fields,
  looks up the account with a bound SQL parameter, verifies its Argon2id
  hash, creates a random token, stores its hash with an expiry, and issues
  the cookie.

#### 49. What happens during logout?

- **A. Simple explanation:** The server deletes the active session and the
  browser cookie is cleared.
- **B. Professional answer:** The logout route validates the authenticated
  session, deletes its token-hash row from SQLite, expires the cookie, and
  returns HTTP 204.

#### 50. How are private APIs protected?

- **A. Simple explanation:** Each private request must include a valid
  session, and student routes also check the student ID.
- **B. Professional answer:** Private route handlers verify the session
  server-side before reading data, then apply role-specific authorization
  where a student ID is requested.

### 11. Argon2id password hashing

#### 51. Why are passwords hashed?

- **A. Simple explanation:** A hash lets the system check a password without
  keeping the original password in the database.
- **B. Professional answer:** Password hashing reduces the impact of a
  database leak because the database stores an encoded one-way Argon2id hash
  rather than a plaintext password.

#### 52. What is Argon2id?

- **A. Simple explanation:** It is a password-hashing algorithm designed to
  make large-scale password guessing more expensive.
- **B. Professional answer:** Argon2id is a memory-hard password hashing
  function. This project uses its encoded output for account provisioning
  and verifies submitted passwords with the Argon2 library.

#### 53. What does a salt do?

- **A. Simple explanation:** A random salt makes identical passwords produce
  different encoded hashes.
- **B. Professional answer:** A unique random salt prevents precomputed
  hashes from directly identifying repeated passwords. The salt and
  parameters are included in the Argon2id encoded hash.

### 12. HttpOnly cookies and sessions

#### 54. What is an HttpOnly cookie?

- **A. Simple explanation:** Browser JavaScript cannot directly read it, but
  the browser can send it with requests.
- **B. Professional answer:** The HttpOnly flag prevents ordinary
  client-side scripts from reading the session cookie, while allowing the
  browser to attach it to matching HTTP requests.

#### 55. What does SameSite=Strict do?

- **A. Simple explanation:** It restricts when the browser sends the cookie
  with cross-site requests.
- **B. Professional answer:** SameSite=Strict provides a browser-level
  cross-site request restriction by withholding the cookie in cross-site
  request contexts.

#### 56. Where is the session token stored?

- **A. Simple explanation:** The browser holds the token in an HttpOnly
  cookie, while SQLite stores only its hash.
- **B. Professional answer:** The raw random token is issued in the cookie;
  the database stores a SHA-256 hash used for session lookup.

#### 57. How long does a session last?

- **A. Simple explanation:** It expires after eight hours.
- **B. Professional answer:** The application sets an eight-hour session
  lifetime. Each protected request checks the expiry timestamp in SQLite.

### 13. Student/Admin permissions

#### 58. What can a Student access?

- **A. Simple explanation:** A student can view their own profile,
  attendance, results, fees, and timetable.
- **B. Professional answer:** A Student account is linked to one
  `student_id`; the backend permits requests for that ID and denies
  cross-student requests with HTTP 403.

#### 59. What can an Admin access?

- **A. Simple explanation:** Admin can use the dashboard selector to view
  each of the sample student records.
- **B. Professional answer:** The Admin role is allowed to access all
  existing sample student IDs through the existing student data routes.

#### 60. What test confirms student isolation?

- **A. Simple explanation:** Sign in as one student, request their own
  record, then request a different ID.
- **B. Professional answer:** In the executed isolated-database test, the
  student's own attendance request returned HTTP 200 and a cross-student
  record request returned HTTP 403.

---

## Part II — Difficult Technical Viva Questions

### 61. Why store a hash of the session token instead of the raw token?

- **A. Simple explanation:** If someone reads the sessions table, the stored
  hash cannot be copied directly into a browser as the active token.
- **B. Professional answer:** The server stores SHA-256(token) and hashes
  the cookie value when validating it. This prevents a database-only
  disclosure from directly exposing reusable raw session tokens.

### 62. How is the session token generated?

- **A. Simple explanation:** The backend gets 32 random bytes from the
  Windows cryptographic random generator.
- **B. Professional answer:** The server uses Windows CNG
  `BCryptGenRandom` with the system-preferred RNG to generate a 256-bit
  token, then hex-encodes it for the cookie.

### 63. What would happen if the session row expires but the browser still has the cookie?

- **A. Simple explanation:** The cookie alone is not enough; the server
  checks the database expiry and rejects it.
- **B. Professional answer:** Session validity is determined server-side by
  the token-hash lookup and `expires_at > now` condition. An expired session
  returns HTTP 401 even if a stale cookie is sent.

### 64. Why is password hashing different from encryption?

- **A. Simple explanation:** Encryption is designed to be reversed with a
  key; password hashing is designed to be one-way.
- **B. Professional answer:** Password verification compares an entered
  password against a password-hashing result. It does not decrypt a stored
  password, unlike reversible encryption.

### 65. Why is Argon2id considered suitable for passwords?

- **A. Simple explanation:** It uses memory and computation, making many
  guesses more costly.
- **B. Professional answer:** Argon2id is memory-hard and tunable. The
  project configures time cost 3, memory cost 65,536 KiB, parallelism 1,
  random 16-byte salt, and 32-byte output.

### 66. How does the backend prevent SQL injection?

- **A. Simple explanation:** It keeps user values separate from the SQL
  command and binds them as parameters.
- **B. Professional answer:** The C++ database helpers prepare statements
  with `sqlite3_prepare_v2` and bind values through SQLite's bind APIs,
  rather than concatenating user input into SQL text.

### 67. Why does authentication return 401 while cross-student access returns 403?

- **A. Simple explanation:** The first request has no valid identity; the
  second has a valid identity but the wrong permission.
- **B. Professional answer:** 401 indicates that authentication is absent or
  invalid. 403 indicates that authentication succeeded but the authenticated
  Student role does not authorize the requested student ID.

### 68. Can a student bypass the React selector restriction by editing the URL or calling fetch manually?

- **A. Simple explanation:** They may send a request, but the backend checks
  the requested ID and denies access.
- **B. Professional answer:** Client-side restrictions are not trusted as
  security boundaries. The backend compares each requested student ID to
  the authenticated user's linked ID and returns 403 on a mismatch.

### 69. What does the login rate limiter do?

- **A. Simple explanation:** It limits one client address to ten login
  attempts per minute.
- **B. Professional answer:** The C++ backend tracks a per-remote-address
  attempt window and returns HTTP 429 after ten login attempts within the
  configured one-minute window.

### 70. Why bind an exact CORS origin and credentials?

- **A. Simple explanation:** The browser should allow the trusted frontend
  origin to make credentialed requests, not arbitrary websites.
- **B. Professional answer:** The server returns a configured
  `Access-Control-Allow-Origin` value and enables credentials for cookie
  requests. Login and logout also reject a mismatched Origin header.

### 71. Does CORS replace authentication or CSRF defenses?

- **A. Simple explanation:** No. CORS controls browser access; it does not
  prove who the user is.
- **B. Professional answer:** CORS is a browser cross-origin policy, not an
  authentication mechanism. The API separately validates sessions,
  authorization, and Origin for login/logout operations.

### 72. Why is the API cookie not marked Secure by default?

- **A. Simple explanation:** The local development server uses HTTP. Secure
  cookies require HTTPS.
- **B. Professional answer:** The local server does not terminate TLS.
  `Secure` is added when `EDUMIND_COOKIE_SECURE=1`, intended for deployment
  behind a TLS-terminating reverse proxy. The current local setup must not be
  exposed publicly.

### 73. How does a C++ query become a JSON response?

- **A. Simple explanation:** SQLite returns rows; the backend converts their
  column values to JSON and sends them over HTTP.
- **B. Professional answer:** `QueryRows` steps through a prepared SQLite
  statement, maps integer, floating-point, text, and null columns into JSON,
  and the route serializes that object as the HTTP response.

### 74. What happens if a Student requests a valid but nonexistent student ID?

- **A. Simple explanation:** After the access check, the API reports that
  there is no such student.
- **B. Professional answer:** The route validates the ID and role, checks
  the student row, and returns HTTP 404 when that authorized record does not
  exist. A student asking for another ID is rejected with 403 first.

### 75. Why does the timetable table have no student foreign key?

- **A. Simple explanation:** The current data model shares timetable rows by
  department and academic year.
- **B. Professional answer:** Timetable selection is an application-level
  lookup using `department` and `year`. The inspected schema does not declare
  a student foreign key on `timetable`.

---

## Part III — Why These Technologies Were Selected

### 76. Why was C++ selected for the backend?

- **A. Simple explanation:** C++ was part of the project technology choice
  and allows direct use of native SQLite and Windows cryptographic APIs.
- **B. Professional answer:** C++ provides a compiled backend and integrates
  with the project's SQLite amalgamation, cpp-httplib, Argon2 library, and
  Windows CNG APIs.

### 77. Why use React?

- **A. Simple explanation:** React lets the dashboard be built from reusable
  interface components.
- **B. Professional answer:** React supports a component-based frontend and
  state-driven rendering for authentication status, dashboard data, and
  chatbot messages.

### 78. Why use Vite?

- **A. Simple explanation:** Vite provides a fast local development server
  and creates the frontend production bundle.
- **B. Professional answer:** Vite is used as the frontend development and
  build tool; the project uses its dev server and `vite build` workflow.

### 79. Why use SQLite instead of a separate database server?

- **A. Simple explanation:** The project is a local demonstration, so a
  database file is simpler to install and run.
- **B. Professional answer:** SQLite reduces infrastructure requirements
  for this single-host sample application while providing relational tables
  and foreign-key support.

### 80. Why use a REST API between React and SQLite?

- **A. Simple explanation:** The browser cannot safely connect directly to
  the database file, so the backend controls access.
- **B. Professional answer:** The REST API separates presentation from data
  storage and provides one place to validate requests, enforce
  authorization, query SQLite, and return JSON.

### 81. Why use cpp-httplib?

- **A. Simple explanation:** It provides HTTP server and route functionality
  used by this C++ project.
- **B. Professional answer:** cpp-httplib offers a header-only HTTP server
  interface that is used for the API routes in the C++ backend.

### 82. Why use nlohmann/json?

- **A. Simple explanation:** JSON is the format exchanged by the frontend
  and backend, and the library makes it easier to parse and create.
- **B. Professional answer:** nlohmann/json supplies convenient JSON
  serialization and parsing in the C++ REST API without custom JSON
  handling.

### 83. Why choose Argon2id rather than storing passwords directly?

- **A. Simple explanation:** Password hashes protect the original password
  from being stored in readable form.
- **B. Professional answer:** Argon2id is a password-hashing function with
  tunable memory and time costs. The implementation stores its encoded hash
  and verifies login attempts against that hash.

### 84. Why use an HttpOnly cookie instead of localStorage for the session?

- **A. Simple explanation:** JavaScript cannot directly read an HttpOnly
  cookie, and the browser sends it with requests.
- **B. Professional answer:** The session token is delivered in an HttpOnly,
  SameSite=Strict cookie, avoiding application storage of the raw token in
  localStorage or sessionStorage.

### 85. Why use a rule-based chatbot rather than a hosted AI model?

- **A. Simple explanation:** It works with local FAQs, is predictable, and
  does not need an external AI service.
- **B. Professional answer:** A rule-based matcher fits the current
  project scope, uses the existing SQLite FAQ content, and avoids external
  model hosting, network dependency, and generated answers that are not
  verified against the sample knowledge base.

---

## Part IV — Limitations and Future Improvements

### 86. What is one major limitation of the current data?

- **A. Simple explanation:** The database contains fictional sample records
  instead of live college data.
- **B. Professional answer:** The current database is a local demonstration
  dataset; it is not connected to an institutional student-information
  system.

### 87. What is one limitation of the chatbot?

- **A. Simple explanation:** It can only return answers that are represented
  in its FAQ entries and matching keywords.
- **B. Professional answer:** The FAQ matcher has a fixed knowledge base
  and rule-based matching, so it may not answer questions outside the
  stored content.

### 88. What must change before a public production deployment?

- **A. Simple explanation:** The current server is local and has no built-in
  HTTPS, so deployment needs secure hosting and real account management.
- **B. Professional answer:** Production use would require TLS, secure
  account provisioning, operational monitoring and backups, and a security
  review of the deployment. Demo mode and demo credentials must not be used.

### 89. What future improvement could be made to the chatbot?

- **A. Simple explanation:** The FAQ database could be expanded, and
  matching could be evaluated against more real user questions.
- **B. Professional answer:** A future version could provide an authorized
  FAQ management workflow and evaluate enhanced retrieval methods. Any
  generative AI integration would be a new feature, not part of this
  implementation.

### 90. How could the system be connected to a real college ERP?

- **A. Simple explanation:** It would need an approved integration with the
  college's real data source and its privacy and security rules.
- **B. Professional answer:** ERP integration would require documented
  interfaces, institutional authorization, identity mapping, data
  validation, privacy controls, and security testing. No such integration is
  currently implemented.

---

## Quick Facts to Remember

| Topic | Project fact |
|---|---|
| Project name | EduMind Nexus — AI Chatbot for Student Information and Queries |
| Project idea | 106 |
| Frontend | React with Vite |
| Backend | C++14 REST API using cpp-httplib |
| Database | SQLite; 9 application tables |
| JSON library | nlohmann/json |
| FAQ assistant | Local rule-based FAQ matcher; no hosted AI model |
| Password storage | Argon2id encoded hashes; no plaintext password storage |
| Session cookie | HttpOnly, SameSite=Strict, eight-hour lifetime |
| Session database record | SHA-256 token hash, user ID, creation and expiry timestamps |
| Roles | Student (own records) and Admin (all sample student records) |
| Unauthenticated response | HTTP 401 |
| Cross-student Student access | HTTP 403 |
| Login rate limit | 10 attempts per minute per client address |
| Sample students | IDs 1 through 7 in the inspected database |
| Fee feature | Displays sample fee data; does not process payments |
| Network scope | Local server binds to `127.0.0.1`; TLS is not built into the API |

## Short Presentation Tips

1. Start with the problem and explain what the dashboard displays.
2. Describe the request path: React → C++ REST API → SQLite → JSON response.
3. Explain that authentication verifies identity, while authorization checks
   the requested student record.
4. Be precise: say “rule-based FAQ chatbot,” not “hosted AI chatbot.”
5. If asked about payment, ERP, or production hosting, explain that these are
   outside the current implementation.
6. Refer to the test results in
   [docs/project-report.md](./project-report.md); do not claim tests that you
   did not run.
