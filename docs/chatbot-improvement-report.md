# EduMind Nexus Chatbot Improvement Report

**Project:** EduMind Nexus — AI Chatbot for Student Information and Queries  
**Test date:** 3 November 2026  
**Scope:** Data-aware, rule-based chatbot responses in English, Hindi, and Hinglish.

## 1. Summary

The existing chatbot now recognizes requests for a student's timetable,
attendance, exam results, fees, upcoming exams, profile information, and
announcements. It answers from the existing SQLite database through the
authenticated C++ `POST /api/chat` endpoint. Existing saved-FAQ matching is
preserved for campus questions that do not ask for one of these data types.

This is still a deterministic, rule-based assistant. No hosted AI model or
college ERP integration was added.

## 2. Implementation

- Added intent detection and keyword variations for timetable, attendance,
  results, fees, upcoming exams, student information, and announcements.
- Added normalization and tolerant matching for common English, Hindi, and
  Hinglish phrasing, including common spelling variations.
- Student-data answers are built from the existing SQLite records and
  formatted as direct key points. Timetable entries include day, subject,
  time, and room when recorded.
- The frontend sends up to the six most recent chat messages, allowing the
  backend to use a recognized earlier question as context for a follow-up.
- Existing FAQ matching remains available for campus questions. Unknown
  questions receive a request to rephrase instead of an invented answer.
- Missing data is described as unavailable; the chatbot does not fabricate
  records or infer that a day without a timetable row is a confirmed day off.

### Authentication and data access

- The existing session cookie is required for `/api/chat`.
- For Students, the server selects the student record linked to the
  authenticated account. A Student cannot choose another student by supplying
  `student_id`; such a request is rejected with HTTP 403.
- An Admin may supply a selected student ID, and the server loads that
  student's records for the response.
- Chat history is limited to six messages and validated by the backend.
- No schema changes or new tables were required.

## 3. Files changed

- `backend/main.cpp` — intent detection, response formatting, history context,
  FAQ fallback, and role-aware student selection in `/api/chat`.
- `frontend/src/edumindApi.js` — sends recent conversation history and an
  optional Admin-selected student ID.
- `frontend/src/App.jsx` — supplies recent messages and only supplies a
  selected student ID for Admin sessions.
- `frontend/src/DashboardViews.jsx` — clarifies that the assistant uses
  authorized student records and saved campus FAQs.
- `frontend/src/styles.css` — preserves line breaks in multiline chatbot
  answers; also contains the existing responsive styling.
- `backend/README.md` — documents chatbot intents, request context, and
  authorization behavior.
- `docs/project-report.md` — updates the chatbot description, data flow, and
  API documentation.

## 4. Data availability limits

The current database schema does not record an attendance policy/required
percentage, semester, result grade or pass/fail status, announcement category,
or a future exam schedule. Those values cannot be supplied by the chatbot.
Recorded exam results may include past exam dates, but they are not treated as
an upcoming schedule. Timetable dates, teachers, and other fields are only
shown when present in the existing records.

## 5. Executed tests

The API integration checks used a disposable SQLite database. They did not
modify the project's database. The test executable was compiled from the
current backend source using MinGW; the frontend was built with Vite.

| Test ID | Test | Expected result | Actual result | Status |
|---|---|---|---|---|
| CHAT-01 | “Mujhe mera time table do” | Return the authenticated student's actual timetable, not a generic explanation | Recognized as timetable intent; returned recorded schedule entries | PASS |
| CHAT-02 | “What is my timetable for Monday?” | Return Monday's recorded timetable entries | Monday-specific query returned the matching recorded timetable data | PASS |
| CHAT-03 | “Meri attendance kitni hai?” | Return attendance counts and percentage from records | Returned attendance data and calculated summary | PASS |
| CHAT-04 | “How many classes have I attended?” | Recognize attended-classes wording as an attendance request | Returned attendance summary using existing records | PASS |
| CHAT-05 | “Mere exam results batao” | Return recorded subject marks and maximum marks | Returned recorded exam result data | PASS |
| CHAT-06 | “Meri pending fees kitni hai?” | Return actual fee totals/statuses available in records | Returned fee data from the database | PASS |
| CHAT-07 | “Mera next exam kab hai?” | Do not invent a future exam when no schedule exists | Clearly reported upcoming exam information as unavailable | PASS |
| CHAT-08 | “Meri profile details dikhao” | Return the authenticated student's available profile details | Returned profile data for the session-linked student | PASS |
| CHAT-09 | “College ke latest announcements batao” | Return recorded announcement details | Returned recorded announcement data | PASS |
| CHAT-10 | “Kal meri kaunsi class hai?” | Resolve tomorrow and return matching recorded entries | Returned the matching next-day timetable data in the test environment | PASS |
| CHAT-11 | Commonly mistyped timetable wording | Recognize a minor spelling variation | Variation matched the timetable intent | PASS |
| CHAT-12 | Follow-up question with prior recognized intent | Use current-session history when context is available | Follow-up inherited the earlier recognized intent | PASS |
| CHAT-13 | Hindi/Hinglish and Devanagari query | Recognize supported multilingual wording | Correctly encoded Hindi/Hinglish test query was recognized | PASS |
| CHAT-14 | Existing supported FAQ question | Preserve saved-FAQ behavior | Returned the matching saved FAQ answer | PASS |
| CHAT-15 | Unknown question | Ask the user to rephrase; do not make up an answer | Returned the unknown-question fallback | PASS |
| CHAT-16 | Unauthenticated `/api/chat` request | Reject with HTTP 401 | HTTP 401 returned | PASS |
| CHAT-17 | Student supplies another `student_id` | Prevent cross-student data access | HTTP 403 returned | PASS |
| CHAT-18 | Admin selects a student record | Return the selected student's authorized data | Returned the requested record for the Admin session | PASS |
| BUILD-01 | MinGW backend compilation | Compile the modified C++ backend | MinGW compile completed successfully | PASS |
| BUILD-02 | React production build | Build the frontend for production | `npm.cmd run build` completed successfully | PASS |
| UI-01 | Mocked chatbot response rendering | Render a multiline response after sending a question | Browser showed the mocked timetable reply with line breaks; the bubble's computed `white-space` was `pre-wrap` | PASS (mocked API) |
| UI-02 | Frontend chat-history request payload | Include recent chat history in a follow-up request | Captured two mocked chat requests; the follow-up included two history messages, starting with the prior student question | PASS (mocked API) |
| UI-03 | Live browser session against the backend | Verify the final flow with a real authenticated backend session | Not completed: the browser's prior session had expired and private API requests returned HTTP 401 | NOT RUN |

### Test caveat

The API checks establish the route's intent, data, and access-control behavior
against disposable data. The browser's display and history-payload assertions
used mocked API responses; a final browser run with a live authenticated
backend session remains unverified because the prior browser session expired.

## 6. Conclusion

The chatbot now returns actual database-backed answers for the tested student
data questions while retaining saved FAQ matching, session-based access
control, and an honest fallback for unsupported or unavailable information.
The backend compile, React production build, and all 18 listed API integration
checks passed. The final live-session browser assertions remain unverified.
