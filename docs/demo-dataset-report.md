# EduMind Nexus — Complete Fictional College Demo Dataset Report

**Generation Date:** 14 November 2026  
**Seed Script:** [`database/demo_college_seed.sql`](../database/demo_college_seed.sql)  
**Database File:** `database/edumind_demo_full.db` (1.95 MB)  
**Original Preserved Database:** `database/edumind.db` (Untouched, 221 KB)  

---

## 1. Executive Summary

A comprehensive, fictional college dataset has been generated and populated for EduMind Nexus. The dataset models a complete academic institution with **8 academic departments**, **20 faculty members** (including **8 Department Heads / HODs**), **40 academic subjects**, **10 classrooms**, **40 subject allocations**, **80 students** (exactly 10 students per department), conflict-free weekly timetables, a complete **16-instructional-week Semester 1 attendance dataset (23,760 records)**, exam results, fees, announcements, and an expanded FAQ knowledge base.

All names, identification codes, marks, dates, and amounts are **100% fictional demo entries** designed for realistic academic portal testing.

---

## 2. Table Breakdown & Record Counts

The database contains **17 SQLite tables**: the 12 core application and analytics tables (maintaining 100% backward compatibility with `backend/main.cpp`) plus 5 relational college structure tables.

| Table Name | Category | Record Count | Description |
|---|---|:---:|---|
| `departments` | College Structure | **8** | Academic departments with assigned HODs and campus blocks |
| `teachers` | College Structure | **20** | Faculty members (8 Professors/HODs, 10 Associate, 2 Assistant) |
| `subjects` | College Structure | **40** | Course curriculum (5 subjects per department) with credits |
| `classrooms` | College Structure | **10** | Lecture halls, smart classrooms, and specialized laboratories |
| `subject_allocations` | College Structure | **40** | Faculty teaching assignments linking teachers, subjects, & depts |
| `students` | Core Application | **80** | Student profiles (exactly 10 per department across 8 depts) |
| `attendance` | Core Application | **23,760** | Complete 16-week Semester 1 attendance records (297 per student) |
| `exam_results` | Core Application | **240** | Theory & practical assessments with scores, max scores, & grades |
| `fees` | Core Application | **160** | Semester tuition & exam fees with status and payment dates |
| `timetable` | Core Application | **160** | Weekly schedule (5 days × 4 periods × 8 departments) |
| `announcements` | Core Application | **12** | Categorized campus announcements & official notices |
| `faqs` | Core Application | **248** | Rule-based chatbot Q&A knowledge base with keyword tags |
| `users` | Security & Auth | **81** | 1 Administrator + 80 Student login accounts |
| `sessions` | Security & Auth | **0** | Active session store (populated dynamically upon login) |
| `user_sessions_log` | Analytics | **17** | Preserved historical session duration and login logs |
| `user_activities` | Analytics | **83** | Preserved telemetry actions, page views, and queries |
| `daily_usage_summaries` | Analytics | **1** | Aggregated daily metrics for administrative dashboard |

---

## 3. Academic Departments & Faculty Structure

### 8 Departments & Department Heads (HODs)
Every department has an assigned Head of Department (HOD) linked via `departments.hod_teacher_id = teachers.id`:

| Department Code | Department Full Name | Assigned HOD | Office / Campus Location | Faculty Count |
|:---:|---|---|---|:---:|
| **CSE** | Computer Science and Engineering | Dr. Ramesh Chandran | Block A (Aryabhata Block) | 3 |
| **IT** | Information Technology | Dr. Sunita Deshmukh | Block A (Aryabhata Block) | 3 |
| **ECE** | Electronics and Communication Engineering | Dr. Arvind Subramanian | Block B (Babbage Block) | 3 |
| **ME** | Mechanical Engineering | Dr. Bhupender Choudhary | Workshop Block (Visvesvaraya Block) | 2 |
| **CE** | Civil Engineering | Dr. Shalini Mukherjee | Civil Engineering Block | 2 |
| **EE** | Electrical Engineering | Dr. Devendra Joshi | Block B (Babbage Block) | 2 |
| **AI-DS** | Artificial Intelligence & Data Science | Dr. Sandeep Banik | Tech Innovation Center | 3 |
| **MBA** | Master of Business Administration | Dr. Alok Kumar Singhal | Management Studies Block | 2 |
| **Total** | **8 Academic Departments** | **8 HODs** | — | **20 Teachers** |

