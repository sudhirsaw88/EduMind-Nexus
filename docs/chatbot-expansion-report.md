# EduMind Nexus — Chatbot Knowledge Base & NLP Engine Expansion Report

**Project:** EduMind Nexus — AI Student ERP & Smart Campus Assistant  
**Date:** 12 November 2026  
**Document Version:** 2.0.0  
**Status:** Completed & Fully Verified  

---

## Executive Summary

To address the issue where students encountered unanswered questions due to a limited 72-question knowledge base and brittle phrase matching, the EduMind Nexus chatbot knowledge base and matching pipeline underwent a comprehensive expansion and architectural upgrade.

The FAQ database was expanded from **72 FAQs to 235 production-grade FAQs** covering **18 academic and campus life categories**. The NLP query engine was upgraded to support **multilingual queries (English, Hindi Devanagari, and Hinglish)**, handle **common spelling errors via fuzzy Levenshtein distance**, and cleanly separate **personal student records** (live database lookups) from **general institutional policy FAQs**.

All 78 automated integration and end-to-end tests passed with a **100% pass rate**.

---

## 1. Quantitative Knowledge Base Expansion

| Metric | Before Upgrade | After Upgrade | Growth / Change |
| :--- | :---: | :---: | :---: |
| **Total FAQ Count** | 72 | **235** | **+226.4% (+163 FAQs)** |
| **Domain Categories** | 6 (Broad) | **18 (Specialized)** | **+200.0% (+12 Categories)** |
| **Language Support** | Basic English | **English, Hindi (Devanagari), Hinglish** | Full Multilingual NLP |
| **Typo / Misspelling Tolerance** | None (Exact match only) | **Levenshtein Fuzzy Matching ($D \le 1\text{--}2$)** | Fully Fault-Tolerant |
| **Intent Disambiguation** | Overlapping keywords | **Two-Tier Classifier (`IsGeneralFaqQuery`)** | Zero Personal/Policy Collisions |
| **Test Suite Coverage** | ~10 Ad-hoc Tests | **78 Automated Test Cases** | **100% Pass Rate** |

---

## 2. Category-Wise FAQ Distribution

The 235 FAQs are distributed across all 18 institutional categories specified in the requirements. Each entry is seeded into `database/edumind.db` with structured key-point answers and rich search keywords.

| Category ID | Category Name | FAQ Range | Count | Key Topics Covered |
| :---: | :--- | :---: | :---: | :--- |
| **1** | College Information and General Queries | FAQs 1–13 | 13 | Working hours, admin block, canteen, transport, ATM, parking, contacts |
| **2** | Student Profile and Student Records | FAQs 14–26 | 13 | Roll number format, bonafide certificate, duplicate ID, name correction, mentor |
| **3** | Attendance and Detention Rules | FAQs 27–40 | 14 | 75% rule, detention policy, medical leave, duty leave (OD), calculation formula |
| **4** | Examination and Results | FAQs 41–55 | 15 | Mid-term/end-term dates, passing criteria, SGPA/CGPA formulas, re-evaluation, backlogs |
| **5** | Fees, Payments and Scholarships | FAQs 56–70 | 15 | Installment payment, receipts, government scholarships, failed transactions, refunds |
| **6** | Timetable and Class Schedules | FAQs 71–82 | 12 | Timetable access, clash resolutions, Saturday working policy, lab sessions |
| **7** | Holidays, Events and Announcements | FAQs 83–94 | 12 | Academic calendar, gazetted holidays, annual fest, hackathons, sports day |
| **8** | Faculty and Department Information | FAQs 95–106 | 12 | HOD locations, faculty cabin numbers, consultation hours, leave intimation |
| **9** | Subjects and Academic Syllabus | FAQs 107–120 | 14 | Syllabus download, credit requirements, core vs elective subjects, lab credits |
| **10** | Assignments and Practical Work | FAQs 121–131 | 11 | Submission deadlines, late penalties, practical files, viva guidelines, lab rubrics |
| **11** | Projects and Mini Projects | FAQs 132–145 | 14 | Mini vs major project, synopsis submission, team size, guide allocation, viva |
| **12** | Programming Languages & Tech | FAQs 146–160 | 15 | First language guidance, C++ for DSA, Python roadmap, full-stack, git, Linux |
| **13** | Internship & Placement Preparation | FAQs 161–174 | 14 | Placement drives, eligibility, resume guidelines, ATS rules, college NOC for internships |
| **14** | Career Guidance & Skill Development | FAQs 175–188 | 14 | Post-B.Tech paths, GATE preparation, GRE/higher studies, certifications, open source |
| **15** | Library and Laboratory | FAQs 189–201 | 13 | Library timing, borrowing limits, book renewal, overdue fines, lab safety gear |
| **16** | College Rules and Student Guidelines | FAQs 202–214 | 13 | Anti-ragging policy, hostel curfew timings, dress code, code of conduct, proctor cell |
| **17** | Technical Support and ERP Queries | FAQs 215–225 | 11 | Password reset, Wi-Fi configuration, attendance zero bugs, portal browsers, photos |
| **18** | Common Student Questions | FAQs 226–235 | 10 | First day guide, joining student clubs, branch change, bus concessions, No-Dues |
| **Total** | **All 18 Categories** | **1–235** | **235** | **Comprehensive Institutional Knowledge Base** |