---

## 4. Department-Wise Student Distribution

The dataset contains exactly **80 students**, distributed with exactly **10 students in each department**:

| Department Code | Department Name | Student ID Range | Roll Number Range | Student Count |
|:---:|---|:---:|:---:|:---:|
| **CSE** | Computer Science & Engineering | 1 – 10 | `EDU-2026-001` to `CS2024008` | **10** |
| **IT** | Information Technology | 11 – 20 | `IT2024001` – `IT2024010` | **10** |
| **ECE** | Electronics & Communication Engg | 21 – 30 | `EC2024001` – `EC2024010` | **10** |
| **ME** | Mechanical Engineering | 31 – 40 | `ME2024001` – `ME2024010` | **10** |
| **CE** | Civil Engineering | 41 – 50 | `CE2024001` – `CE2024010` | **10** |
| **EE** | Electrical Engineering | 51 – 60 | `EE2024001` – `EE2024010` | **10** |
| **AI-DS** | Artificial Intelligence & Data Science | 61 – 70 | `AD2024001` – `AD2024010` | **10** |
| **MBA** | Master of Business Administration | 71 – 80 | `MB2024001` – `MB2024010` | **10** |
| **Total** | — | **1 – 80** | — | **80 Students** |

---

## 5. Curriculum & Academic Allocations

### 40 Subjects (5 per Department)
- **CSE:** `CS201` (Data Structures), `CS202` (OOP C++), `CS203` (DBMS), `CS204` (COA), `CS205` (Discrete Math).
- **IT:** `IT201` (Web Technologies), `IT202` (Operating Systems), `IT203` (Networks & Security), `IT204` (Software Engg), `IT205` (Cloud Computing).
- **ECE:** `EC201` (Digital Logic), `EC202` (Signals & Systems), `EC203` (Analog Circuits), `EC204` (Microprocessors), `EC205` (Electromagnetic Fields).
- **ME:** `ME201` (Thermodynamics), `ME202` (Fluid Mechanics), `ME203` (Strength of Materials), `ME204` (Manufacturing), `ME205` (Kinematics).
- **CE:** `CE201` (Mechanics of Solids), `CE202` (Surveying), `CE203` (Soil Mechanics), `CE204` (Concrete Tech), `CE205` (Environmental Engg).
- **EE:** `EE201` (Circuit Analysis), `EE202` (Electrical Machines), `EE203` (Control Systems), `EE204` (Power Systems), `EE205` (Power Electronics).
- **AI-DS:** `AI201` (AI Principles), `AI202` (Machine Learning), `AI203` (Statistics & Analytics), `AI204` (Python for Data Science), `AI205` (Big Data Systems).
- **MBA:** `MB201` (Management & Org Behavior), `MB202` (Financial Reporting), `MB203` (Marketing Strategy), `MB204` (Talent Management), `MB205` (Business Analytics).

### Classrooms & Facilities (10 Total)
- Lecture Halls: `CR-101`, `CR-102`, `CR-201` (Smart Class), `CR-202`, `CR-301`.
- Laboratories & Workshops: `LAB-CS1` (Computing), `LAB-EC1` (Electronics), `LAB-ME1` (Mechanical Workshop), `LAB-CE1` (Structural Lab).
- Management Facility: `MB-101` (Executive Seminar Hall).

---

## 6. Complete 1st Semester Attendance Dataset

### Academic Calendar & Instructional Parameters
- **Semester Duration:** 16 complete instructional weeks.
- **Date Range:** 3 August 2026 (`2026-08-03`) to 20 November 2026 (`2026-11-20`).
- **Instructional Days:** **74 days** (Weekends and official college holidays excluded).
- **Excluded Holidays:**
  - `2026-08-26` (Wednesday — Janmashtami)
  - `2026-10-02` (Friday — Gandhi Jayanti)
  - `2026-10-20` (Tuesday — Dussehra / Mahanavami)
  - `2026-10-29` to `2026-10-30` (Thursday & Friday — Autumn Diwali Break)
  - `2026-11-03` (Tuesday — Bhai Dooj)
- **Daily Class Frequency:** 4 scheduled timetable sessions per department per day.
- **Attendance Records Per Student:** Exactly **297 records** (296 scheduled class sessions + 1 preserved session).
- **Total Semester 1 Records:** **23,760 records** across all 80 students.