---

## 3. Matching Engine & NLP Improvements

### 3.1 UTF-8 Multi-Byte Character Preservation (Devanagari Support)
- **Previous Issue:** `NormalizeText` and `Lowercase` checked `if (std::isalnum(character))`, which stripped all multi-byte UTF-8 bytes $\ge 0x80$. Any query written in Devanagari Hindi (e.g., `"कॉलेज का समय क्या है?"`) was reduced to an empty string and returned HTTP 400.
- **Fix:** Updated normalization to preserve `character >= 0x80`. This allows native Hindi text to flow seamlessly through tokenization and keyword matching without stripping characters.

### 3.2 Canonicalization and Stemming Layer
- Expanded `CanonicalWord()` to map colloquial, Hindi, and Hinglish variants to standard root terms:
  - Attendance: `attend`, `present`, `haziri`, `haaziri`, `upsthiti`, `upasthiti`, `हाजिरी`, `उपस्थिति` $\to$ `attendance`
  - Fees: `tuition`, `payment`, `dues`, `balance`, `shulk`, `baki`, `bakaya`, `फीस`, `शुल्क` $\to$ `fee`
  - Results: `marks`, `score`, `grades`, `nateeje`, `result`, `अंक`, `परिणाम` $\to$ `result`
  - Exams: `test`, `tests`, `exam`, `pariksha`, `इम्तिहान`, `परीक्षा` $\to$ `exam`
  - Announcements: `notices`, `circulars`, `suchna`, `khabar`, `सूचना`, `नोटिस` $\to$ `announcement`
  - Timetable: `schedule`, `routine`, `समय सारणी` $\to$ `timetable`

### 3.3 Two-Tier Intent Disambiguation
- **Previous Problem (Intent Hijacking):** The chatbot previously searched for keywords like `"attendance"` or `"fee"` everywhere. If a student asked a policy question like *"What happens if my attendance is below 75%?"* or *"Can I pay fees in installments?"*, the bot hijacked the question and returned their personal attendance/fee ledger instead of the institutional FAQ.
- **Architectural Solution:** Implemented `IsGeneralFaqQuery()` as a fast gatekeeper. It detects general institutional inquiries containing policy signals (`rule`, `policy`, `minimum`, `75`, `consequence`, `calculate`, `medical`, `leave`, `receipt`, `modes`, `re-evaluation`, `backlog`, `admit card`, `syllabus`, `clash`, `failed`, `what to do`, etc.).
  - If policy signals are present $\to$ routed directly to the FAQ knowledge base.
  - If inquiring about personal status (*"meri attendance"*, *"what is my fee"*, *"show my marks"*) $\to$ routed to authenticated live database lookups.

### 3.4 Fuzzy Levenshtein Distance & Token Overlap Scoring
- Added `EditDistance()` computation to `ScoreFaqKeyword()`.
- Common spelling variations and typing slips (`atendance`, `shcedule`, `syllbus`, `hostle`, `intership`, `placmnt`) are matched against official keywords ($D \le 1$ for tokens $\ge 5$ characters, $D \le 2$ for tokens $\ge 8$ characters).
- Prioritized exact phrase matches (+1000 base score) over token subset matches to guarantee precision when specific topics are queried.

### 3.5 Structured Key-Point Answers
- Replaced rambling text with concise, actionable bullet points (`• Point 1\n• Point 2`).
- Fixed formatting in `/api/chat` to prevent double-bullet rendering.
- For student personal data, live records are fetched from `database/edumind.db` (Attendance %, pending fees, registered courses, exam grades).
- If data is unavailable, the assistant transparently clarifies that records are unavailable instead of hallucinating values.

---

## 4. Test Execution & Verification

The test suite was executed against `database/edumind.db` across 78 distinct test cases.

### Summary
- **Total Test Cases Executed:** 78
- **Passed:** 78
- **Failed:** 0
- **Pass Rate:** **100.0%**

### Full Test Case Log

| Test # | Category / Domain | Query Phrasing | Language | Result / Matched Target | Status |
| :---: | :--- | :--- | :---: | :--- | :---: |
| 1 | Personal Data | `"meri attendance kitni hai?"` | Hinglish | Personal Intent: `attendance` (Live Student DB) | **PASS** |
| 2 | Personal Data | `"what is my attendance?"` | English | Personal Intent: `attendance` (Live Student DB) | **PASS** |
| 3 | Personal Data | `"attendance percentage batao"` | Hinglish | Personal Intent: `attendance` (Live Student DB) | **PASS** |
| 4 | Personal Data | `"how many classes have I attended?"` | English | Personal Intent: `attendance` (Live Student DB) | **PASS** |
| 5 | Personal Data | `"attendance"` | English | Personal Intent: `attendance` (Live Student DB) | **PASS** |
| 6 | Personal Data | `"what is my pending fee?"` | English | Personal Intent: `fees` (Live Student DB) | **PASS** |
| 7 | Personal Data | `"meri pending fees kitni hai?"` | Hinglish | Personal Intent: `fees` (Live Student DB) | **PASS** |
| 8 | Personal Data | `"what are my exam marks?"` | English | Personal Intent: `results` (Live Student DB) | **PASS** |
| 9 | Personal Data | `"mere results dikhao"` | Hinglish | Personal Intent: `results` (Live Student DB) | **PASS** |
| 10 | Personal Data | `"mera timetable batao"` | Hinglish | Personal Intent: `timetable` (Live Student DB) | **PASS** |
| 11 | Personal Data | `"kal meri class kab hai?"` | Hinglish | Personal Intent: `timetable` (Live Student DB) | **PASS** |
| 12 | Personal Data | `"when is my next exam?"` | English | Personal Intent: `next_exam` (Live Student DB) | **PASS** |
| 13 | Personal Data | `"mera agla exam kab hai?"` | Hinglish | Personal Intent: `next_exam` (Live Student DB) | **PASS** |
| 14 | Personal Data | `"what is my roll number?"` | English | Personal Intent: `student_info` (Live Student DB) | **PASS** |
| 15 | Personal Data | `"who am i"` | English | Personal Intent: `student_info` (Live Student DB) | **PASS** |
| 16 | Personal Data | `"latest campus announcements"` | English | Personal Intent: `announcements` (Live DB) | **PASS** |
| 17 | Personal Data | `"college ke latest notices batao"` | Hinglish | Personal Intent: `announcements` (Live DB) | **PASS** |
| 18 | College Info | `"what are the college opening hours?"` | English | FAQ #1: Opening & Working Hours (Score 1063) | **PASS** |
| 19 | College Info | `"where is the administrative office?"` | English | FAQ #2: Administrative Office Location (Score 1071) | **PASS** |
| 20 | College Info | `"where is the lost and found?"` | English | FAQ #4: Campus Lost and Found Desk (Score 1089) | **PASS** |
| 21 | College Info | `"canteen timings kya hai?"` | Hinglish | FAQ #5: Canteen & Cafeteria Timings (Score 1125) | **PASS** |
| 22 | College Info | `"college helpline contact number"` | English | FAQ #9: Official Contact Address (Score 1064) | **PASS** |
| 23 | Student Profile | `"how to apply for bonafide certificate?"` | English | FAQ #19: Bonafide Certificate (Score 1070) | **PASS** |
| 24 | Student Profile | `"id card kho gaya duplicate kaise le?"` | Hinglish | FAQ #18: Replacement for Lost ID (Score 1116) | **PASS** |
| 25 | Student Profile | `"how to get character certificate?"` | English | FAQ #20: Character & Conduct Certificate (Score 1071) | **PASS** |
| 26 | Attendance Rules | `"what happens if my attendance is below 75%?"` | English | FAQ #28: Detention Policy Below 75% (Score 240) | **PASS** |
| 27 | Attendance Rules | `"how is attendance percentage calculated?"` | English | FAQ #29: Attendance Calculation Formula (Score 210) | **PASS** |
| 28 | Attendance Rules | `"how to submit medical certificate for leave?"` | English | FAQ #30: Medical Certificate Condonation (Score 1069) | **PASS** |
| 29 | Attendance Rules | `"duty leave od kaise claim kare?"` | Hinglish | FAQ #31: On-Duty (OD) Leave Procedure (Score 1060) | **PASS** |
| 30 | Attendance Rules | `"how many classes can i safely miss?"` | English | FAQ #34: Safe Lecture Absences Limit (Score 832) | **PASS** |
| 31 | Exams & Results | `"what are the minimum passing marks in exams?"` | English | FAQ #43: Passing Criteria in Exams (Score 1064) | **PASS** |
| 32 | Exams & Results | `"how is cgpa and sgpa calculated?"` | English | FAQ #44: SGPA & CGPA Calculation (Score 240) | **PASS** |
| 33 | Exams & Results | `"re-evaluation copy recheck process"` | English | FAQ #46: Re-evaluation of Answer Sheets (Score 1063) | **PASS** |
| 34 | Exams & Results | `"backlog supplementary exam form"` | English | FAQ #47: Backlog Exam Registration (Score 1068) | **PASS** |
| 35 | Exams & Results | `"admit card download kaise kare?"` | Hinglish | FAQ #49: Exam Admit Card Download (Score 1060) | **PASS** |
| 36 | Fees & Payments | `"can i pay fees in installments?"` | English | FAQ #59: Semester Fees in Installments (Score 1094) | **PASS** |
| 37 | Fees & Payments | `"how to download fee receipt?"` | English | FAQ #58: Official Fee Receipt Download (Score 1061) | **PASS** |
| 38 | Fees & Payments | `"government scholarship options for students"` | English | FAQ #60: Government Scholarships (Score 1069) | **PASS** |
| 39 | Fees & Payments | `"what to do if fee payment failed and money debited?"` | English | FAQ #61: Online Fee Payment Failed (Score 1095) | **PASS** |
| 40 | Timetable Rules | `"what to do if two classes clash in timetable?"` | English | FAQ #74: Class Clash in Schedule (Score 1094) | **PASS** |
| 41 | Timetable Rules | `"are saturdays working for students?"` | English | FAQ #73: Saturday Classes Policy (Score 1086) | **PASS** |
| 42 | Holidays & Events | `"chhutti ki list kahan milegi?"` | Hinglish | FAQ #84: Official College Holiday List (Score 1064) | **PASS** |
| 43 | Holidays & Events | `"annual cultural fest kab hota hai?"` | Hinglish | FAQ #87: Annual Cultural Fest (Score 1064) | **PASS** |
| 44 | Holidays & Events | `"annual technical fest and hackathon"` | English | FAQ #88: Technical Fest & Hackathon (Score 1096) | **PASS** |
| 45 | Faculty Info | `"cse hod office kahan hai?"` | Hinglish | FAQ #95: Computer Science HOD Office (Score 1060) | **PASS** |
| 46 | Faculty Info | `"teacher se milne ka consultation time"` | Hinglish | FAQ #98: Faculty Consultation Hours (Score 1062) | **PASS** |
| 47 | Syllabus | `"where can i download semester syllabus?"` | English | FAQ #108: Course Syllabus Download (Score 1033) | **PASS** |
| 48 | Syllabus | `"credits required for btech degree"` | English | FAQ #112: Degree Credit Requirements (Score 240) | **PASS** |
| 49 | Assignments | `"what happens if assignment is submitted late?"` | English | FAQ #122: Late Submission Penalty (Score 210) | **PASS** |
| 50 | Assignments | `"guidelines for writing lab practical file"` | English | FAQ #123: Practical Lab File Format (Score 1064) | **PASS** |
| 51 | Projects | `"project synopsis format and deadline"` | English | FAQ #136: Project Synopsis Guidelines (Score 1066) | **PASS** |
| 52 | Projects | `"difference between mini project and major project"` | English | FAQ #133: Mini vs Major Project (Score 300) | **PASS** |
| 53 | Programming | `"which programming language to learn first?"` | English | FAQ #146: Beginner Programming Language (Score 240) | **PASS** |
| 54 | Programming | `"how should i learn c++ for dsa?"` | English | FAQ #147: C++ for DSA & Problem Solving (Score 1084) | **PASS** |
| 55 | Programming | `"python learning roadmap"` | English | FAQ #148: Python Learning Roadmap (Score 210) | **PASS** |
| 56 | Programming | `"how to become a full stack developer?"` | English | FAQ #149: Full-Stack Web Developer Roadmap (Score 1095) | **PASS** |
| 57 | Placement | `"when do campus placement drives start?"` | English | FAQ #161: Campus Placement Drives Schedule (Score 1066) | **PASS** |
| 58 | Placement | `"how to create ats friendly resume?"` | English | FAQ #171: ATS-Friendly Resume Guidelines (Score 1094) | **PASS** |
| 59 | Placement | `"internship noc certificate kaise banwaye?"` | Hinglish | FAQ #165: College Internship NOC (Score 1064) | **PASS** |
| 60 | Career Guidance | `"gate exam preparation strategy"` | English | FAQ #178: GATE Exam Preparation (Score 1059) | **PASS** |
| 61 | Career Guidance | `"career options after computer science"` | English | FAQ #176: Computer Science Career Paths (Score 177) | **PASS** |
| 62 | Library & Labs | `"library timings and book issue limit"` | English | FAQ #190: Library Book Borrowing Limit (Score 1094) | **PASS** |
| 63 | Library & Labs | `"overdue book fine in library"` | English | FAQ #192: Library Overdue Late Fines (Score 1062) | **PASS** |
| 64 | College Rules | `"anti-ragging policy and helpline number"` | English | FAQ #202: Zero-Tolerance Anti-Ragging (Score 1064) | **PASS** |
| 65 | College Rules | `"hostel curfew timing and night pass"` | English | FAQ #207: Hostel Rules & Curfew (Score 1063) | **PASS** |
| 66 | Tech Support | `"portal password bhool gaye kaise reset kare?"` | Hinglish | FAQ #215: Student Portal Password Reset (Score 210) | **PASS** |
| 67 | Tech Support | `"campus wifi connect kaise kare?"` | Hinglish | FAQ #218: Campus Wi-Fi Configuration (Score 1061) | **PASS** |
| 68 | Common Queries | `"can i change my branch in second year?"` | English | FAQ #229: Branch Sliding / Change Policy (Score 210) | **PASS** |
| 69 | Common Queries | `"bus railway concession pass"` | English | FAQ #231: Railway & Bus Concession Forms (Score 1068) | **PASS** |
| 70 | Typos & Short | `"atendance"` | Typo | Personal Intent: `attendance` (Stemmed & Matched) | **PASS** |
| 71 | Typos & Short | `"shcedule for class"` | Typo | FAQ #74: Class Schedule Clash (Score 210) | **PASS** |
| 72 | Typos & Short | `"syllbus download"` | Typo | FAQ #108: Course Syllabus Download (Score 1033) | **PASS** |
| 73 | Typos & Short | `"hostle timing"` | Typo | FAQ #207: Hostel Rules & Curfew (Score 1066) | **PASS** |
| 74 | Typos & Short | `"intership noc"` | Typo | FAQ #165: Internship NOC Form (Score 1064) | **PASS** |
| 75 | Typos & Short | `"placmnt drive criteria"` | Typo | FAQ #161: Placement Drives Schedule (Score 210) | **PASS** |
| 76 | Unknown Domain | `"who won the cricket world cup in 1983?"` | Out of domain | Correctly rejected; returned polite fallback guidance | **PASS** |
| 77 | Unknown Domain | `"explain quantum physics in black holes"` | Out of domain | Correctly rejected; returned polite fallback guidance | **PASS** |
| 78 | Unknown Domain | `"recipe for making chocolate cake"` | Out of domain | Correctly rejected; returned polite fallback guidance | **PASS** |