### Overall Status Breakdown
| Status | Total Records | Percentage | Behavior in C++ Backend |
|---|:---:|:---:|---|
| **`present`** | **20,053** | **84.40%** | Increments present count; factored into numerator of percentage |
| **`absent`** | **3,136** | **13.20%** | Counted in total classes; reduces attendance percentage |
| **`late`** | **571** | **2.40%** | Counted in total classes; displays with `status-late` badge |
| **Total** | **23,760** | **100.00%** | — |

### Department-Wise Attendance Volume
Every department has exactly **2,970 attendance records** (10 students × 297 classes):
- **CSE:** 2,970 records (10 students)
- **IT:** 2,970 records (10 students)
- **ECE:** 2,970 records (10 students)
- **ME:** 2,970 records (10 students)
- **CE:** 2,970 records (10 students)
- **EE:** 2,970 records (10 students)
- **AI-DS:** 2,970 records (10 students)
- **MBA:** 2,970 records (10 students)

### Subject-Wise Attendance Distribution (40 Subjects)
Every subject in each department has between **580 and 600 total student class attendances** (58 to 60 classes per student):
- `CS201` to `CS205`: 580 to 600 records each (CSE)
- `IT201` to `IT205`: 580 to 600 records each (IT)
- `EC201` to `EC205`: 580 to 600 records each (ECE)
- `ME201` to `ME205`: 580 to 600 records each (ME)
- `CE201` to `CE205`: 580 to 600 records each (CE)
- `EE201` to `EE205`: 580 to 600 records each (EE)
- `AI201` to `AI205`: 580 to 600 records each (AI-DS)
- `MB201` to `MB205`: 580 to 600 records each (MBA)

---

## 7. Attendance Percentage & 75% Policy Compliance

### Students with Attendance Below 75%
In accordance with standard university regulations, students must maintain at least 75% aggregate attendance. Exactly **8 students** (one in each department) have an attendance shortage, enabling realistic portal warning testing:

| Student ID | Roll Number | Student Name | Department | Present / Total | Attendance % | Defaulter Status |
|:---:|:---:|---|:---:|:---:|:---:|:---:|
| **5** | `CS2024003` | Aman Singh | **CSE** | 212 / 297 | **71.38%** | **Below 75%** |
| **15** | `IT2024005` | Divya Pillai | **IT** | 217 / 297 | **73.06%** | **Below 75%** |
| **25** | `ECE2024005` | Karthik S | **ECE** | 207 / 297 | **69.70%** | **Below 75%** |
| **35** | `ME2024005` | Saurabh Chauhan | **ME** | 211 / 297 | **71.04%** | **Below 75%** |
| **45** | `CE2024005` | Rajat Roy | **CE** | 214 / 297 | **72.05%** | **Below 75%** |
| **55** | `EE2024005` | Senthil Nathan | **EE** | 203 / 297 | **68.35%** | **Below 75%** |
| **65** | `AIDS2024005` | Devansh Khurana | **AI-DS** | 205 / 297 | **69.02%** | **Below 75%** |
| **75** | `MBA2024005` | Kabir Sethi | **MBA** | 211 / 297 | **71.04%** | **Below 75%** |

### Sample Attendance Statistics for Students in Good Standing (>= 75%)
| Student ID | Roll Number | Student Name | Department | Present / Total | Attendance % | Academic Standing |
|:---:|:---:|---|:---:|:---:|:---:|:---:|
| **1** | `EDU-2026-001` | Aarav Sharma | CSE | 268 / 297 | **90.24%** | Eligible for Exams |
| **2** | `EDU-2026-002` | Meera Patel | CSE | 281 / 297 | **94.61%** | Eligible for Exams |
| **3** | `CS2024001` | Rahul Kumar | CSE | 260 / 297 | **87.54%** | Eligible for Exams |
| **4** | `CS2024002` | Priya Sharma | CSE | 286 / 297 | **96.30%** | Eligible for Exams |
| **11** | `IT2024001` | Tanvi Roy | IT | 268 / 297 | **90.24%** | Eligible for Exams |
| **21** | `EC2024001` | Rakesh Tiwari | ECE | 268 / 297 | **90.24%** | Eligible for Exams |
| **31** | `ME2024001` | Gurpreet Singh | ME | 268 / 297 | **90.24%** | Eligible for Exams |
| **41** | `CE2024001` | Akash Mondal | CE | 268 / 297 | **90.24%** | Eligible for Exams |
| **51** | `EE2024001` | Vigneshwaran S | EE | 268 / 297 | **90.24%** | Eligible for Exams |
| **61** | `AD2024001` | Ishaan Chhabra | AI-DS | 268 / 297 | **90.24%** | Eligible for Exams |
| **71** | `MB2024001` | Yash Singhania | MBA | 268 / 297 | **90.24%** | Eligible for Exams |

---

## 8. Timetable Conflict Verification

The timetable spans **5 working days (Monday to Friday)** with **4 teaching periods per day**:
- Period 1: `09:00` – `10:00`
- Period 2: `10:15` – `11:15`
- Period 3: `11:30` – `12:30`
- Period 4: `13:30` – `14:30`

Each department operates within its designated primary space:
- CSE ➔ `CR-101`
- IT ➔ `CR-102`
- ECE ➔ `CR-201`
- EE ➔ `CR-202`
- CE ➔ `CR-301`
- AI-DS ➔ `LAB-CS1`
- ME ➔ `LAB-ME1`
- MBA ➔ `MB-101`

**Timetable Conflict Verification:**
- Room Double-Booking Conflicts: **0** (Verified via SQL `HAVING COUNT(*) > 1` on `room, day_of_week, start_time`).
- Teacher Double-Booking Conflicts: **0** (Verified via SQL `HAVING COUNT(*) > 1` on `teacher_id, day_of_week, start_time`).

---

## 9. Comprehensive SQL Validation Results

All validation queries were executed directly against `database/edumind_demo_full.db`:

```
====================================================================
Validation Check                               Result       Status
====================================================================
1. Total Departments Count                      8           PASS
2. Students Per Department Count               10 each      PASS
3. Total Students Count                        80           PASS
4. Total Teachers Count                        20           PASS
5. Total Department Heads (HODs)               8            PASS
6. HOD Department Foreign-Key Links            8 of 8       PASS
7. Total Subjects Count                        40           PASS
8. Subjects Per Department                      5 each      PASS
9. Subject Allocations Count                   40           PASS
10. Classrooms Count                           10           PASS
11. Semester 1 Attendance Records Count        23,760       PASS
12. Attendance Records Per Student             297 each     PASS
13. Attendance Records Per Department          2,970 each   PASS
14. Students with Attendance Records           80 of 80     PASS
15. Students Below 75% Attendance              8 students   PASS
16. Duplicate Attendance Sessions              0            PASS
17. Exam Results Records Count                 240          PASS
18. Fees Records Count                         160          PASS
19. Timetable Entries Count                    160          PASS
20. Announcements Count                        12           PASS
21. Total FAQs Count                           248          PASS
22. Total Users Count                          81           PASS
23. Foreign-Key Integrity (PRAGMA fk_check)    0 errors     PASS
24. Database Integrity (PRAGMA integrity_check) ok          PASS
25. Timetable Room Conflicts                   0            PASS
26. Timetable Teacher Conflicts                0            PASS
27. Duplicate ID & Key Checks                  0 duplicates PASS
====================================================================
```

---

## 10. Application Compatibility & Verification

1. **Backend Attendance API (`GET /api/students/{id}/attendance`):**
   - Successfully verified against `edumind_demo_full.db`.
   - Returns all dated records ordered by `class_date DESC, id DESC`.
   - Computes `summary.total_classes` (297), `summary.present`, and `summary.percentage` accurately in `float` with zero rounding loss.

2. **Frontend UI Rendering:**
   - **Overview Dashboard:** Correctly displays the circular progress ring and percentage badge.
   - **Attendance View (`#attendance`):**
     - Renders aggregate metric cards: *Attendance percentage*, *Total recorded classes*, *Present*, *Absent*, and *Late* pill counters.
     - Subject-wise breakdown card correctly tallies each course's `present/total` count and computes per-course percentages.
     - Date-wise DataTable renders chronologically with status pills (`status-present`, `status-absent`, `status-late`).

3. **Running Application with New Dataset:**
   To launch EduMind Nexus using the new dataset, run:
   ```powershell
   $env:EDUMIND_DB = "database\edumind_demo_full.db"
   .\start.bat
   ```
   *(Or pass directly to backend executable):*
   ```powershell
   .\build\edumind_server.exe "database\edumind_demo_full.db"
   ```