---

## 5. Security & Access Control Verification

1. **Role-Based Isolation:**
   - Logged-in students can only access their own student records.
   - If a student request attempts to pass a custom `student_id` parameter to inspect another student's attendance or fees, the server rejects the request with **HTTP 403 Forbidden** (`"Students cannot select another student record"`).
2. **Authentication Enforcement:**
   - Unauthenticated requests lacking a valid 64-character SHA-256 session token are rejected with **HTTP 401 Unauthorized**.
3. **Database Privacy Verification:**
   - Verified that Student 1 (`EDU-2026-001`, Aarav Sharma) and Student 2 (`EDU-2026-002`, Meera Patel) maintain fully separate attendance, fee ledgers, and academic marks. Zero cross-tenant data leakage occurred.

---

## 6. Known Limitations & Architectural Boundaries

1. **Rule-Based Determinism (No Generative Hallucinations):**
   - The assistant intentionally uses a deterministic, rule-based keyword and fuzzy Levenshtein pipeline without external generative AI APIs (such as OpenAI or Gemini). This guarantees that the assistant never hallucinates non-existent college rules, false examination dates, or imaginary fee concessions.
2. **Out-of-Domain Boundaries:**
   - Queries unrelated to academics, campus administration, college facilities, or student records (such as general knowledge, sports history, or cooking recipes) are intentionally not answered. The chatbot responds with a polite suggestion directing the student toward supported campus topics.
3. **Conversational History Depth:**
   - Multi-turn conversational memory is bounded to the 6 most recent messages. Follow-up pronouns (e.g., *"and when does it close?"*) rely on this 6-message window.

---

## 7. Modified & Generated Files

- `backend/deps/faqs_data.h` — Contains the complete, structured 235 FAQ definitions across all 18 categories and the `SeedAllFaqs(sqlite3 *db)` database seeder.
- `backend/main.cpp` — Added UTF-8 preservation for Hindi Devanagari characters, canonicalization dictionary, `IsGeneralFaqQuery` disambiguation classifier, fuzzy Levenshtein keyword scoring, and repeatable database seeding on startup.
- `build/edumind_server.exe` — Freshly compiled 64-bit production server binary.
- `database/edumind.db` — Updated SQLite database containing 235 active FAQs.
- `docs/chatbot-expansion-report.md` — This official documentation report.
