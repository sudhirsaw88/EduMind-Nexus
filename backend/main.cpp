#ifdef _WIN32
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#endif

#include "httplib.h"
#include "json.hpp"
#ifdef _WIN32
#include <windows.h>
#include <bcrypt.h>
#else
#include <openssl/evp.h>
#include <openssl/rand.h>
#endif
#include <argon2.h>
#include <sqlite3.h>
#include "faqs_data.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <ctime>
#include <functional>
#include <iomanip>
#include <iostream>
#include <limits>
#include <mutex>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

using json = nlohmann::json;

namespace {

const char *kDefaultDatabasePath = "database/edumind.db";
const char *kSessionCookieName = "edumind_session";
const std::int64_t kSessionLifetimeSeconds = 8 * 60 * 60;
std::string g_databasePath;
std::string g_frontendOrigin;
bool g_demoMode = false;
bool g_cookieSecure = false;
std::mutex g_loginAttemptsMutex;
struct LoginAttemptWindow {
    std::time_t startedAt = 0;
    unsigned int count = 0;
};
std::unordered_map<std::string, LoginAttemptWindow> g_loginAttempts;

class ClientInputError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

class Database {
public:
    explicit Database(const std::string &path) {
        const int result = sqlite3_open_v2(
            path.c_str(), &handle_,
            SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE | SQLITE_OPEN_FULLMUTEX,
            nullptr);
        if (result != SQLITE_OK) {
            const std::string message =
                handle_ ? sqlite3_errmsg(handle_) : "Could not allocate SQLite connection";
            if (handle_) {
                sqlite3_close(handle_);
                handle_ = nullptr;
            }
            throw std::runtime_error("Could not open database: " + message);
        }
        sqlite3_busy_timeout(handle_, 5000);
    }

    ~Database() {
        if (handle_) {
            sqlite3_close(handle_);
        }
    }

    Database(const Database &) = delete;
    Database &operator=(const Database &) = delete;

    sqlite3 *get() const { return handle_; }

private:
    sqlite3 *handle_ = nullptr;
};

void Execute(sqlite3 *db, const std::string &sql) {
    char *error = nullptr;
    if (sqlite3_exec(db, sql.c_str(), nullptr, nullptr, &error) != SQLITE_OK) {
        const std::string message = error ? error : sqlite3_errmsg(db);
        sqlite3_free(error);
        throw std::runtime_error("SQLite error: " + message);
    }
}

void BindInt(sqlite3_stmt *statement, int index, int value) {
    if (sqlite3_bind_int(statement, index, value) != SQLITE_OK) {
        throw std::runtime_error("Could not bind database parameter");
    }
}

void BindInt64(sqlite3_stmt *statement, int index, std::int64_t value) {
    if (sqlite3_bind_int64(statement, index, value) != SQLITE_OK) {
        throw std::runtime_error("Could not bind database parameter");
    }
}

void BindText(sqlite3_stmt *statement, int index, const std::string &value) {
    if (sqlite3_bind_text(statement, index, value.c_str(),
                          static_cast<int>(value.size()), SQLITE_TRANSIENT) != SQLITE_OK) {
        throw std::runtime_error("Could not bind database parameter");
    }
}

std::string ColumnString(sqlite3_stmt *statement, int column) {
    const unsigned char *value = sqlite3_column_text(statement, column);
    return value ? reinterpret_cast<const char *>(value) : "";
}

void ExecuteBound(sqlite3 *db, const std::string &sql,
                  const std::function<void(sqlite3_stmt *)> &bind) {
    sqlite3_stmt *statement = nullptr;
    if (sqlite3_prepare_v2(db, sql.c_str(), -1, &statement, nullptr) != SQLITE_OK) {
        throw std::runtime_error("SQLite statement error: " + std::string(sqlite3_errmsg(db)));
    }
    try {
        bind(statement);
        const int result = sqlite3_step(statement);
        if (result != SQLITE_DONE) {
            throw std::runtime_error("SQLite statement error: " +
                                     std::string(sqlite3_errmsg(db)));
        }
        sqlite3_finalize(statement);
    } catch (...) {
        sqlite3_finalize(statement);
        throw;
    }
}

json QueryRows(sqlite3 *db, const std::string &sql,
               const std::function<void(sqlite3_stmt *)> &bind = {}) {
    sqlite3_stmt *statement = nullptr;
    if (sqlite3_prepare_v2(db, sql.c_str(), -1, &statement, nullptr) != SQLITE_OK) {
        throw std::runtime_error("SQLite query error: " + std::string(sqlite3_errmsg(db)));
    }

    try {
        if (bind) {
            bind(statement);
        }
        json rows = json::array();
        int result = SQLITE_OK;
        while ((result = sqlite3_step(statement)) == SQLITE_ROW) {
            json row = json::object();
            const int columnCount = sqlite3_column_count(statement);
            for (int column = 0; column < columnCount; ++column) {
                const char *name = sqlite3_column_name(statement, column);
                switch (sqlite3_column_type(statement, column)) {
                case SQLITE_INTEGER:
                    row[name] = sqlite3_column_int64(statement, column);
                    break;
                case SQLITE_FLOAT:
                    row[name] = sqlite3_column_double(statement, column);
                    break;
                case SQLITE_NULL:
                    row[name] = nullptr;
                    break;
                default:
                    row[name] = ColumnString(statement, column);
                    break;
                }
            }
            rows.push_back(row);
        }
        if (result != SQLITE_DONE) {
            throw std::runtime_error("SQLite query error: " + std::string(sqlite3_errmsg(db)));
        }
        sqlite3_finalize(statement);
        return rows;
    } catch (...) {
        sqlite3_finalize(statement);
        throw;
    }
}

void SecureRandom(unsigned char *buffer, std::size_t length) {
#ifdef _WIN32
    if (length > std::numeric_limits<ULONG>::max() ||
        !BCRYPT_SUCCESS(BCryptGenRandom(nullptr, buffer, static_cast<ULONG>(length),
                                        BCRYPT_USE_SYSTEM_PREFERRED_RNG))) {
        throw std::runtime_error("Windows secure random number generation failed");
    }
#else
    if (length > static_cast<std::size_t>(std::numeric_limits<int>::max()) ||
        RAND_bytes(buffer, static_cast<int>(length)) != 1) {
        throw std::runtime_error("OpenSSL secure random number generation failed");
    }
#endif
}

std::string HexEncode(const unsigned char *data, std::size_t length) {
    static const char digits[] = "0123456789abcdef";
    std::string encoded;
    encoded.reserve(length * 2);
    for (std::size_t index = 0; index < length; ++index) {
        encoded.push_back(digits[data[index] >> 4]);
        encoded.push_back(digits[data[index] & 0x0f]);
    }
    return encoded;
}

std::string HashSessionToken(const std::string &token) {
#ifdef _WIN32
    BCRYPT_ALG_HANDLE algorithm = nullptr;
    BCRYPT_HASH_HANDLE hash = nullptr;
    std::vector<unsigned char> hashObject;
    std::string result;
    NTSTATUS status = BCryptOpenAlgorithmProvider(&algorithm, BCRYPT_SHA256_ALGORITHM,
                                                   nullptr, 0);
    if (!BCRYPT_SUCCESS(status)) {
        throw std::runtime_error("Could not initialize Windows SHA-256");
    }

    try {
        ULONG objectLength = 0;
        ULONG bytesCopied = 0;
        ULONG hashLength = 0;
        status = BCryptGetProperty(algorithm, BCRYPT_OBJECT_LENGTH,
                                   reinterpret_cast<PUCHAR>(&objectLength),
                                   sizeof(objectLength), &bytesCopied, 0);
        if (!BCRYPT_SUCCESS(status)) {
            throw std::runtime_error("Could not initialize session token hashing");
        }
        status = BCryptGetProperty(algorithm, BCRYPT_HASH_LENGTH,
                                   reinterpret_cast<PUCHAR>(&hashLength),
                                   sizeof(hashLength), &bytesCopied, 0);
        if (!BCRYPT_SUCCESS(status)) {
            throw std::runtime_error("Could not initialize session token hashing");
        }
        hashObject.resize(objectLength);
        status = BCryptCreateHash(algorithm, &hash, hashObject.data(), objectLength,
                                  nullptr, 0, 0);
        if (!BCRYPT_SUCCESS(status)) {
            throw std::runtime_error("Could not create session token hash");
        }
        status = BCryptHashData(hash,
                                reinterpret_cast<PUCHAR>(
                                    const_cast<char *>(token.data())),
                                static_cast<ULONG>(token.size()), 0);
        if (!BCRYPT_SUCCESS(status)) {
            throw std::runtime_error("Could not hash session token");
        }
        std::vector<unsigned char> digest(hashLength);
        status = BCryptFinishHash(hash, digest.data(), hashLength, 0);
        if (!BCRYPT_SUCCESS(status)) {
            throw std::runtime_error("Could not finish session token hash");
        }
        result = HexEncode(digest.data(), digest.size());
    } catch (...) {
        if (hash) {
            BCryptDestroyHash(hash);
        }
        BCryptCloseAlgorithmProvider(algorithm, 0);
        throw;
    }

    if (hash) {
        BCryptDestroyHash(hash);
    }
    BCryptCloseAlgorithmProvider(algorithm, 0);
    return result;
#else
    EVP_MD_CTX *ctx = EVP_MD_CTX_new();
    if (!ctx) {
        throw std::runtime_error("Could not allocate OpenSSL EVP context");
    }
    std::string result;
    try {
        if (EVP_DigestInit_ex(ctx, EVP_sha256(), nullptr) != 1) {
            throw std::runtime_error("Could not initialize OpenSSL SHA-256");
        }
        if (EVP_DigestUpdate(ctx, token.data(), token.size()) != 1) {
            throw std::runtime_error("Could not hash session token");
        }
        unsigned char digest[EVP_MAX_MD_SIZE];
        unsigned int digestLength = 0;
        if (EVP_DigestFinal_ex(ctx, digest, &digestLength) != 1) {
            throw std::runtime_error("Could not finish session token hash");
        }
        result = HexEncode(digest, digestLength);
    } catch (...) {
        EVP_MD_CTX_free(ctx);
        throw;
    }
    EVP_MD_CTX_free(ctx);
    return result;
#endif
}

std::string HashPassword(const std::string &password) {
    const uint32_t timeCost = 3;
    const uint32_t memoryCostKiB = 65536;
    const uint32_t parallelism = 1;
    const uint32_t saltLength = 16;
    const uint32_t hashLength = 32;
    unsigned char salt[saltLength];
    SecureRandom(salt, sizeof(salt));

    std::vector<char> encoded(argon2_encodedlen(timeCost, memoryCostKiB, parallelism,
                                                 saltLength, hashLength, Argon2_id));
    const int result = argon2id_hash_encoded(
        timeCost, memoryCostKiB, parallelism, password.data(), password.size(),
        salt, sizeof(salt), hashLength, encoded.data(), encoded.size());
    if (result != ARGON2_OK) {
        throw std::runtime_error(std::string("Argon2id password hashing failed: ") +
                                 argon2_error_message(result));
    }
    return std::string(encoded.data());
}

void SeedDemoAccount(sqlite3 *db, const std::string &username,
                     const std::string &password, const std::string &role,
                     int studentId) {
    const json existing = QueryRows(
        db, "SELECT id FROM users WHERE username = ? COLLATE NOCASE;",
        [&username](sqlite3_stmt *statement) { BindText(statement, 1, username); });
    if (!existing.empty()) {
        return;
    }

    const std::string passwordHash = HashPassword(password);
    ExecuteBound(db,
                 "INSERT INTO users (username, password_hash, role, student_id) "
                 "VALUES (?, ?, ?, ?);",
                 [&username, &passwordHash, &role, studentId](sqlite3_stmt *statement) {
                     BindText(statement, 1, username);
                     BindText(statement, 2, passwordHash);
                     BindText(statement, 3, role);
                     if (role == "student") {
                         BindInt(statement, 4, studentId);
                     } else {
                         sqlite3_bind_null(statement, 4);
                     }
                 });
}

void InitializeDatabase(sqlite3 *db) {
    Execute(db, "PRAGMA foreign_keys = ON;");
    Execute(db, R"SQL(
        CREATE TABLE IF NOT EXISTS students (
            id INTEGER PRIMARY KEY,
            student_number TEXT NOT NULL UNIQUE,
            full_name TEXT NOT NULL,
            email TEXT NOT NULL,
            department TEXT NOT NULL,
            year INTEGER NOT NULL,
            phone TEXT NOT NULL
        );
        CREATE TABLE IF NOT EXISTS attendance (
            id INTEGER PRIMARY KEY,
            student_id INTEGER NOT NULL REFERENCES students(id),
            course_code TEXT NOT NULL,
            course_name TEXT NOT NULL,
            class_date TEXT NOT NULL,
            status TEXT NOT NULL CHECK (status IN ('present', 'absent', 'late'))
        );
        CREATE TABLE IF NOT EXISTS exam_results (
            id INTEGER PRIMARY KEY,
            student_id INTEGER NOT NULL REFERENCES students(id),
            course_code TEXT NOT NULL,
            course_name TEXT NOT NULL,
            exam_name TEXT NOT NULL,
            exam_date TEXT NOT NULL,
            score REAL NOT NULL,
            max_score REAL NOT NULL
        );
        CREATE TABLE IF NOT EXISTS fees (
            id INTEGER PRIMARY KEY,
            student_id INTEGER NOT NULL REFERENCES students(id),
            description TEXT NOT NULL,
            amount REAL NOT NULL,
            due_date TEXT NOT NULL,
            status TEXT NOT NULL CHECK (status IN ('paid', 'pending'))
        );
        CREATE TABLE IF NOT EXISTS timetable (
            id INTEGER PRIMARY KEY,
            department TEXT NOT NULL,
            year INTEGER NOT NULL,
            day_of_week TEXT NOT NULL,
            start_time TEXT NOT NULL,
            end_time TEXT NOT NULL,
            course_code TEXT NOT NULL,
            course_name TEXT NOT NULL,
            room TEXT NOT NULL
        );
        CREATE TABLE IF NOT EXISTS announcements (
            id INTEGER PRIMARY KEY,
            title TEXT NOT NULL,
            message TEXT NOT NULL,
            published_at TEXT NOT NULL
        );
        CREATE TABLE IF NOT EXISTS faqs (
            id INTEGER PRIMARY KEY,
            question TEXT NOT NULL,
            answer TEXT NOT NULL,
            keywords TEXT NOT NULL
        );
        CREATE TABLE IF NOT EXISTS users (
            id INTEGER PRIMARY KEY,
            username TEXT NOT NULL UNIQUE COLLATE NOCASE,
            password_hash TEXT NOT NULL,
            role TEXT NOT NULL CHECK (role IN ('student', 'admin')),
            student_id INTEGER UNIQUE REFERENCES students(id),
            CHECK ((role = 'student' AND student_id IS NOT NULL) OR
                   (role = 'admin' AND student_id IS NULL))
        );
        CREATE TABLE IF NOT EXISTS sessions (
            token_hash TEXT PRIMARY KEY,
            user_id INTEGER NOT NULL REFERENCES users(id) ON DELETE CASCADE,
            created_at INTEGER NOT NULL,
            expires_at INTEGER NOT NULL
        );
        CREATE INDEX IF NOT EXISTS idx_sessions_expires_at ON sessions(expires_at);

        CREATE TABLE IF NOT EXISTS user_sessions_log (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            user_id INTEGER NOT NULL REFERENCES users(id) ON DELETE CASCADE,
            login_time INTEGER NOT NULL,
            logout_time INTEGER,
            last_active_time INTEGER NOT NULL,
            duration_seconds INTEGER NOT NULL DEFAULT 0,
            is_active INTEGER NOT NULL DEFAULT 1
        );
        CREATE INDEX IF NOT EXISTS idx_user_sessions_log_user_id ON user_sessions_log(user_id);
        CREATE INDEX IF NOT EXISTS idx_user_sessions_log_login_time ON user_sessions_log(login_time);

        CREATE TABLE IF NOT EXISTS user_activities (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            user_id INTEGER NOT NULL REFERENCES users(id) ON DELETE CASCADE,
            session_log_id INTEGER REFERENCES user_sessions_log(id) ON DELETE SET NULL,
            activity_type TEXT NOT NULL CHECK (activity_type IN ('login', 'logout', 'page_view', 'action', 'chat_query')),
            page TEXT,
            action_name TEXT,
            created_at INTEGER NOT NULL
        );
        CREATE INDEX IF NOT EXISTS idx_user_activities_user_id ON user_activities(user_id);
        CREATE INDEX IF NOT EXISTS idx_user_activities_type ON user_activities(activity_type);
        CREATE INDEX IF NOT EXISTS idx_user_activities_created_at ON user_activities(created_at);

        CREATE TABLE IF NOT EXISTS daily_usage_summaries (
            summary_date TEXT PRIMARY KEY,
            total_active_users INTEGER NOT NULL DEFAULT 0,
            total_sessions INTEGER NOT NULL DEFAULT 0,
            total_page_views INTEGER NOT NULL DEFAULT 0,
            total_chat_queries INTEGER NOT NULL DEFAULT 0,
            avg_duration_seconds REAL NOT NULL DEFAULT 0.0,
            updated_at INTEGER NOT NULL
        );
    )SQL");

    sqlite3_stmt *checkStmt = nullptr;
    bool hasSessionLogId = false;
    if (sqlite3_prepare_v2(db, "PRAGMA table_info(sessions);", -1, &checkStmt, nullptr) == SQLITE_OK) {
        while (sqlite3_step(checkStmt) == SQLITE_ROW) {
            const char *colName = reinterpret_cast<const char *>(sqlite3_column_text(checkStmt, 1));
            if (colName && std::string(colName) == "session_log_id") {
                hasSessionLogId = true;
                break;
            }
        }
        sqlite3_finalize(checkStmt);
    }
    if (!hasSessionLogId) {
        char *alterErr = nullptr;
        sqlite3_exec(db, "ALTER TABLE sessions ADD COLUMN session_log_id INTEGER REFERENCES user_sessions_log(id) ON DELETE SET NULL;", nullptr, nullptr, &alterErr);
        if (alterErr) {
            sqlite3_free(alterErr);
        }
    }

    Execute(db, R"SQL(
        INSERT OR IGNORE INTO students
            (id, student_number, full_name, email, department, year, phone)
        VALUES
            (1, 'EDU-2026-001', 'Aarav Sharma', 'aarav.sharma@example.edu',
             'Computer Science', 2, '9000000001'),
            (2, 'EDU-2026-002', 'Meera Patel', 'meera.patel@example.edu',
             'Computer Science', 2, '9000000002'),
            (3, 'CS2024001', 'Rahul Kumar', 'rahul.kumar@example.com',
             'Computer Science', 2, '9876543210'),
            (4, 'CS2024002', 'Priya Sharma', 'priya.sharma@example.com',
             'Computer Science', 2, '9876543211'),
            (5, 'CS2024003', 'Aman Singh', 'aman.singh@example.com',
             'Computer Science', 2, '9876543212'),
            (6, 'CS2024004', 'Neha Verma', 'neha.verma@example.com',
             'Computer Science', 2, '9876543213'),
            (7, 'CS2024005', 'Rohit Gupta', 'rohit.gupta@example.com',
             'Computer Science', 2, '9876543214');

        INSERT OR IGNORE INTO attendance
            (id, student_id, course_code, course_name, class_date, status)
        VALUES
            (1, 1, 'CS201', 'Data Structures', '2026-10-20', 'present'),
            (2, 1, 'CS201', 'Data Structures', '2026-10-21', 'present'),
            (3, 1, 'MA202', 'Discrete Mathematics', '2026-10-22', 'absent'),
            (4, 1, 'CS201', 'Data Structures', '2026-10-23', 'late'),
            (5, 2, 'CS201', 'Data Structures', '2026-10-20', 'present'),
            (6, 3, 'CS201', 'Data Structures', '2026-10-24', 'present'),
            (7, 3, 'MA202', 'Discrete Mathematics', '2026-10-25', 'present'),
            (8, 3, 'CS203', 'Database Systems', '2026-10-26', 'late'),
            (9, 4, 'CS201', 'Data Structures', '2026-10-24', 'present'),
            (10, 4, 'MA202', 'Discrete Mathematics', '2026-10-25', 'absent'),
            (11, 4, 'CS203', 'Database Systems', '2026-10-26', 'present'),
            (12, 5, 'CS201', 'Data Structures', '2026-10-24', 'present'),
            (13, 5, 'MA202', 'Discrete Mathematics', '2026-10-25', 'present'),
            (14, 5, 'CS203', 'Database Systems', '2026-10-26', 'present'),
            (15, 6, 'CS201', 'Data Structures', '2026-10-24', 'late'),
            (16, 6, 'MA202', 'Discrete Mathematics', '2026-10-25', 'present'),
            (17, 6, 'CS203', 'Database Systems', '2026-10-26', 'present'),
            (18, 7, 'CS201', 'Data Structures', '2026-10-24', 'present'),
            (19, 7, 'MA202', 'Discrete Mathematics', '2026-10-25', 'present'),
            (20, 7, 'CS203', 'Database Systems', '2026-10-26', 'absent');

        INSERT OR IGNORE INTO exam_results
            (id, student_id, course_code, course_name, exam_name, exam_date, score, max_score)
        VALUES
            (1, 1, 'CS201', 'Data Structures', 'Midterm', '2026-10-10', 84, 100),
            (2, 1, 'MA202', 'Discrete Mathematics', 'Quiz 1', '2026-10-15', 18, 20),
            (3, 2, 'CS201', 'Data Structures', 'Midterm', '2026-10-10', 91, 100),
            (4, 3, 'CS201', 'Data Structures', 'Midterm', '2026-10-10', 86, 100),
            (5, 4, 'MA202', 'Discrete Mathematics', 'Quiz 1', '2026-10-15', 17, 20),
            (6, 5, 'CS203', 'Database Systems', 'Midterm', '2026-10-18', 89, 100),
            (7, 6, 'CS201', 'Data Structures', 'Midterm', '2026-10-10', 82, 100),
            (8, 7, 'MA202', 'Discrete Mathematics', 'Quiz 1', '2026-10-15', 16, 20);

        INSERT OR IGNORE INTO fees
            (id, student_id, description, amount, due_date, status)
        VALUES
            (1, 1, 'Semester tuition', 25000, '2026-11-15', 'pending'),
            (2, 1, 'Library fee', 1500, '2026-09-30', 'paid'),
            (3, 2, 'Semester tuition', 25000, '2026-11-15', 'pending'),
            (4, 3, 'Semester tuition', 25000, '2026-11-15', 'pending'),
            (5, 3, 'Library fee', 1500, '2026-09-30', 'paid'),
            (6, 4, 'Semester tuition', 25000, '2026-11-15', 'pending'),
            (7, 4, 'Library fee', 1500, '2026-09-30', 'paid'),
            (8, 5, 'Semester tuition', 25000, '2026-11-15', 'pending'),
            (9, 5, 'Library fee', 1500, '2026-09-30', 'paid'),
            (10, 6, 'Semester tuition', 25000, '2026-11-15', 'pending'),
            (11, 6, 'Library fee', 1500, '2026-09-30', 'paid'),
            (12, 7, 'Semester tuition', 25000, '2026-11-15', 'pending'),
            (13, 7, 'Library fee', 1500, '2026-09-30', 'paid');

        INSERT OR IGNORE INTO timetable
            (id, department, year, day_of_week, start_time, end_time,
             course_code, course_name, room)
        VALUES
            (1, 'Computer Science', 2, 'Monday', '09:00', '10:00',
             'CS201', 'Data Structures', 'Block A - 201'),
            (2, 'Computer Science', 2, 'Monday', '10:15', '11:15',
             'MA202', 'Discrete Mathematics', 'Block B - 105'),
            (3, 'Computer Science', 2, 'Wednesday', '09:00', '10:00',
             'CS203', 'Database Systems', 'Lab 3');

        INSERT OR IGNORE INTO announcements (id, title, message, published_at)
        VALUES
            (1, 'Library hours', 'The central library is open until 8 PM this week.',
             '2026-10-20T09:00:00'),
            (2, 'Project showcase', 'Student project registrations close on November 10.',
             '2026-10-22T12:30:00');
    )SQL");

    SeedAllFaqs(db);

    g_demoMode = std::getenv("EDUMIND_DEMO_MODE") &&
                 std::string(std::getenv("EDUMIND_DEMO_MODE")) == "1";
    if (g_demoMode) {
        const char *adminPassword = std::getenv("EDUMIND_DEMO_ADMIN_PASSWORD");
        const char *studentPassword = std::getenv("EDUMIND_DEMO_STUDENT_PASSWORD");
        if (!adminPassword || !studentPassword ||
            std::string(adminPassword).size() < 12 ||
            std::string(studentPassword).size() < 12) {
            throw std::runtime_error(
                "Demo mode requires EDUMIND_DEMO_ADMIN_PASSWORD and "
                "EDUMIND_DEMO_STUDENT_PASSWORD of at least 12 characters");
        }

        SeedDemoAccount(db, "admin", adminPassword, "admin", 0);
        const json students = QueryRows(db, "SELECT id, student_number FROM students;");
        for (const auto &student : students) {
            SeedDemoAccount(db, student.at("student_number").get<std::string>(),
                            studentPassword, "student",
                            student.at("id").get<int>());
        }
    }
}

void SetJsonResponse(httplib::Response &response, int status, const json &body) {
    response.status = status;
    response.set_content(body.dump(), "application/json; charset=utf-8");
}

void SetError(httplib::Response &response, int status, const std::string &message) {
    SetJsonResponse(response, status, {{"error", message}});
}

struct AuthenticatedUser {
    int id = 0;
    std::string username;
    std::string role;
    int studentId = 0;
    std::string tokenHash;
    int sessionLogId = 0;
};

std::string SessionCookie(const httplib::Request &request) {
    const std::string cookies = request.get_header_value("Cookie");
    std::size_t start = 0;
    while (start < cookies.size()) {
        const std::size_t end = cookies.find(';', start);
        const std::string part = cookies.substr(
            start, end == std::string::npos ? std::string::npos : end - start);
        const std::size_t equals = part.find('=');
        if (equals != std::string::npos) {
            std::size_t nameStart = 0;
            while (nameStart < equals && part[nameStart] == ' ') {
                ++nameStart;
            }
            if (part.compare(nameStart, equals - nameStart, kSessionCookieName) == 0) {
                return part.substr(equals + 1);
            }
        }
        if (end == std::string::npos) {
            break;
        }
        start = end + 1;
    }
    return "";
}

void SetSessionCookie(httplib::Response &response, const std::string &token,
                      bool clear = false) {
    std::string cookie = std::string(kSessionCookieName) + "=" +
                         (clear ? "" : token) +
                         "; HttpOnly; SameSite=Lax; Path=/; Max-Age=" +
                         (clear ? "0" : std::to_string(kSessionLifetimeSeconds));
    if (g_cookieSecure) {
        cookie += "; Secure";
    }
    response.set_header("Set-Cookie", cookie);
}

json PublicUser(const AuthenticatedUser &user) {
    return {{"id", user.id},
            {"username", user.username},
            {"role", user.role},
            {"student_id", user.role == "student" ? json(user.studentId) : json(nullptr)}};
}

bool RequireAuthenticatedUser(const httplib::Request &request,
                              httplib::Response &response,
                              AuthenticatedUser &user) {
    const std::string token = SessionCookie(request);
    if (token.size() != 64 ||
        !std::all_of(token.begin(), token.end(), [](unsigned char character) {
            return std::isxdigit(character) != 0;
        })) {
        SetError(response, 401, "Authentication required");
        return false;
    }

    try {
        user.tokenHash = HashSessionToken(token);
        const std::int64_t now = static_cast<std::int64_t>(std::time(nullptr));
        Database db(g_databasePath);
        const json sessions = QueryRows(
            db.get(),
            "SELECT u.id, u.username, u.role, u.student_id, s.session_log_id FROM sessions s "
            "JOIN users u ON u.id = s.user_id "
            "WHERE s.token_hash = ? AND s.expires_at > ?;",
            [&user, now](sqlite3_stmt *statement) {
                BindText(statement, 1, user.tokenHash);
                BindInt64(statement, 2, now);
            });
        if (sessions.empty()) {
            SetError(response, 401, "Session is invalid or expired");
            return false;
        }
        user.id = sessions.front().at("id").get<int>();
        user.username = sessions.front().at("username").get<std::string>();
        user.role = sessions.front().at("role").get<std::string>();
        user.studentId = sessions.front().at("student_id").is_null()
                             ? 0
                             : sessions.front().at("student_id").get<int>();
        user.sessionLogId = (sessions.front().contains("session_log_id") && !sessions.front().at("session_log_id").is_null())
                                ? sessions.front().at("session_log_id").get<int>()
                                : 0;
        return true;
    } catch (const std::exception &error) {
        std::cerr << "Authentication error: " << error.what() << '\n';
        SetError(response, 500, "Could not verify session");
        return false;
    }
}

void TouchSessionActive(sqlite3 *db, int sessionLogId, std::int64_t now) {
    if (sessionLogId <= 0) {
        return;
    }
    try {
        ExecuteBound(db,
                     "UPDATE user_sessions_log SET last_active_time = ?, "
                     "duration_seconds = MAX(0, ? - login_time) "
                     "WHERE id = ? AND is_active = 1;",
                     [sessionLogId, now](sqlite3_stmt *stmt) {
                         BindInt64(stmt, 1, now);
                         BindInt64(stmt, 2, now);
                         BindInt(stmt, 3, sessionLogId);
                     });
    } catch (const std::exception &e) {
        std::cerr << "TouchSessionActive warning: " << e.what() << '\n';
    }
}

void RecordActivity(sqlite3 *db, int userId, int sessionLogId,
                    const std::string &activityType,
                    const std::string &page,
                    const std::string &actionName,
                    std::int64_t now) {
    try {
        ExecuteBound(db,
                     "INSERT INTO user_activities (user_id, session_log_id, activity_type, page, action_name, created_at) "
                     "VALUES (?, ?, ?, ?, ?, ?);",
                     [userId, sessionLogId, &activityType, &page, &actionName, now](sqlite3_stmt *stmt) {
                         BindInt(stmt, 1, userId);
                         if (sessionLogId > 0) {
                             BindInt(stmt, 2, sessionLogId);
                         } else {
                             sqlite3_bind_null(stmt, 2);
                         }
                         BindText(stmt, 3, activityType);
                         if (!page.empty()) {
                             BindText(stmt, 4, page);
                         } else {
                             sqlite3_bind_null(stmt, 4);
                         }
                         if (!actionName.empty()) {
                             BindText(stmt, 5, actionName);
                         } else {
                             sqlite3_bind_null(stmt, 5);
                         }
                         BindInt64(stmt, 6, now);
                     });
    } catch (const std::exception &e) {
        std::cerr << "RecordActivity warning: " << e.what() << '\n';
    }
}

void SyncDailyUsageSummaries(sqlite3 *db, std::int64_t now) {
    try {
        ExecuteBound(db, R"SQL(
            INSERT INTO daily_usage_summaries (
                summary_date, total_active_users, total_sessions,
                total_page_views, total_chat_queries, avg_duration_seconds, updated_at
            )
            SELECT
                d.date_str AS summary_date,
                COALESCE(act.active_users, 0) AS total_active_users,
                COALESCE(sess.total_sessions, 0) AS total_sessions,
                COALESCE(act.page_views, 0) AS total_page_views,
                COALESCE(act.chat_queries, 0) AS total_chat_queries,
                COALESCE(sess.avg_duration, 0.0) AS avg_duration_seconds,
                ? AS updated_at
            FROM (
                SELECT DISTINCT strftime('%Y-%m-%d', created_at, 'unixepoch', 'localtime') AS date_str
                FROM user_activities
                UNION
                SELECT DISTINCT strftime('%Y-%m-%d', login_time, 'unixepoch', 'localtime') AS date_str
                FROM user_sessions_log
            ) d
            LEFT JOIN (
                SELECT
                    strftime('%Y-%m-%d', created_at, 'unixepoch', 'localtime') AS date_str,
                    COUNT(DISTINCT user_id) AS active_users,
                    SUM(CASE WHEN activity_type = 'page_view' THEN 1 ELSE 0 END) AS page_views,
                    SUM(CASE WHEN activity_type = 'chat_query' THEN 1 ELSE 0 END) AS chat_queries
                FROM user_activities
                GROUP BY date_str
            ) act ON d.date_str = act.date_str
            LEFT JOIN (
                SELECT
                    strftime('%Y-%m-%d', login_time, 'unixepoch', 'localtime') AS date_str,
                    COUNT(*) AS total_sessions,
                    AVG(CASE WHEN duration_seconds > 0 THEN duration_seconds ELSE 0 END) AS avg_duration
                FROM user_sessions_log
                GROUP BY date_str
            ) sess ON d.date_str = sess.date_str
            WHERE d.date_str IS NOT NULL
            ON CONFLICT(summary_date) DO UPDATE SET
                total_active_users = excluded.total_active_users,
                total_sessions = excluded.total_sessions,
                total_page_views = excluded.total_page_views,
                total_chat_queries = excluded.total_chat_queries,
                avg_duration_seconds = excluded.avg_duration_seconds,
                updated_at = excluded.updated_at;
        )SQL",
        [now](sqlite3_stmt *stmt) {
            BindInt64(stmt, 1, now);
        });
    } catch (const std::exception &e) {
        std::cerr << "SyncDailyUsageSummaries warning: " << e.what() << '\n';
    }
}

bool AuthorizeStudent(const AuthenticatedUser &user, int studentId,
                      httplib::Response &response) {
    if (user.role != "admin" &&
        (user.role != "student" || user.studentId != studentId)) {
        SetError(response, 403, "You are not allowed to access this student's records");
        return false;
    }
    return true;
}

bool IsValidHostnameHeader(const std::string &host) {
    if (host.empty() || host.size() > 253) {
        return false;
    }
    for (unsigned char ch : host) {
        const bool allowed = (std::isalnum(ch) != 0) || ch == '.' || ch == '-' || ch == ':';
        if (!allowed) {
            return false;
        }
    }
    return true;
}

bool MatchesHttpsHost(const std::string &origin, const std::string &host) {
    if (!IsValidHostnameHeader(host)) {
        return false;
    }
    return origin == ("https://" + host);
}

bool IsAllowedFrontendOrigin(const httplib::Request &request, const std::string &origin) {
    if (origin.empty()) {
        return true;
    }
    if (!g_frontendOrigin.empty() && origin == g_frontendOrigin) {
        return true;
    }
    static const std::vector<std::string> localOrigins = {
        "http://127.0.0.1:5173",
        "http://localhost:5173",
        "http://127.0.0.1:5174",
        "http://localhost:5174",
        "http://127.0.0.1:4173",
        "http://localhost:4173",
        "http://127.0.0.1:3000",
        "http://localhost:3000"
    };
    for (const auto &allowed : localOrigins) {
        if (origin == allowed) {
            return true;
        }
    }

    // Same-origin HTTPS validation for Vercel deployment hosts
    if (origin.rfind("https://", 0) == 0) {
        static const char *vercelHostEnvVars[] = {
            "VERCEL_URL",
            "VERCEL_BRANCH_URL",
            "VERCEL_PROJECT_PRODUCTION_URL"
        };
        for (const char *envName : vercelHostEnvVars) {
            const char *envHost = std::getenv(envName);
            if (envHost && MatchesHttpsHost(origin, envHost)) {
                return true;
            }
        }

        const std::string forwardedProto = request.get_header_value("X-Forwarded-Proto");
        if (forwardedProto.empty() || forwardedProto == "https") {
            std::string forwardedHost = request.get_header_value("X-Forwarded-Host");
            const std::size_t commaPos = forwardedHost.find(',');
            if (commaPos != std::string::npos) {
                forwardedHost = forwardedHost.substr(0, commaPos);
            }
            while (!forwardedHost.empty() && forwardedHost.back() == ' ') {
                forwardedHost.pop_back();
            }
            if (!forwardedHost.empty() && MatchesHttpsHost(origin, forwardedHost)) {
                return true;
            }
            const std::string hostHeader = request.get_header_value("Host");
            if (!hostHeader.empty() && MatchesHttpsHost(origin, hostHeader)) {
                return true;
            }
        }
    }
    return false;
}

bool IsAllowedOrigin(const httplib::Request &request, httplib::Response &response) {
    const std::string origin = request.get_header_value("Origin");
    if (!origin.empty() && !IsAllowedFrontendOrigin(request, origin)) {
        SetError(response, 403, "Request origin is not allowed");
        return false;
    }
    return true;
}

bool AllowLoginAttempt(const std::string &remoteAddress) {
    const std::time_t now = std::time(nullptr);
    std::lock_guard<std::mutex> lock(g_loginAttemptsMutex);
    auto attempt = g_loginAttempts.find(remoteAddress);
    if (attempt == g_loginAttempts.end()) {
        if (g_loginAttempts.size() >= 4096) {
            for (auto entry = g_loginAttempts.begin(); entry != g_loginAttempts.end();) {
                if (now - entry->second.startedAt >= 60) {
                    entry = g_loginAttempts.erase(entry);
                } else {
                    ++entry;
                }
            }
        }
        if (g_loginAttempts.size() >= 4096) {
            return false;
        }
        attempt = g_loginAttempts.emplace(remoteAddress, LoginAttemptWindow{now, 0}).first;
    }

    if (now - attempt->second.startedAt >= 60) {
        attempt->second = LoginAttemptWindow{now, 0};
    }
    if (attempt->second.count >= 10) {
        return false;
    }
    ++attempt->second.count;
    return true;
}

int ParseStudentId(const httplib::Request &request) {
    const std::string value = request.matches[1];
    if (value.empty() || value.front() == '0') {
        throw ClientInputError("Student ID must be a positive integer");
    }

    std::size_t parsed = 0;
    long long id = 0;
    try {
        id = std::stoll(value, &parsed);
    } catch (const std::out_of_range &) {
        throw ClientInputError("Student ID is out of range");
    }
    if (parsed != value.size() || id > std::numeric_limits<int>::max()) {
        throw ClientInputError("Student ID is out of range");
    }
    return static_cast<int>(id);
}

json GetStudent(sqlite3 *db, int studentId) {
    const json students = QueryRows(
        db, "SELECT id, student_number, full_name, email, department, year, phone "
            "FROM students WHERE id = ?;",
        [studentId](sqlite3_stmt *statement) { BindInt(statement, 1, studentId); });
    return students.empty() ? json() : students.front();
}

std::string Lowercase(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(),
                   [](unsigned char character) {
                       return character < 0x80 ? static_cast<char>(std::tolower(character)) : static_cast<char>(character);
                   });
    return value;
}

std::string StringReplaceAll(std::string str, const std::string &from, const std::string &to) {
    if (from.empty()) return str;
    std::size_t startPos = 0;
    while ((startPos = str.find(from, startPos)) != std::string::npos) {
        str.replace(startPos, from.length(), to);
        startPos += to.length();
    }
    return str;
}

std::string NormalizeText(const std::string &value) {
    std::string lower = Lowercase(value);
    lower = StringReplaceAll(lower, "time table", "timetable");
    lower = StringReplaceAll(lower, "roll number", "rollnumber");
    lower = StringReplaceAll(lower, "roll num", "rollnumber");
    lower = StringReplaceAll(lower, "roll no", "rollnumber");
    lower = StringReplaceAll(lower, "ai-ds", "aids");
    lower = StringReplaceAll(lower, "ai ds", "aids");
    lower = StringReplaceAll(lower, "head of department", "hod");
    lower = StringReplaceAll(lower, "anti ragging", "antiragging");
    lower = StringReplaceAll(lower, "anti-ragging", "antiragging");

    std::string normalized;
    normalized.reserve(lower.size());
    bool previousWasSpace = true;
    for (unsigned char character : lower) {
        if (std::isalnum(character) || character >= 0x80) {
            normalized.push_back(static_cast<char>(character));
            previousWasSpace = false;
        } else if (!previousWasSpace) {
            normalized.push_back(' ');
            previousWasSpace = true;
        }
    }
    if (!normalized.empty() && normalized.back() == ' ') {
        normalized.pop_back();
    }
    return normalized;
}

std::string CanonicalWord(const std::string &word) {
    if (word == "attend" || word == "attends" || word == "attended" ||
        word == "attending" || word == "present" || word == "presence" ||
        word == "atendance" || word == "attendence" || word == "attandence" ||
        word == "attandance" || word == "haziri" || word == "haaziri" ||
        word == "haajiri" || word == "upsthiti" || word == "upastithi" ||
        word == "upasthiti" || word == "उपस्थिति" || word == "हाजिरी") {
        return "attendance";
    }
    if (word == "fees" || word == "tuition" || word == "payment" ||
        word == "payments" || word == "pay" || word == "paid" ||
        word == "paying" || word == "dues" || word == "balance" ||
        word == "shulk" || word == "baki" || word == "bakaya" ||
        word == "fe" || word == "fes" || word == "फीस" || word == "शुल्क") {
        return "fee";
    }
    if (word == "exams" || word == "test" || word == "tests" ||
        word == "examination" || word == "examinations" || word == "examn" ||
        word == "examin" || word == "pariksha" || word == "preecsha" ||
        word == "imtihan" || word == "परीक्षा") {
        return "exam";
    }
    if (word == "results" || word == "mark" || word == "marks" ||
        word == "grade" || word == "grades" || word == "score" ||
        word == "scores" || word == "nateeje" ||
        word == "parinaam" || word == "परिणाम" || word == "अंक") {
        return "result";
    }
    if (word == "timetables" || word == "schedule" || word == "schedules" ||
        word == "time-table" || word == "timtable" || word == "shedule" || word == "schedul" ||
        word == "samaysarni" || word == "समय सारणी" || word == "टाइम टेबल") {
        return "timetable";
    }
    if (word == "timings" || word == "timing" || word == "time") {
        return "timing";
    }
    if (word == "books" || word == "book" || word == "librry" ||
        word == "libary" || word == "pustakalay" || word == "kitab" ||
        word == "kitabein" || word == "pustak" || word == "पुस्तकालय") {
        return "library";
    }
    if (word == "classes" || word == "lecture" || word == "lectures" ||
        word == "period" || word == "periods" || word == "कक्षा") {
        return "class";
    }
    if (word == "placement" || word == "placements" || word == "placmnt" ||
        word == "placemnt" || word == "naukri" || word == "job" ||
        word == "jobs" || word == "प्लेसमेंट") {
        return "placement";
    }
    if (word == "internship" || word == "internships" || word == "intership" ||
        word == "intern" || word == "इंटर्नशिप") {
        return "internship";
    }
    if (word == "resume" || word == "resum" || word == "cv" || word == "biodata" ||
        word == "रेज़्यूमे") {
        return "resume";
    }
    if (word == "teacher" || word == "teachers" || word == "faculty" ||
        word == "faculties" || word == "prof" || word == "proff" ||
        word == "professor" || word == "professors" || word == "shikshak" ||
        word == "adhyapak" || word == "शिक्षक") {
        return "teacher";
    }
    if (word == "hod" || word == "head" || word == "vibhadhyaksh" ||
        word == "departmenthead" || word == "विभागाध्यक्ष") {
        return "hod";
    }
    if (word == "department" || word == "dept" || word == "departments" ||
        word == "vibhaag" || word == "vibhag" || word == "विभाग") {
        return "department";
    }
    if (word == "subject" || word == "subjects" || word == "course" ||
        word == "courses" || word == "vishay" || word == "विषय") {
        return "subject";
    }
    if (word == "classroom" || word == "classrooms" || word == "room" ||
        word == "rooms" || word == "lab" || word == "labs" ||
        word == "kamra" || word == "कमरा") {
        return "classroom";
    }
    if (word == "assignment" || word == "assignments" || word == "asgn" ||
        word == "asgmt" || word == "asgmnt" || word == "assignmnt" ||
        word == "homework" || word == "असाइनमेंट") {
        return "assignment";
    }
    if (word == "practical" || word == "practicals" || word == "pracs" ||
        word == "prac" || word == "pract" || word == "practicle" ||
        word == "lab" || word == "labs" || word == "प्रयोगशाला") {
        return "practical";
    }
    if (word == "syllabus" || word == "syllbus" || word == "sylabus" ||
        word == "curriculum" || word == "pathyakram" || word == "पाठ्यक्रम") {
        return "syllabus";
    }
    if (word == "project" || word == "projects" || word == "mini-project" ||
        word == "capstone" || word == "परियोजना") {
        return "project";
    }
    if (word == "hostel" || word == "hostle" || word == "chhatravas" ||
        word == "छात्रावास") {
        return "hostel";
    }
    if (word == "holiday" || word == "holidays" || word == "chutti" ||
        word == "chhutti" || word == "avkaash" || word == "छुट्टी") {
        return "holiday";
    }
    if (word == "announcement" || word == "announcements" || word == "notice" ||
        word == "notices" || word == "suchna" || word == "soochana" ||
        word == "ghoshna" || word == "circular" || word == "सूचना") {
        return "announcement";
    }
    if (word == "scholarship" || word == "scholarships" || word == "chhatravritti" ||
        word == "छात्रवृत्ति") {
        return "scholarship";
    }
    if (word == "detention" || word == "detain" || word == "detained" ||
        word == "shortage" || word == "short" || word == "अवरोधन") {
        return "detention";
    }
    if (word == "eligible" || word == "eligibility" || word == "yogyata" || word == "patra") {
        return "eligible";
    }
    if (word == "allowed" || word == "allow" || word == "permission" || word == "permit") {
        return "allowed";
    }
    if (word == "dbms") {
        return "database";
    }
    if (word == "nxt") {
        return "next";
    }
    if (word == "reslt") {
        return "result";
    }
    if (word == "pendng") {
        return "pending";
    }
    if (word == "cpp" || word == "cplusplus") {
        return "c++";
    }
    if (word == "py") {
        return "python";
    }
    if (word == "js") {
        return "javascript";
    }
    return word;
}

std::string CanonicalizeText(const std::string &value) {
    std::istringstream words(NormalizeText(value));
    std::string word;
    std::string canonical;
    while (words >> word) {
        if (!canonical.empty()) {
            canonical.push_back(' ');
        }
        canonical += CanonicalWord(word);
    }
    return canonical;
}

bool IsStopWord(const std::string &word) {
    static const std::vector<std::string> stopWords = {
        "a", "an", "and", "are", "can", "did", "do", "does", "for", "how",
        "i", "in", "is", "it", "me", "my", "of", "on", "the", "to", "was",
        "what", "when", "where", "which", "who", "with", "you", "your",
        "kya", "hai", "hain", "ka", "ke", "ki", "ko", "se", "mein", "par",
        "kare", "karna", "batao", "bataiye", "dikhao", "milega", "hoga", "bataen",
        "kuch", "bhi", "nahi", "nahin", "karta", "karti", "karte", "hota", "hoti", "hote",
        "tha", "thi", "the", "ho", "ye", "yeh", "wo", "woh", "apna", "apne", "apni",
        "raha", "rahi", "rahe", "wali", "wale", "wala", "jo", "jaise", "kripya", "please", "exist"
    };
    return std::find(stopWords.begin(), stopWords.end(), word) != stopWords.end();
}

enum class ChatIntent {
    Unknown,
    Timetable,
    Attendance,
    DetentionCheck,
    Results,
    Fees,
    NextExam,
    StudentInfo,
    Announcements,
    HodLookup,
    TeacherLookup,
    DepartmentLookup,
    SubjectLookup,
    ClassroomLookup,
    AmbiguousClarification,
    Greeting
};

struct IntentResult {
    ChatIntent intent = ChatIntent::Unknown;
    std::string extra;
};

bool IsPersonalStudentIntent(ChatIntent intent) {
    return intent == ChatIntent::Timetable ||
           intent == ChatIntent::Attendance ||
           intent == ChatIntent::DetentionCheck ||
           intent == ChatIntent::Results ||
           intent == ChatIntent::Fees ||
           intent == ChatIntent::NextExam ||
           intent == ChatIntent::StudentInfo;
}

std::size_t EditDistance(const std::string &left, const std::string &right) {
    std::vector<std::size_t> previous(right.size() + 1);
    std::vector<std::size_t> current(right.size() + 1);
    for (std::size_t index = 0; index <= right.size(); ++index) {
        previous[index] = index;
    }
    for (std::size_t row = 1; row <= left.size(); ++row) {
        current[0] = row;
        for (std::size_t column = 1; column <= right.size(); ++column) {
            current[column] = std::min(
                std::min(current[column - 1] + 1, previous[column] + 1),
                previous[column - 1] +
                    (left[row - 1] == right[column - 1] ? 0 : 1));
        }
        previous.swap(current);
    }
    return previous.back();
}

static const std::vector<std::string> HIGH_PRIORITY_TOPICS = {
    "antiragging", "ragging", "canteen", "library", "hostel", "sports", "bus", "transport",
    "wifi", "medical", "first-aid", "gym", "gymnasium", "placement", "internship",
    "resume", "scholarship", "bonafide", "transcript", "id card", "dress code",
    "uniform", "parking", "calculator", "re-evaluation", "rechecking", "backlog",
    "passing marks", "grace marks", "attendance policy", "detention policy",
    "fee receipt", "installment", "lost and found", "auditorium", "seminar hall",
    "syllabus", "curriculum", "condonation", "curfew", "discipline", "mobile", "synopsis"
};

int ScoreFaqCandidate(const std::string &canonicalQ, const std::string &rawKw) {
    const std::string canonicalKw = CanonicalizeText(rawKw);
    if (canonicalKw.empty()) return 0;

    const std::string padQ = " " + canonicalQ + " ";
    const std::string padKw = " " + canonicalKw + " ";
    if (padQ.find(padKw) != std::string::npos) {
        const int wordCount = static_cast<int>(std::count(canonicalKw.begin(), canonicalKw.end(), ' ')) + 1;
        return 1000 + wordCount * 50 + static_cast<int>(canonicalKw.size());
    }
    if (canonicalKw.size() >= 8 && padKw.find(padQ) != std::string::npos) {
        return 800 + static_cast<int>(canonicalQ.size());
    }

    std::istringstream streamKw(canonicalKw);
    std::vector<std::string> kwTokens;
    std::string tok;
    while (streamKw >> tok) {
        if (!IsStopWord(tok) && tok.size() > 1) kwTokens.push_back(tok);
    }
    if (kwTokens.empty()) return 0;

    std::istringstream streamQ(canonicalQ);
    std::vector<std::string> qTokens;
    while (streamQ >> tok) {
        if (!IsStopWord(tok) && tok.size() > 1) qTokens.push_back(tok);
    }
    if (qTokens.empty()) return 0;

    int matched = 0;
    int matchedSpecific = 0;
    for (const auto &kwToken : kwTokens) {
        bool tokenMatch = false;
        if (std::find(qTokens.begin(), qTokens.end(), kwToken) != qTokens.end()) {
            tokenMatch = true;
        } else if (kwToken.size() >= 5) {
            for (const auto &qToken : qTokens) {
                const std::size_t maxDist = kwToken.size() >= 8 ? 2 : 1;
                if (qToken.size() >= 5 && EditDistance(qToken, kwToken) <= maxDist) {
                    tokenMatch = true;
                    break;
                }
            }
        }
        if (tokenMatch) {
            ++matched;
            if (std::find(HIGH_PRIORITY_TOPICS.begin(), HIGH_PRIORITY_TOPICS.end(), kwToken) != HIGH_PRIORITY_TOPICS.end()) {
                matchedSpecific += 2;
            }
        }
    }

    if (matched == 0) return 0;
    if (kwTokens.size() == 1 && matched == 1) {
        if (std::find(HIGH_PRIORITY_TOPICS.begin(), HIGH_PRIORITY_TOPICS.end(), kwTokens[0]) == HIGH_PRIORITY_TOPICS.end()) {
            return 0;
        }
    }

    int score = (matched * 40) + (matchedSpecific * 60);
    if (matched == static_cast<int>(kwTokens.size())) score += 50;
    score += (matched * 100) / static_cast<int>(kwTokens.size());
    return score;
}

bool IsHinglishQuestion(const std::string &normalizedQuestion) {
    static const std::vector<std::string> hints = {
        "mujhe", "mera", "meri", "mere", "batao", "dikhao", "kitni",
        "kitna", "hai", "kaunsi", "kal", "kya", "do", "mein", "ke",
        "ki", "kab", "apna", "apni", "kare", "kaise", "kisko", "kahan", "kidhar", "kaun",
        "kuch", "bhi", "sawal", "sawaal", "nahi", "nahin", "karta", "karti", "karte",
        "hoga", "hain", "ulta", "seedha", "shulk", "pariksha", "nateeje"
    };
    const std::string rawQuestion = Lowercase(normalizedQuestion);
    if (rawQuestion.find("मेरी") != std::string::npos ||
        rawQuestion.find("मेरा") != std::string::npos ||
        rawQuestion.find("मेरे") != std::string::npos ||
        rawQuestion.find("मुझे") != std::string::npos ||
        rawQuestion.find("कितना") != std::string::npos ||
        rawQuestion.find("कितनी") != std::string::npos ||
        rawQuestion.find("बताओ") != std::string::npos ||
        rawQuestion.find("दिखाओ") != std::string::npos ||
        rawQuestion.find("कब") != std::string::npos ||
        rawQuestion.find("कहाँ") != std::string::npos ||
        rawQuestion.find("कौन") != std::string::npos) {
        return true;
    }
    std::istringstream words(NormalizeText(normalizedQuestion));
    std::string word;
    while (words >> word) {
        if (std::find(hints.begin(), hints.end(), word) != hints.end()) {
            return true;
        }
    }
    return false;
}

std::string DetectDeptCode(const std::string &text) {
    const std::string canonical = CanonicalizeText(text);
    const std::string raw = Lowercase(text);
    if (canonical.find("computer science") != std::string::npos ||
        canonical.find("cse") != std::string::npos ||
        raw.find(" cse ") != std::string::npos ||
        raw.find("cse") != std::string::npos) {
        return "CSE";
    }
    if (canonical.find("information technology") != std::string::npos ||
        canonical.find(" it ") != std::string::npos ||
        raw.find("it dept") != std::string::npos ||
        raw.find("it department") != std::string::npos ||
        canonical.rfind(" it") == (canonical.size() >= 3 ? canonical.size() - 3 : std::string::npos) ||
        canonical.find("it ") == 0) {
        return "IT";
    }
    if (canonical.find("electronics") != std::string::npos ||
        canonical.find("ece") != std::string::npos) {
        return "ECE";
    }
    if (canonical.find("mechanical") != std::string::npos ||
        canonical.find("mech") != std::string::npos ||
        canonical.find(" me ") != std::string::npos) {
        return "ME";
    }
    if (canonical.find("civil") != std::string::npos ||
        canonical.find(" ce ") != std::string::npos) {
        return "CE";
    }
    if (canonical.find("electrical") != std::string::npos ||
        canonical.find(" ee ") != std::string::npos) {
        return "EE";
    }
    if (canonical.find("artificial intelligence") != std::string::npos ||
        canonical.find("data science") != std::string::npos ||
        canonical.find("aids") != std::string::npos ||
        raw.find("ai-ds") != std::string::npos ||
        raw.find("ai ds") != std::string::npos) {
        return "AI-DS";
    }
    if (canonical.find("mba") != std::string::npos ||
        canonical.find("management") != std::string::npos ||
        canonical.find("business administration") != std::string::npos) {
        return "MBA";
    }
    return "";
}

IntentResult DetectChatIntent(const std::string &question) {
    const std::string canonical = CanonicalizeText(question);
    const std::string raw = Lowercase(question);

    // 0. Ambiguous single-word inputs
    std::istringstream stream(canonical);
    std::vector<std::string> tokens;
    std::string w;
    while (stream >> w) tokens.push_back(w);

    if (tokens.size() == 1) {
        const std::string &tok = tokens[0];
        if (tok == "attendance") return {ChatIntent::AmbiguousClarification, "attendance"};
        if (tok == "fee") return {ChatIntent::AmbiguousClarification, "fee"};
        if (tok == "exam") return {ChatIntent::AmbiguousClarification, "exam"};
        if (tok == "timetable") return {ChatIntent::AmbiguousClarification, "timetable"};
        if (tok == "result") return {ChatIntent::AmbiguousClarification, "result"};
        if (tok == "hod") return {ChatIntent::HodLookup, ""};
        if (tok == "teacher") return {ChatIntent::AmbiguousClarification, "teacher"};
        if (tok == "department") return {ChatIntent::DepartmentLookup, ""};
        if (tok == "help") return {ChatIntent::AmbiguousClarification, "help"};
    }

    // Standalone greetings
    if (canonical == "hi" || canonical == "hello" || canonical == "hey" ||
        canonical == "namaste" || canonical == "namaskar" || canonical == "pranam" ||
        canonical == "salam" || canonical == "good morning" || canonical == "good afternoon" ||
        canonical == "good evening" || canonical == "hola" || canonical == "greetings") {
        return {ChatIntent::Greeting, ""};
    }

    // 1. Personal Detention / Exam Attendance Eligibility Check
    const bool hasDetentionWord =
        canonical.find("detention") != std::string::npos ||
        canonical.find("detain") != std::string::npos ||
        canonical.find("shortage") != std::string::npos ||
        canonical.find("below 75") != std::string::npos ||
        canonical.find("less than 75") != std::string::npos ||
        canonical.find("under 75") != std::string::npos ||
        canonical.find("75 se kam") != std::string::npos ||
        canonical.find("75 percent se kam") != std::string::npos ||
        canonical.find("kam attendance") != std::string::npos ||
        canonical.find("attendance kam") != std::string::npos ||
        ((canonical.find("eligible") != std::string::npos ||
          canonical.find("allowed") != std::string::npos ||
          canonical.find("de sakta") != std::string::npos ||
          canonical.find("baith sakta") != std::string::npos ||
          canonical.find("sit in") != std::string::npos ||
          canonical.find("appear in") != std::string::npos) &&
         (canonical.find("exam") != std::string::npos ||
          canonical.find("semester") != std::string::npos ||
          canonical.find("paper") != std::string::npos));

    const bool isPolicyQuestion =
        canonical.find("what is the detention policy") != std::string::npos ||
        canonical.find("rules for detention") != std::string::npos ||
        canonical.find("attendance policy") != std::string::npos ||
        canonical.find("minimum attendance requirement") != std::string::npos ||
        canonical.find("what happens if attendance is below") != std::string::npos ||
        canonical.find("condonation") != std::string::npos ||
        canonical.find("medical leave") != std::string::npos;

    if (hasDetentionWord && !isPolicyQuestion) {
        return {ChatIntent::DetentionCheck, ""};
    }

    // 2. Personal Attendance
    const bool isPersonalAttendance =
        (canonical.find("attendance") != std::string::npos ||
         raw.find("उपस्थिति") != std::string::npos ||
         raw.find("हाजिरी") != std::string::npos ||
         canonical.find("attended") != std::string::npos ||
         canonical.find("haziri") != std::string::npos) &&
        (canonical.find("my") != std::string::npos ||
         canonical.find("meri") != std::string::npos ||
         canonical.find("mera") != std::string::npos ||
         canonical.find("mujhe") != std::string::npos ||
         canonical.find("percentage") != std::string::npos ||
         canonical.find("kitni") != std::string::npos ||
         canonical.find("kitna") != std::string::npos ||
         canonical.find("total") != std::string::npos ||
         canonical.find("have i") != std::string::npos ||
         canonical.find("i have") != std::string::npos ||
         canonical.find("do i") != std::string::npos ||
         canonical.find("batao") != std::string::npos ||
         canonical.find("dikhao") != std::string::npos ||
         canonical.find("what is") != std::string::npos ||
         (canonical.find("policy") == std::string::npos &&
          canonical.find("criteria") == std::string::npos &&
          canonical.find("rule") == std::string::npos &&
          canonical.find("medical") == std::string::npos &&
          canonical.find("relax") == std::string::npos));

    if (isPersonalAttendance &&
        canonical.find("policy") == std::string::npos &&
        canonical.find("criteria") == std::string::npos &&
        canonical.find("medical leave") == std::string::npos &&
        canonical.find("condonation") == std::string::npos) {
        return {ChatIntent::Attendance, ""};
    }

    // 3. Next Exam
    if (canonical.find("next exam") != std::string::npos ||
        canonical.find("upcoming exam") != std::string::npos ||
        canonical.find("agla exam") != std::string::npos ||
        canonical.find("agla test") != std::string::npos ||
        (canonical.find("exam") != std::string::npos &&
         (canonical.find("kab hai") != std::string::npos ||
          canonical.find("agla") != std::string::npos ||
          canonical.find("upcoming") != std::string::npos) &&
         canonical.find("passing") == std::string::npos)) {
        return {ChatIntent::NextExam, ""};
    }

    // 4. Personal Results
    if ((canonical.find("result") != std::string::npos ||
         canonical.find("marks") != std::string::npos ||
         canonical.find("score") != std::string::npos ||
         canonical.find("grade") != std::string::npos) &&
        (canonical.find("my") != std::string::npos ||
         canonical.find("mera") != std::string::npos ||
         canonical.find("meri") != std::string::npos ||
         canonical.find("mere") != std::string::npos ||
         canonical.find("mujhe") != std::string::npos ||
         canonical.find("batao") != std::string::npos ||
         canonical.find("dikhao") != std::string::npos ||
         canonical.find("kitna") != std::string::npos ||
         canonical.find("kitne") != std::string::npos) &&
        canonical.find("passing") == std::string::npos &&
        canonical.find("pass") == std::string::npos &&
        canonical.find("chahiye") == std::string::npos &&
        canonical.find("calculate") == std::string::npos &&
        canonical.find("formula") == std::string::npos &&
        canonical.find("rechecking") == std::string::npos &&
        canonical.find("re-evaluation") == std::string::npos &&
        canonical.find("duplicate") == std::string::npos) {
        return {ChatIntent::Results, ""};
    }

    // 5. Personal Fees
    if ((canonical.find("fee") != std::string::npos ||
         canonical.find("dues") != std::string::npos ||
         canonical.find("balance") != std::string::npos ||
         raw.find("फीस") != std::string::npos ||
         raw.find("बकाया") != std::string::npos) &&
        (canonical.find("my") != std::string::npos ||
         canonical.find("meri") != std::string::npos ||
         canonical.find("mera") != std::string::npos ||
         canonical.find("mujhe") != std::string::npos ||
         canonical.find("pending") != std::string::npos ||
         canonical.find("balance") != std::string::npos ||
         canonical.find("status") != std::string::npos ||
         canonical.find("baki") != std::string::npos ||
         canonical.find("bakaya") != std::string::npos ||
         canonical.find("kitna") != std::string::npos ||
         canonical.find("kitni") != std::string::npos ||
         canonical.find("batao") != std::string::npos ||
         canonical.find("kitne paise") != std::string::npos) &&
        canonical.find("mode") == std::string::npos &&
        canonical.find("receipt") == std::string::npos &&
        canonical.find("refund") == std::string::npos &&
        canonical.find("fine") == std::string::npos &&
        canonical.find("concession") == std::string::npos &&
        canonical.find("installment rule") == std::string::npos) {
        return {ChatIntent::Fees, ""};
    }

    // 6. Personal Timetable / Class Timing
    const bool isTimetableQuery =
        canonical.find("timetable") != std::string::npos ||
        canonical.find("time table") != std::string::npos ||
        canonical.find("samaysarni") != std::string::npos ||
        raw.find("समय सारणी") != std::string::npos ||
        raw.find("टाइम टेबल") != std::string::npos ||
        ((canonical.find("class") != std::string::npos ||
          canonical.find("lecture") != std::string::npos ||
          canonical.find("period") != std::string::npos ||
          raw.find("क्लास") != std::string::npos ||
          raw.find("कक्षा") != std::string::npos) &&
         (canonical.find("timing") != std::string::npos ||
          canonical.find("time") != std::string::npos ||
          canonical.find("schedule") != std::string::npos ||
          canonical.find("routine") != std::string::npos ||
          canonical.find("kab") != std::string::npos ||
          canonical.find("kitne baje") != std::string::npos ||
          canonical.find("kitne bje") != std::string::npos ||
          canonical.find("kal") != std::string::npos ||
          canonical.find("aaj") != std::string::npos ||
          canonical.find("today") != std::string::npos ||
          canonical.find("tomorrow") != std::string::npos ||
          canonical.find("when") != std::string::npos ||
          canonical.find("start") != std::string::npos ||
          canonical.find("shuru") != std::string::npos ||
          canonical.find("khatam") != std::string::npos ||
          canonical.find("end") != std::string::npos ||
          canonical.find("my") != std::string::npos ||
          canonical.find("mera") != std::string::npos ||
          canonical.find("meri") != std::string::npos ||
          canonical.find("mere") != std::string::npos ||
          canonical.find("batao") != std::string::npos ||
          canonical.find("dikhao") != std::string::npos ||
          canonical.find("monday") != std::string::npos ||
          canonical.find("tuesday") != std::string::npos ||
          canonical.find("wednesday") != std::string::npos ||
          canonical.find("thursday") != std::string::npos ||
          canonical.find("friday") != std::string::npos ||
          canonical.find("somwar") != std::string::npos));

    if (isTimetableQuery &&
        canonical.find("exam schedule") == std::string::npos &&
        canonical.find("exam") == std::string::npos &&
        canonical.find("pariksha") == std::string::npos &&
        canonical.find("library") == std::string::npos &&
        canonical.find("canteen") == std::string::npos &&
        canonical.find("bus") == std::string::npos &&
        canonical.find("fee") == std::string::npos) {
        return {ChatIntent::Timetable, ""};
    }

    // 7. Student Profile Info
    if (canonical.find("rollnumber") != std::string::npos ||
        canonical.find("roll number") != std::string::npos ||
        canonical.find("roll no") != std::string::npos ||
        canonical.find("student details") != std::string::npos ||
        canonical.find("student info") != std::string::npos ||
        canonical.find("my profile") != std::string::npos ||
        canonical.find("who am i") != std::string::npos ||
        ((canonical.find("profile") != std::string::npos ||
          canonical.find("email") != std::string::npos ||
          canonical.find("phone") != std::string::npos) &&
         (canonical.find("my") != std::string::npos ||
          canonical.find("meri") != std::string::npos ||
          canonical.find("mera") != std::string::npos ||
          canonical.find("registered") != std::string::npos)) ||
        (canonical.find("mera naam") != std::string::npos &&
         canonical.find("teacher") == std::string::npos) ||
        canonical.find("meri details") != std::string::npos ||
        canonical.find("meri profile") != std::string::npos) {
        return {ChatIntent::StudentInfo, ""};
    }

    // 8. HOD Lookup
    if (canonical.find("hod") != std::string::npos ||
        (canonical.find("head") != std::string::npos &&
         (canonical.find("dept") != std::string::npos ||
          canonical.find("department") != std::string::npos))) {
        const std::string dept = DetectDeptCode(question);
        return {ChatIntent::HodLookup, dept};
    }

    // 9. Teacher / Faculty Lookup
    // 9a. Teacher for subject
    if ((canonical.find("who teaches") != std::string::npos ||
         canonical.find("kaun padhata") != std::string::npos ||
         canonical.find("kon padhata") != std::string::npos ||
         canonical.find("teacher for") != std::string::npos ||
         canonical.find("faculty for") != std::string::npos ||
         canonical.find("subject teacher") != std::string::npos ||
         (canonical.find("teacher") != std::string::npos &&
          (canonical.find("data structures") != std::string::npos ||
           canonical.find("database") != std::string::npos ||
           canonical.find("dbms") != std::string::npos ||
           canonical.find("operating systems") != std::string::npos ||
           canonical.find("networks") != std::string::npos))) &&
        (canonical.find("subject") != std::string::npos ||
         canonical.find("database") != std::string::npos ||
         canonical.find("dbms") != std::string::npos ||
         canonical.find("data structures") != std::string::npos ||
         canonical.find("operating systems") != std::string::npos ||
         canonical.find("networks") != std::string::npos ||
         canonical.find("programming") != std::string::npos ||
         canonical.find("c++") != std::string::npos ||
         canonical.find("mathematics") != std::string::npos ||
         canonical.find("algorithms") != std::string::npos ||
         canonical.find("cloud") != std::string::npos ||
         canonical.find("web") != std::string::npos ||
         canonical.find("circuits") != std::string::npos ||
         canonical.find("civil") != std::string::npos ||
         canonical.find("mechanical") != std::string::npos ||
         canonical.find("electrical") != std::string::npos ||
         canonical.find("ai") != std::string::npos ||
         canonical.find("management") != std::string::npos)) {
        return {ChatIntent::TeacherLookup, "subject"};
    }

    // 9b. Specific teacher inquiry
    static const std::vector<std::string> teacherKeywords = {
        "chandran", "kulkarni", "rathore", "deshmukh", "nambiar", "sneha", "iyer",
        "subramanian", "menon", "harish", "venkatesh", "bhupender", "choudhary",
        "rajeshwar", "mukherjee", "ganguly", "devendra", "joshi", "meenakshi",
        "banik", "chawla", "sengupta", "singhal", "mathur"
    };
    for (const auto &kw : teacherKeywords) {
        if (raw.find(kw) != std::string::npos) {
            return {ChatIntent::TeacherLookup, "teacher_name:" + kw};
        }
    }

    // 9c. Faculty members in department
    if ((canonical.find("teacher") != std::string::npos ||
         canonical.find("faculty") != std::string::npos ||
         canonical.find("professors") != std::string::npos ||
         canonical.find("adhyapak") != std::string::npos) &&
        (canonical.find("department") != std::string::npos ||
         canonical.find("dept") != std::string::npos ||
         canonical.find("in") != std::string::npos ||
         canonical.find("ke") != std::string::npos ||
         canonical.find("list") != std::string::npos)) {
        const std::string dept = DetectDeptCode(question);
        if (!dept.empty()) {
            return {ChatIntent::TeacherLookup, "dept:" + dept};
        }
    }

    // 10. Department Lookup
    if (canonical.find("department") != std::string::npos ||
        canonical.find("dept") != std::string::npos ||
        canonical.find("vibhag") != std::string::npos ||
        canonical.find("block location") != std::string::npos ||
        (canonical.find("block") != std::string::npos && !DetectDeptCode(question).empty())) {
        const std::string dept = DetectDeptCode(question);
        if (!dept.empty()) {
            return {ChatIntent::DepartmentLookup, dept};
        }
        if (canonical.find("all") != std::string::npos ||
            canonical.find("list") != std::string::npos ||
            canonical.find("how many") != std::string::npos ||
            canonical.find("kaun kaun") != std::string::npos ||
            canonical.find("list all") != std::string::npos) {
            return {ChatIntent::DepartmentLookup, ""};
        }
    }

    // 11. Subject Lookup
    if (canonical.find("syllabus") == std::string::npos &&
        canonical.find("curriculum") == std::string::npos &&
        (canonical.find("subject") != std::string::npos ||
         canonical.find("course") != std::string::npos) &&
        (canonical.find("semester") != std::string::npos ||
         canonical.find("sem") != std::string::npos ||
         canonical.find("first sem") != std::string::npos ||
         canonical.find("1st sem") != std::string::npos ||
         canonical.find("list") != std::string::npos ||
         canonical.find("padhai") != std::string::npos ||
         !DetectDeptCode(question).empty())) {
        const std::string dept = DetectDeptCode(question);
        return {ChatIntent::SubjectLookup, dept};
    }

    // 12. Classroom Lookup
    const bool isClassroomQuery =
        canonical.find("classroom") != std::string::npos ||
        canonical.find("room") != std::string::npos ||
        canonical.find("lab") != std::string::npos ||
        canonical.find("workshop") != std::string::npos ||
        raw.find("cr-") != std::string::npos ||
        raw.find("cr ") != std::string::npos ||
        raw.find("room 10") != std::string::npos ||
        raw.find("room 20") != std::string::npos ||
        raw.find("room 30") != std::string::npos ||
        raw.find("lab cs") != std::string::npos ||
        raw.find("lab ec") != std::string::npos ||
        raw.find("lab me") != std::string::npos ||
        raw.find("lab ce") != std::string::npos;

    if (isClassroomQuery) {
        static const std::vector<std::string> roomKeywords = {
            "cr-101", "cr101", "room 101", "room101",
            "cr-102", "cr102", "room 102", "room102",
            "cr-201", "cr201", "room 201", "room201",
            "cr-202", "cr202", "room 202", "room202",
            "cr-301", "cr301", "room 301", "room301",
            "lab-cs1", "lab cs1", "labcs1", "cs1",
            "lab-ec1", "lab ec1", "labec1",
            "lab-me1", "lab me1", "workshop", "mechanical workshop",
            "lab-ce1", "lab ce1", "structural lab",
            "mb-101", "mb 101", "seminar hall", "executive seminar"
        };
        for (const auto &rk : roomKeywords) {
            if (raw.find(rk) != std::string::npos) {
                return {ChatIntent::ClassroomLookup, rk};
            }
        }
    }

    // 13. Campus Announcements
    if (canonical.find("announcement") != std::string::npos ||
        canonical.find("notice") != std::string::npos ||
        canonical.find("suchna") != std::string::npos ||
        canonical.find("circular") != std::string::npos) {
        return {ChatIntent::Announcements, ""};
    }

    return {ChatIntent::Unknown, ""};
}

std::string MoneyString(double amount) {
    std::ostringstream formatted;
    formatted << "₹" << std::fixed << std::setprecision(2) << amount;
    return formatted.str();
}

int WeekdayIndex(const std::string &day) {
    static const std::vector<std::string> days = {
        "monday", "tuesday", "wednesday", "thursday",
        "friday", "saturday", "sunday"
    };
    const std::string normalized = NormalizeText(day);
    const std::vector<std::pair<std::string, int>> aliases = {
        {"mon", 0}, {"somvaar", 0}, {"somwar", 0},
        {"tue", 1}, {"tues", 1}, {"mangalvar", 1}, {"mangalvaar", 1},
        {"wed", 2}, {"budhvar", 2}, {"budhvaar", 2},
        {"thu", 3}, {"thur", 3}, {"guruvar", 3}, {"guruvaar", 3},
        {"fri", 4}, {"shukravar", 4}, {"shukravaar", 4},
        {"sat", 5}, {"shanivar", 5}, {"shanivaar", 5},
        {"sun", 6}, {"ravivar", 6}, {"ravivaar", 6}
    };
    for (std::size_t index = 0; index < days.size(); ++index) {
        if (normalized.find(days[index]) != std::string::npos) {
            return static_cast<int>(index);
        }
    }
    for (const auto &alias : aliases) {
        if (normalized.find(alias.first) != std::string::npos) {
            return alias.second;
        }
    }
    return -1;
}

int GetCurrentWeekdayIndex() {
    const std::time_t now = std::time(nullptr);
    std::tm localTime = {};
#ifdef _WIN32
    if (localtime_s(&localTime, &now) != 0) {
        return 0;
    }
#else
    if (localtime_r(&now, &localTime) == nullptr) {
        return 0;
    }
#endif
    // tm_wday in <ctime>: 0 = Sunday, 1 = Monday, ..., 6 = Saturday
    // DayName expects: 0 = Monday, 1 = Tuesday, ..., 5 = Saturday, 6 = Sunday
    return (localTime.tm_wday + 6) % 7;
}

int RequestedWeekday(const std::string &question) {
    const int explicitDay = WeekdayIndex(question);
    if (explicitDay >= 0) {
        return explicitDay;
    }
    const std::string normalized = Lowercase(CanonicalizeText(question));
    const int today = GetCurrentWeekdayIndex();
    if (normalized.find("tomorrow") != std::string::npos ||
        normalized.find("kal") != std::string::npos) {
        return (today + 1) % 7;
    }
    if (normalized.find("today") != std::string::npos ||
        normalized.find("aaj") != std::string::npos) {
        return today;
    }
    return -1;
}

std::string DayName(int index) {
    static const std::vector<std::string> days = {
        "Monday", "Tuesday", "Wednesday", "Thursday",
        "Friday", "Saturday", "Sunday"
    };
    return index >= 0 && index < static_cast<int>(days.size())
               ? days[static_cast<std::size_t>(index)]
               : "";
}

std::string BuildStudentDataAnswer(sqlite3 *db, int studentId, ChatIntent intent,
                                  const std::string &question) {
    const bool hinglish = IsHinglishQuestion(question);
    const json student = GetStudent(db, studentId);
    if (student.is_null()) {
        return hinglish ? "Yeh student record abhi available nahi hai."
                        : "This information is currently unavailable.";
    }

    if (intent == ChatIntent::StudentInfo) {
        std::ostringstream answer;
        if (hinglish) {
            answer << "Aapki registered student details:\n\n";
            answer << "• Naam: " << student.at("full_name").get<std::string>()
                   << " (Roll No: " << student.at("student_number").get<std::string>() << ")\n";
            answer << "• Course: " << student.at("department").get<std::string>()
                   << " — Semester 1 (Year " << student.at("year").get<int>() << ")\n";
            answer << "• Email: " << student.at("email").get<std::string>() << "\n";
            answer << "• Phone: " << student.at("phone").get<std::string>();
        } else {
            answer << "Here are your registered student details:\n\n";
            answer << "• Name: " << student.at("full_name").get<std::string>()
                   << " (Roll: " << student.at("student_number").get<std::string>() << ")\n";
            answer << "• Course: " << student.at("department").get<std::string>()
                   << " — Semester 1 (Year " << student.at("year").get<int>() << ")\n";
            answer << "• Email: " << student.at("email").get<std::string>() << "\n";
            answer << "• Phone: " << student.at("phone").get<std::string>();
        }
        return answer.str();
    }

    if (intent == ChatIntent::DetentionCheck) {
        const std::string dept = student.at("department").get<std::string>();
        const std::string sName = student.at("full_name").get<std::string>();
        const std::string sNum = student.at("student_number").get<std::string>();

        // 1. Fetch expected subjects for student's department
        const json deptSubjects = QueryRows(
            db, "SELECT code, name FROM subjects WHERE department_code = ? COLLATE NOCASE ORDER BY code;",
            [&dept](sqlite3_stmt *statement) {
                BindText(statement, 1, dept);
            });

        // 2. Fetch subject-wise attendance for this student
        const json attendanceRows = QueryRows(
            db, "SELECT course_code, course_name, "
                "COUNT(*) AS total_conducted, "
                "SUM(CASE WHEN LOWER(status) = 'present' THEN 1 ELSE 0 END) AS attended, "
                "SUM(CASE WHEN LOWER(status) = 'absent' THEN 1 ELSE 0 END) AS missed, "
                "SUM(CASE WHEN LOWER(status) = 'late' THEN 1 ELSE 0 END) AS late_count "
                "FROM attendance WHERE student_id = ? "
                "GROUP BY course_code, course_name ORDER BY course_code;",
            [studentId](sqlite3_stmt *statement) { BindInt(statement, 1, studentId); });

        struct SubjectStats {
            std::string code;
            std::string name;
            int totalConducted = 0;
            int attended = 0;
            int missed = 0;
            int lateCount = 0;
            double percentage = 0.0;
            bool hasClasses = false;
        };

        std::map<std::string, SubjectStats> statsMap;
        for (const auto &s : deptSubjects) {
            const std::string code = s.at("code").get<std::string>();
            const std::string name = s.at("name").get<std::string>();
            statsMap[code] = {code, name, 0, 0, 0, 0, 0.0, false};
        }

        for (const auto &r : attendanceRows) {
            const std::string code = r.at("course_code").get<std::string>();
            const std::string name = r.at("course_name").get<std::string>();
            const int total = static_cast<int>(r.at("total_conducted").get<std::int64_t>());
            const int att = static_cast<int>(r.at("attended").get<std::int64_t>());
            const int miss = static_cast<int>(r.at("missed").get<std::int64_t>());
            const int late = static_cast<int>(r.at("late_count").get<std::int64_t>());
            const double pct = total > 0 ? ((att * 100.0) / total) : 0.0;

            if (statsMap.find(code) != statsMap.end()) {
                statsMap[code].totalConducted = total;
                statsMap[code].attended = att;
                statsMap[code].missed = miss;
                statsMap[code].lateCount = late;
                statsMap[code].percentage = pct;
                statsMap[code].hasClasses = total > 0;
            } else {
                statsMap[code] = {code, name, total, att, miss, late, pct, total > 0};
            }
        }

        int totalAllConducted = 0;
        int totalAllAttended = 0;
        int totalAllMissed = 0;
        int shortageCount = 0;
        int incompleteCount = 0;
        std::vector<SubjectStats> shortageList;

        for (const auto &pair : statsMap) {
            const auto &st = pair.second;
            if (st.hasClasses) {
                totalAllConducted += st.totalConducted;
                totalAllAttended += st.attended;
                totalAllMissed += st.missed;
                if (st.percentage < 75.0) {
                    shortageCount++;
                    shortageList.push_back(st);
                }
            } else {
                incompleteCount++;
            }
        }

        const double overallPct = totalAllConducted > 0 ? ((totalAllAttended * 100.0) / totalAllConducted) : 0.0;
        const double requiredThreshold = 75.0; // Configured institutional demo threshold

        const std::string canonicalQ = CanonicalizeText(question);
        const bool showDetails = (canonicalQ.find("show detail") != std::string::npos ||
                                  canonicalQ.find("view detail") != std::string::npos ||
                                  canonicalQ.find("full detail") != std::string::npos ||
                                  canonicalQ.find("details") != std::string::npos ||
                                  canonicalQ.find("detail") != std::string::npos ||
                                  canonicalQ.find("all subject") != std::string::npos ||
                                  canonicalQ.find("har subject") != std::string::npos ||
                                  canonicalQ.find("full breakdown") != std::string::npos);

        const bool isWhyShortage = (canonicalQ.find("kyun") != std::string::npos ||
                                    canonicalQ.find("kyu") != std::string::npos ||
                                    canonicalQ.find("why") != std::string::npos ||
                                    canonicalQ.find("phir") != std::string::npos ||
                                    canonicalQ.find("fir") != std::string::npos ||
                                    canonicalQ.find("reason") != std::string::npos);

        std::ostringstream out;
        out << std::fixed << std::setprecision(2);

        // Case 1: Incomplete records
        if (totalAllConducted == 0 || (statsMap.empty() && totalAllConducted == 0)) {
            out << "Your detention status cannot be determined because attendance records are incomplete.\n\n";
            out << "• Student: " << sName << " (" << sNum << ")\n";
            out << "• Department: " << dept << " | Semester: Semester 1\n";
            out << "• Total Classes Conducted: 0 | Attended: 0 | Missed: 0\n";
            out << "• Required Attendance Threshold: " << requiredThreshold << "% (configured demo policy rule)\n";
            out << "• Next Step: " << (hinglish ? "Academic Cell se course enrollment verify karein." : "Contact the Academic Cell to verify course enrollment.");
            return out.str();
        }

        // Case 2: Specific question: "Meri 80% attendance hai, phir shortage kyun?" / "Why shortage?"
        if (isWhyShortage) {
            if (shortageCount > 0) {
                std::ostringstream shortSubjStream;
                for (std::size_t i = 0; i < shortageList.size(); ++i) {
                    if (i > 0) shortSubjStream << (i == shortageList.size() - 1 ? " and " : ", ");
                    shortSubjStream << shortageList[i].name << " (" << shortageList[i].code << ") is " << shortageList[i].percentage << "%";
                }
                if (hinglish) {
                    out << "Your overall attendance is " << overallPct << "%, which is above 75%. However, "
                        << shortSubjStream.str() << ", so you have a shortage in that subject. "
                        << "You are not officially declared detained based on this data.\n\n";
                    out << "• Reason: College policy ke mutabiq har subject mein alag se " << requiredThreshold << "% attendance anivarya hai.\n";
                    out << "• Status: Aap officially detained nahi hain (sirf subject shortage warning hai).\n";
                    out << "• Next Step: In shortage subjects ki aane wali classes regular attend karein.\n";
                    out << "• Show Details: Poori subject list ke liye 'Show details' type karein.";
                } else {
                    out << "Your overall attendance is " << overallPct << "%, which is above 75%. However, "
                        << shortSubjStream.str() << ", so you have a shortage in that subject. "
                        << "You are not officially declared detained based on this data.\n\n";
                    out << "• Reason: Institutional policy requires " << requiredThreshold << "% attendance in each individual subject.\n";
                    out << "• Status: You are not officially declared detained based on available records.\n";
                    out << "• Next Step: Attend upcoming lectures in these subjects to clear the shortage.\n";
                    out << "• Show Details: Type 'Show details' to view full subject breakdown.";
                }
                return out.str();
            } else {
                out << "You are NOT detained based on the available attendance records.\n\n";
                out << "• Overall Attendance: " << overallPct << "% (all subjects are above " << requiredThreshold << "% threshold).\n";
                out << "• Status: You do not have any subject-wise shortage.\n";
                out << "• Eligibility: You are eligible to sit in semester examinations.";
                return out.str();
            }
        }

        // Case 3: Student explicitly requested full breakdown ("Show details")
        if (showDetails) {
            if (shortageCount > 0) {
                out << "You are BELOW the required attendance threshold in these subjects.\n\n";
            } else {
                out << "You are NOT detained based on the available attendance records.\n\n";
            }
            out << "• Student: " << sName << " (" << sNum << ")\n";
            out << "• Department: " << dept << " | Semester: Semester 1\n";
            out << "• Required Attendance Threshold: " << requiredThreshold << "% (configured demo policy rule)\n\n";
            out << "Subject-Wise Attendance Breakdown (Semester 1):\n";
            for (const auto &pair : statsMap) {
                const auto &st = pair.second;
                out << "• " << st.name << " (" << st.code << "):\n";
                if (st.hasClasses) {
                    out << "  - Total Classes Conducted: " << st.totalConducted << "\n";
                    out << "  - Classes Attended: " << st.attended << "\n";
                    out << "  - Classes Missed: " << st.missed << "\n";
                    out << "  - Attendance Percentage: " << st.percentage << "%\n";
                    out << "  - Required Attendance Threshold: " << requiredThreshold << "%\n";
                    out << "  - Subject-Wise Status: " << (st.percentage >= requiredThreshold ? "ELIGIBLE" : "SHORTAGE") << "\n";
                } else {
                    out << "  - Total Classes Conducted: 0 | Status: INCOMPLETE\n";
                }
            }
            out << "\nOverall Attendance Summary:\n";
            out << "• Total Classes Conducted: " << totalAllConducted << " | Attended: " << totalAllAttended << " | Missed: " << totalAllMissed << "\n";
            out << "• Overall Attendance Percentage: " << overallPct << "%\n";
            out << "• Subjects Below 75.00%: " << shortageCount;
            return out.str();
        }

        // Case 4: Normal student query (Student-Friendly Short Response: direct answer first, 3-4 bullets max)
        if (shortageCount > 0) {
            out << "You are BELOW the required attendance threshold in these subjects:\n";
            for (const auto &st : shortageList) {
                out << "• " << st.name << " (" << st.code << "): "
                    << st.percentage << "% (Conducted: " << st.totalConducted << ", Attended: " << st.attended << ", Missed: " << st.missed << ") — SHORTAGE\n";
            }
            out << "\n";
            out << "• Overall Attendance: " << overallPct << "% (" << totalAllAttended << "/" << totalAllConducted << " classes) across Semester 1.\n";
            out << "• Required Attendance Threshold: " << requiredThreshold << "% per subject (configured demo policy rule).\n";
            out << "• Official Status: You are NOT officially declared detained based on current records.\n";
            out << "• Next Step: " << (hinglish ? "In shortage subjects ki upcoming classes regular attend karein." : "Attend upcoming lectures in shortage subjects to cross 75%.") << "\n";
            out << "• Show Details: " << (hinglish ? "Sabhi subjects ke full numbers ke liye 'Show details' type karein." : "Type 'Show details' to see full subject breakdown.");
        } else {
            out << "You are NOT detained based on the available attendance records.\n\n";
            out << "• Overall Attendance: " << overallPct << "% (" << totalAllAttended << "/" << totalAllConducted << " classes attended) - Semester 1.\n";
            out << "• Required Attendance Threshold: " << requiredThreshold << "% per subject (configured demo policy rule).\n";
            out << "• Subject-Wise Status: All " << statsMap.size() << " subjects are ELIGIBLE (above " << requiredThreshold << "% threshold).\n";
            out << "• Examination Status: You are currently eligible for semester examinations.\n";
            out << "• Show Details: " << (hinglish ? "Subject-wise details dekhne ke liye 'Show details' type karein." : "Type 'Show details' to see individual subject breakdown.");
        }

        return out.str();
    }

    if (intent == ChatIntent::Timetable) {
        const int requestedDay = RequestedWeekday(question);
        const int year = student.at("year").get<int>();
        const std::string department = student.at("department").get<std::string>();
        const json timetable = QueryRows(
            db, "SELECT day_of_week, start_time, end_time, course_name, room "
                "FROM timetable WHERE department = ? AND year = ? "
                "ORDER BY CASE day_of_week WHEN 'Monday' THEN 1 WHEN 'Tuesday' THEN 2 "
                "WHEN 'Wednesday' THEN 3 WHEN 'Thursday' THEN 4 WHEN 'Friday' THEN 5 "
                "WHEN 'Saturday' THEN 6 ELSE 7 END, start_time;",
            [&department, year](sqlite3_stmt *statement) {
                if (sqlite3_bind_text(statement, 1, department.c_str(), -1,
                                      SQLITE_TRANSIENT) != SQLITE_OK) {
                    throw std::runtime_error("Could not bind department");
                }
                BindInt(statement, 2, year);
            });
        if (timetable.empty()) {
            return hinglish ? "Aapka timetable abhi database mein available nahi hai."
                            : "Your timetable is currently unavailable in the records.";
        }
        std::ostringstream answer;
        if (requestedDay >= 0) {
            const std::string dName = DayName(requestedDay);
            const std::string qNorm = Lowercase(CanonicalizeText(question));
            const bool isTomorrow = (qNorm.find("kal") != std::string::npos ||
                                     qNorm.find("tomorrow") != std::string::npos);
            const bool isToday = (qNorm.find("aaj") != std::string::npos ||
                                  qNorm.find("today") != std::string::npos);

            std::vector<json> dayEntries;
            for (const auto &entry : timetable) {
                if (Lowercase(entry.at("day_of_week").get<std::string>()) == Lowercase(dName)) {
                    dayEntries.push_back(entry);
                }
            }

            if (dayEntries.empty()) {
                if (hinglish) {
                    answer << dName << " ko aapki koi scheduled class nahi hai (weekend/off day).\n\n"
                           << "• Department: " << department << " | Year: " << year << "\n"
                           << "• Regular Classes: Monday se Friday conduct hoti hain.\n"
                           << "• Tip: Kisi working day ka schedule dekhne ke liye 'Monday timetable' poochhein.";
                } else {
                    answer << "No classes are scheduled for " << dName << " (weekend/off day).\n\n"
                           << "• Department: " << department << " | Year: " << year << "\n"
                           << "• Regular Classes: Conducted Monday through Friday.\n"
                           << "• Tip: Ask for a working day schedule (e.g. 'Monday timetable').";
                }
                return answer.str();
            }

            if (hinglish) {
                if (isTomorrow) {
                    answer << "Kal (" << dName << ") aapki classes ka schedule:\n\n";
                } else if (isToday) {
                    answer << "Aaj (" << dName << ") aapki classes ka schedule:\n\n";
                } else {
                    answer << dName << " ke liye aapka class schedule:\n\n";
                }
                for (const auto &entry : dayEntries) {
                    answer << "• " << entry.at("start_time").get<std::string>() << " - "
                           << entry.at("end_time").get<std::string>() << ": "
                           << entry.at("course_name").get<std::string>()
                           << " (Classroom: " << entry.at("room").get<std::string>() << ")\n";
                }
                answer << "\n• Department: " << department << " | Year: " << year << "\n";
                answer << "• Schedule Note: Class shuru hone se 5 minute pehle lecture room pahuchein.";
            } else {
                if (isTomorrow) {
                    answer << "Tomorrow's class schedule (" << dName << "):\n\n";
                } else if (isToday) {
                    answer << "Today's class schedule (" << dName << "):\n\n";
                } else {
                    answer << "Your class schedule for " << dName << ":\n\n";
                }
                for (const auto &entry : dayEntries) {
                    answer << "• " << entry.at("start_time").get<std::string>() << " - "
                           << entry.at("end_time").get<std::string>() << ": "
                           << entry.at("course_name").get<std::string>()
                           << " (Classroom: " << entry.at("room").get<std::string>() << ")\n";
                }
                answer << "\n• Department: " << department << " | Year: " << year << "\n";
                answer << "• Schedule Note: Please arrive at the classroom 5 minutes before scheduled start time.";
            }
            return answer.str();
        }

        // Student did not specify a day (e.g. "Class ka time kya hai?" or "What are my class timings?")
        const int todayIdx = GetCurrentWeekdayIndex();
        const std::string todayName = DayName(todayIdx);
        std::vector<json> todayEntries;
        for (const auto &entry : timetable) {
            if (Lowercase(entry.at("day_of_week").get<std::string>()) == Lowercase(todayName)) {
                todayEntries.push_back(entry);
            }
        }

        if (!todayEntries.empty()) {
            if (hinglish) {
                answer << "Aaj (" << todayName << ") aapki classes ka schedule:\n\n";
                for (const auto &entry : todayEntries) {
                    answer << "• " << entry.at("start_time").get<std::string>() << " - "
                           << entry.at("end_time").get<std::string>() << ": "
                           << entry.at("course_name").get<std::string>()
                           << " (Classroom: " << entry.at("room").get<std::string>() << ")\n";
                }
                answer << "\n• Department: " << department << " | Year: " << year << "\n";
                answer << "• Tip: Kisi doosre din ke liye 'Kal meri classes kitne baje hain?' ya 'Tuesday timetable' poochhein.";
            } else {
                answer << "Today's class schedule (" << todayName << "):\n\n";
                for (const auto &entry : todayEntries) {
                    answer << "• " << entry.at("start_time").get<std::string>() << " - "
                           << entry.at("end_time").get<std::string>() << ": "
                           << entry.at("course_name").get<std::string>()
                           << " (Classroom: " << entry.at("room").get<std::string>() << ")\n";
                }
                answer << "\n• Department: " << department << " | Year: " << year << "\n";
                answer << "• Tip: Ask 'What time are my classes tomorrow?' or specify a day (e.g. 'Monday timetable').";
            }
            return answer.str();
        }

        // If today has no classes (e.g. Saturday or Sunday), show Monday's schedule
        const std::string mondayName = "Monday";
        std::vector<json> mondayEntries;
        for (const auto &entry : timetable) {
            if (Lowercase(entry.at("day_of_week").get<std::string>()) == Lowercase(mondayName)) {
                mondayEntries.push_back(entry);
            }
        }
        if (hinglish) {
            answer << "Aaj (" << todayName << ") koi scheduled class nahi hai.\n\n"
                   << "Agli classes " << mondayName << " ka schedule:\n";
            for (const auto &entry : mondayEntries) {
                answer << "• " << entry.at("start_time").get<std::string>() << " - "
                       << entry.at("end_time").get<std::string>() << ": "
                       << entry.at("course_name").get<std::string>()
                       << " (Classroom: " << entry.at("room").get<std::string>() << ")\n";
            }
            answer << "\n• Department: " << department << " | Year: " << year << "\n";
            answer << "• Tip: Kisi khas din ke liye 'Kal meri class kitne baje hai?' ya 'Tuesday timetable' poochhein.";
        } else {
            answer << "No classes are scheduled for today (" << todayName << ").\n\n"
                   << "Next classes schedule (" << mondayName << "):\n";
            for (const auto &entry : mondayEntries) {
                answer << "• " << entry.at("start_time").get<std::string>() << " - "
                       << entry.at("end_time").get<std::string>() << ": "
                       << entry.at("course_name").get<std::string>()
                       << " (Classroom: " << entry.at("room").get<std::string>() << ")\n";
            }
            answer << "\n• Department: " << department << " | Year: " << year << "\n";
            answer << "• Tip: Ask for a specific day (e.g. 'Monday timetable' or 'Tuesday schedule').";
        }
        return answer.str();
    }

    if (intent == ChatIntent::Attendance) {
        const json attendance = QueryRows(
            db, "SELECT status FROM attendance WHERE student_id = ?;",
            [studentId](sqlite3_stmt *statement) { BindInt(statement, 1, studentId); });
        int present = 0;
        int absent = 0;
        int late = 0;
        for (const auto &record : attendance) {
            const std::string status = record.at("status").get<std::string>();
            present += status == "present" ? 1 : 0;
            absent += status == "absent" ? 1 : 0;
            late += status == "late" ? 1 : 0;
        }
        const int total = static_cast<int>(attendance.size());
        const double percentage = total == 0 ? 0.0 : (100.0 * present / total);
        std::ostringstream answer;
        answer << std::fixed << std::setprecision(2);
        if (hinglish) {
            answer << "Aapki overall attendance " << percentage << "% (" << total << " mein se " << present << " classes upasthit) hai.\n\n";
            answer << "• Upasthit (Present): " << present << " | Anupasthit (Absent): " << absent << "\n";
            answer << "• Upasthiti Pratishat (Percentage): " << percentage << "% (Total Classes: " << total << ")\n";
            answer << "• Status: " << (percentage >= 75.0 ? "Eligible (75% requirement se upar hai)" : "Warning (75% se kam attendance hai)") << "\n";
            answer << "• Attendance Requirement: Semester exams ke liye minimum 75.00% anivarya hai.\n";
            answer << "• Show Details: Subject-wise haziri ke liye 'Show details' ya 'Am I detained?' poochhein.";
        } else {
            answer << "Your overall attendance is " << percentage << "% (" << present << "/" << total << " classes attended).\n\n";
            answer << "• Attendance Summary: " << present << " Present | " << absent << " Absent (Total: " << total << " classes)\n";
            answer << "• Attendance Percentage: " << percentage << "% (Semester 1)\n";
            answer << "• Status: " << (percentage >= 75.0 ? "Eligible (Meets 75.00% requirement)" : "Warning (Below 75.00% threshold)") << "\n";
            answer << "• Attendance Requirement: Minimum 75.00% is mandatory for semester exams.\n";
            answer << "• Show Details: Type 'Show details' or 'Am I detained?' for subject-wise attendance.";
        }
        return answer.str();
    }

    if (intent == ChatIntent::Results) {
        const json results = QueryRows(
            db, "SELECT course_name, exam_name, exam_date, score, max_score, grade "
                "FROM exam_results WHERE student_id = ? "
                "ORDER BY exam_date DESC, id DESC;",
            [studentId](sqlite3_stmt *statement) { BindInt(statement, 1, studentId); });
        if (results.empty()) {
            return hinglish ? "Aapke exam results abhi available nahi hain."
                            : "Your exam results are currently unavailable.";
        }
        double totalScore = 0.0;
        double totalMaximum = 0.0;
        for (const auto &result : results) {
            totalScore += result.at("score").get<double>();
            totalMaximum += result.at("max_score").get<double>();
        }
        const double percentage =
            totalMaximum == 0.0 ? 0.0 : (100.0 * totalScore / totalMaximum);

        const std::string canonicalQ = CanonicalizeText(question);
        const bool showDetails = (canonicalQ.find("show detail") != std::string::npos ||
                                  canonicalQ.find("details") != std::string::npos ||
                                  canonicalQ.find("detail") != std::string::npos ||
                                  canonicalQ.find("full breakdown") != std::string::npos);

        std::ostringstream answer;
        answer << std::fixed << std::setprecision(2);
        if (showDetails) {
            answer << (hinglish ? "Aapke detailed exam results:\n\n" : "Your detailed exam results:\n\n");
            for (const auto &result : results) {
                const double score = result.at("score").get<double>();
                const double maximum = result.at("max_score").get<double>();
                const std::string grade = (result.contains("grade") && !result.at("grade").is_null())
                                              ? result.at("grade").get<std::string>()
                                              : (score >= 0.4 * maximum ? "Pass" : "Fail");
                answer << "• " << result.at("course_name").get<std::string>()
                       << " (" << result.at("exam_name").get<std::string>() << "): "
                       << score << "/" << maximum
                       << " marks (Grade: " << grade << "); " << result.at("exam_date").get<std::string>() << "\n";
            }
            answer << "• Overall Percentage: " << percentage << "% | Academic Standing: "
                   << (percentage >= 40.0 ? "Passed (Good Standing)" : "Needs Improvement");
            return answer.str();
        }

        if (hinglish) {
            answer << "Aapka overall exam result " << percentage << "% (Pass - Good Standing) hai.\n\n";
            answer << "• Academic Results: Overall Percentage: " << percentage << "% (Equivalent SGPA: " << (percentage / 10.0) << ")\n";
            answer << "• Mid-Term Marks: ";
            for (std::size_t i = 0; i < std::min<std::size_t>(results.size(), 3); ++i) {
                if (i > 0) answer << ", ";
                answer << results[i].at("course_name").get<std::string>() << " (" << results[i].at("score").get<double>() << "/" << results[i].at("max_score").get<double>() << ")";
            }
            answer << "\n• Grade & Standing: Passed (Good Standing)\n";
            answer << "• Show Details: Sabhi exams ke poore number dekhne ke liye 'Show details' type karein.";
        } else {
            answer << "Your overall exam score is " << percentage << "% (Passed - Good Standing).\n\n";
            answer << "• Academic Results: Overall Percentage: " << percentage << "% (Equivalent SGPA: " << (percentage / 10.0) << ")\n";
            answer << "• Mid-Term Performance: ";
            for (std::size_t i = 0; i < std::min<std::size_t>(results.size(), 3); ++i) {
                if (i > 0) answer << ", ";
                answer << results[i].at("course_name").get<std::string>() << " (" << results[i].at("score").get<double>() << "/" << results[i].at("max_score").get<double>() << ")";
            }
            answer << "\n• Grade & Standing: Passed (Good Standing)\n";
            answer << "• Show Details: Type 'Show details' to view all individual subject grades.";
        }
        return answer.str();
    }

    if (intent == ChatIntent::Fees) {
        const json fees = QueryRows(
            db, "SELECT description, amount, due_date, status FROM fees "
                "WHERE student_id = ? ORDER BY due_date;",
            [studentId](sqlite3_stmt *statement) { BindInt(statement, 1, studentId); });
        if (fees.empty()) {
            return hinglish ? "Aapki fee details abhi available nahi hain."
                            : "Your fee details are currently unavailable.";
        }
        double total = 0.0;
        double paid = 0.0;
        double pending = 0.0;
        std::string nextDueDate;
        std::string nextDueDesc;
        double nextDueAmt = 0.0;
        for (const auto &fee : fees) {
            const double amount = fee.at("amount").get<double>();
            total += amount;
            if (fee.at("status") == "paid") {
                paid += amount;
            } else {
                pending += amount;
                if (nextDueDate.empty()) {
                    nextDueDate = fee.at("due_date").get<std::string>();
                    nextDueDesc = fee.at("description").get<std::string>();
                    nextDueAmt = amount;
                }
            }
        }
        std::ostringstream answer;
        if (hinglish) {
            if (pending > 0.0) {
                answer << "Aapki kul pending fees " << MoneyString(pending) << " hai.\n\n";
                answer << "• Fee Record: Kul Fees: " << MoneyString(total) << "\n";
                answer << "• Jama Ki Gayi (Paid): " << MoneyString(paid) << " | Bakaya (Pending): " << MoneyString(pending) << "\n";
                answer << "• Agli Due Date: " << nextDueDate << " (" << nextDueDesc << ": " << MoneyString(nextDueAmt) << ")\n";
                answer << "• Next Step: Kripya accounts portal ya counter par due date se pehle fees jama karein.";
            } else {
                answer << "Aapki sabhi fees poori tarah jama hain (" << MoneyString(0) << " pending).\n\n";
                answer << "• Fee Record: Kul Fees: " << MoneyString(total) << " | Jama: " << MoneyString(paid) << "\n";
                answer << "• Status: Koi fees bakaya nahi hai.";
            }
        } else {
            if (pending > 0.0) {
                answer << "You have " << MoneyString(pending) << " pending in college fees.\n\n";
                answer << "• Fee Record: Total Billed: " << MoneyString(total) << "\n";
                answer << "• Paid Amount: " << MoneyString(paid) << " | Pending Balance: " << MoneyString(pending) << "\n";
                answer << "• Next Due: " << nextDueDate << " (" << nextDueDesc << ": " << MoneyString(nextDueAmt) << ")\n";
                answer << "• Next Step: Pay before the due date via the student accounts portal.";
            } else {
                answer << "All your fees are fully paid (" << MoneyString(0) << " pending).\n\n";
                answer << "• Fee Record: Total Billed: " << MoneyString(total) << " | Paid: " << MoneyString(paid) << "\n";
                answer << "• Status: No outstanding dues on your account.";
            }
        }
        return answer.str();
    }

    if (intent == ChatIntent::NextExam) {
        const json upcomingResults = QueryRows(
            db, "SELECT exam_name, course_name, exam_date FROM exam_results "
                "WHERE student_id = ? AND date(exam_date) >= date('now') "
                "ORDER BY exam_date LIMIT 1;",
            [studentId](sqlite3_stmt *statement) { BindInt(statement, 1, studentId); });
        if (upcomingResults.empty()) {
            return hinglish
                       ? "Agle exam ki date abhi available nahi hai. Database mein upcoming exam schedule nahi mila."
                       : "Your next exam date is currently unavailable. No upcoming exam schedule is recorded.";
        }
        const auto &exam = upcomingResults.front();
        std::ostringstream answer;
        if (hinglish) {
            answer << "Aapka agla exam " << exam.at("course_name").get<std::string>()
                   << " (" << exam.at("exam_name").get<std::string>() << ") "
                   << exam.at("exam_date").get<std::string>() << " ko hai.\n\n";
            answer << "• Next Upcoming Exam: " << exam.at("exam_name").get<std::string>() << "\n";
            answer << "• Subject: " << exam.at("course_name").get<std::string>() << "\n";
            answer << "• Date: " << exam.at("exam_date").get<std::string>() << "\n";
            answer << "• Next Step: Seating plan aur room allotment ke liye department notice board check karein.";
        } else {
            answer << "Your next exam is " << exam.at("course_name").get<std::string>()
                   << " (" << exam.at("exam_name").get<std::string>() << ") on "
                   << exam.at("exam_date").get<std::string>() << ".\n\n";
            answer << "• Next Upcoming Exam: " << exam.at("exam_name").get<std::string>() << "\n";
            answer << "• Subject: " << exam.at("course_name").get<std::string>() << "\n";
            answer << "• Date: " << exam.at("exam_date").get<std::string>() << "\n";
            answer << "• Next Step: Check the department notice board for seating arrangements and room allotment.";
        }
        return answer.str();
    }
    if (intent == ChatIntent::Announcements) {
        const json announcements = QueryRows(
            db, "SELECT title, message, published_at FROM announcements "
                "ORDER BY published_at DESC, id DESC LIMIT 5;");
        if (announcements.empty()) {
            return hinglish ? "College ke announcements abhi available nahi hain."
                            : "College announcements are currently unavailable.";
        }
        std::ostringstream answer;
        answer << (hinglish ? "Latest college announcements:" : "Latest college announcements:");
        for (const auto &announcement : announcements) {
            answer << "\n• " << announcement.at("title").get<std::string>()
                   << " — " << announcement.at("message").get<std::string>()
                   << " (" << announcement.at("published_at").get<std::string>() << ")";
        }
        answer << "\n• Category: This information is currently unavailable.";
        return answer.str();
    }
    return "";
}

std::string BuildCollegeDataAnswer(sqlite3 *db, const IntentResult &res, const std::string &question) {
    const bool hinglish = IsHinglishQuestion(question);

    if (res.intent == ChatIntent::HodLookup) {
        if (!res.extra.empty()) {
            const json rows = QueryRows(
                db,
                "SELECT d.code, d.name AS dept_name, d.block_location, t.full_name AS hod_name, "
                "t.designation, t.email, t.phone "
                "FROM departments d JOIN teachers t ON d.hod_teacher_id = t.id "
                "WHERE d.code = ? COLLATE NOCASE;",
                [&res](sqlite3_stmt *stmt) {
                    sqlite3_bind_text(stmt, 1, res.extra.c_str(), -1, SQLITE_TRANSIENT);
                });
            if (!rows.empty()) {
                const auto &r = rows.front();
                std::ostringstream ans;
                ans << (hinglish ? "Vibhag HOD ke details:" : "Head of Department Details:");
                ans << "\n• " << (hinglish ? "Vibhag (Department): " : "Department: ")
                    << r.at("dept_name").get<std::string>() << " (" << r.at("code").get<std::string>() << ")";
                ans << "\n• " << (hinglish ? "Vibhagadhyaksh (HOD): " : "Head of Department: ")
                    << r.at("hod_name").get<std::string>() << " (" << r.at("designation").get<std::string>() << ")";
                ans << "\n• " << (hinglish ? "Karyalaya (Office): " : "Office Location: ")
                    << r.at("block_location").get<std::string>();
                ans << "\n• Email: " << r.at("email").get<std::string>();
                ans << "\n• Phone: " << r.at("phone").get<std::string>();
                ans << "\n• " << (hinglish ? "Milne ka samay: Karyakari dino par 11:30 AM se 1:00 PM."
                                           : "Consultation Hours: 11:30 AM to 1:00 PM on all working days.");
                return ans.str();
            }
        }
        const json allHods = QueryRows(
            db,
            "SELECT d.code, d.name AS dept_name, d.block_location, t.full_name AS hod_name, t.designation "
            "FROM departments d JOIN teachers t ON d.hod_teacher_id = t.id ORDER BY d.code;");
        std::ostringstream ans;
        ans << (hinglish ? "College ke sabhi Departments ke HODs:" : "College Heads of Departments (HODs):");
        for (const auto &h : allHods) {
            ans << "\n• " << h.at("code").get<std::string>() << ": "
                << h.at("hod_name").get<std::string>() << " (" << h.at("designation").get<std::string>()
                << ") — " << h.at("block_location").get<std::string>();
        }
        return ans.str();
    }

    if (res.intent == ChatIntent::TeacherLookup) {
        if (res.extra == "subject") {
            const json allocs = QueryRows(
                db,
                "SELECT s.code AS subj_code, s.name AS subj_name, s.department_code, "
                "t.full_name AS teacher_name, t.designation, t.email, t.phone "
                "FROM subject_allocations sa "
                "JOIN subjects s ON sa.subject_id = s.id "
                "JOIN teachers t ON sa.teacher_id = t.id;");
            const std::string rawQ = Lowercase(question);
            for (const auto &al : allocs) {
                const std::string subjName = Lowercase(al.at("subj_name").get<std::string>());
                const std::string subjCode = Lowercase(al.at("subj_code").get<std::string>());
                std::istringstream stream(subjName);
                std::string token;
                bool match = false;
                if (rawQ.find(subjCode) != std::string::npos || rawQ.find(subjName) != std::string::npos) {
                    match = true;
                } else if ((rawQ.find("dbms") != std::string::npos || rawQ.find("database") != std::string::npos) &&
                           (subjName.find("database") != std::string::npos || subjCode == "cs203")) {
                    match = true;
                } else if (rawQ.find("data structures") != std::string::npos &&
                           (subjName.find("data structures") != std::string::npos || subjCode == "cs201")) {
                    match = true;
                } else {
                    int matchedTokens = 0;
                    int totalTokens = 0;
                    while (stream >> token) {
                        if (!IsStopWord(token) && token.size() > 3) {
                            totalTokens++;
                            if (rawQ.find(token) != std::string::npos) matchedTokens++;
                        }
                    }
                    if (totalTokens > 0 && matchedTokens >= (totalTokens >= 2 ? 2 : 1)) {
                        match = true;
                    }
                }
                if (match) {
                    std::ostringstream ans;
                    ans << (hinglish ? "Subject Teacher ke details:" : "Allocated Subject Teacher:");
                    ans << "\n• " << (hinglish ? "Vishay (Subject): " : "Subject: ")
                        << al.at("subj_code").get<std::string>() << " — "
                        << al.at("subj_name").get<std::string>() << " ("
                        << al.at("department_code").get<std::string>() << ")";
                    ans << "\n• " << (hinglish ? "Adhyapak (Faculty): " : "Allocated Faculty: ")
                        << al.at("teacher_name").get<std::string>();
                    ans << "\n• " << (hinglish ? "Pad (Designation): " : "Designation: ")
                        << al.at("designation").get<std::string>();
                    ans << "\n• Email: " << al.at("email").get<std::string>();
                    ans << "\n• Phone: " << al.at("phone").get<std::string>();
                    return ans.str();
                }
            }
        } else if (res.extra.find("teacher_name:") == 0) {
            const std::string kw = res.extra.substr(13);
            const json tRows = QueryRows(
                db,
                "SELECT id, full_name, designation, department_code, email, phone FROM teachers "
                "WHERE LOWER(full_name) LIKE '%' || ? || '%' LIMIT 1;",
                [&kw](sqlite3_stmt *stmt) {
                    sqlite3_bind_text(stmt, 1, kw.c_str(), -1, SQLITE_TRANSIENT);
                });
            if (!tRows.empty()) {
                const auto &t = tRows.front();
                const int teacherId = static_cast<int>(t.at("id").get<std::int64_t>());
                const json subjRows = QueryRows(
                    db,
                    "SELECT s.code, s.name FROM subject_allocations sa "
                    "JOIN subjects s ON sa.subject_id = s.id WHERE sa.teacher_id = ?;",
                    [teacherId](sqlite3_stmt *stmt) {
                        BindInt(stmt, 1, teacherId);
                    });
                std::ostringstream ans;
                ans << (hinglish ? "Teacher Profile:" : "Faculty Profile:");
                ans << "\n• " << (hinglish ? "Naam: " : "Faculty: ")
                    << t.at("full_name").get<std::string>();
                ans << "\n• Designation: " << t.at("designation").get<std::string>();
                ans << "\n• Department: " << t.at("department_code").get<std::string>();
                ans << "\n• Email: " << t.at("email").get<std::string>();
                ans << "\n• Phone: " << t.at("phone").get<std::string>();
                if (!subjRows.empty()) {
                    ans << "\n• Allocated Subjects: ";
                    for (std::size_t i = 0; i < subjRows.size(); ++i) {
                        if (i > 0) ans << ", ";
                        ans << subjRows[i].at("name").get<std::string>()
                            << " (" << subjRows[i].at("code").get<std::string>() << ")";
                    }
                }
                return ans.str();
            }
        } else if (res.extra.find("dept:") == 0) {
            const std::string dept = res.extra.substr(5);
            const json tRows = QueryRows(
                db,
                "SELECT full_name, designation, email, is_hod FROM teachers "
                "WHERE department_code = ? COLLATE NOCASE ORDER BY is_hod DESC, id ASC;",
                [&dept](sqlite3_stmt *stmt) {
                    sqlite3_bind_text(stmt, 1, dept.c_str(), -1, SQLITE_TRANSIENT);
                });
            if (!tRows.empty()) {
                std::ostringstream ans;
                ans << (hinglish ? "Department ke faculty members (" : "Faculty members in ")
                    << dept << "):";
                for (const auto &t : tRows) {
                    ans << "\n• " << t.at("full_name").get<std::string>()
                        << " — " << t.at("designation").get<std::string>()
                        << (t.at("is_hod").get<int>() ? " [HOD]" : "")
                        << " (" << t.at("email").get<std::string>() << ")";
                }
                return ans.str();
            }
        }
        return hinglish ? "Faculty ki jankari abhi uplabdh nahi hai."
                        : "Faculty details are currently unavailable for this query.";
    }

    if (res.intent == ChatIntent::DepartmentLookup) {
        if (!res.extra.empty()) {
            const json rows = QueryRows(
                db,
                "SELECT d.code, d.name AS dept_name, d.block_location, t.full_name AS hod_name "
                "FROM departments d LEFT JOIN teachers t ON d.hod_teacher_id = t.id "
                "WHERE d.code = ? COLLATE NOCASE;",
                [&res](sqlite3_stmt *stmt) {
                    sqlite3_bind_text(stmt, 1, res.extra.c_str(), -1, SQLITE_TRANSIENT);
                });
            if (!rows.empty()) {
                const auto &r = rows.front();
                std::ostringstream ans;
                ans << (hinglish ? "Vibhag ki jankari:" : "Department Information:");
                ans << "\n• " << (hinglish ? "Vibhag (Department): " : "Department: ")
                    << r.at("dept_name").get<std::string>() << " (" << r.at("code").get<std::string>() << ")";
                ans << "\n• " << (hinglish ? "Sthan (Location): " : "Campus Location: ")
                    << r.at("block_location").get<std::string>();
                ans << "\n• " << (hinglish ? "Vibhagadhyaksh (HOD): " : "Head of Department: ")
                    << (r.at("hod_name").is_null() ? "Not assigned" : r.at("hod_name").get<std::string>());
                ans << "\n• " << (hinglish ? "Programs: Full-time degree curriculum."
                                           : "Programs: Undergraduate and postgraduate engineering/management degrees.");
                return ans.str();
            }
        }
        const json allDepts = QueryRows(
            db,
            "SELECT d.code, d.name AS dept_name, d.block_location FROM departments d ORDER BY d.code;");
        std::ostringstream ans;
        ans << (hinglish ? "College ke sabhi Departments:" : "Academic Departments at EduMind Nexus:");
        for (const auto &d : allDepts) {
            ans << "\n• " << d.at("code").get<std::string>() << ": "
                << d.at("dept_name").get<std::string>() << " — " << d.at("block_location").get<std::string>();
        }
        return ans.str();
    }

    if (res.intent == ChatIntent::SubjectLookup) {
        const std::string dept = res.extra.empty() ? "CSE" : res.extra;
        const json subjs = QueryRows(
            db,
            "SELECT code, name, semester, credits FROM subjects "
            "WHERE department_code = ? COLLATE NOCASE ORDER BY semester, code;",
            [&dept](sqlite3_stmt *stmt) {
                sqlite3_bind_text(stmt, 1, dept.c_str(), -1, SQLITE_TRANSIENT);
            });
        if (!subjs.empty()) {
            std::ostringstream ans;
            ans << (hinglish ? "Semester 1 ke subjects (" : "Semester 1 Subjects for ")
                << dept << "):";
            for (const auto &s : subjs) {
                ans << "\n• " << s.at("code").get<std::string>() << ": "
                    << s.at("name").get<std::string>() << " (Credits: "
                    << s.at("credits").get<int>() << ")";
            }
            return ans.str();
        }
        return hinglish ? "Is department ke subjects abhi uplabdh nahi hain."
                        : "Subjects for this department are currently unavailable.";
    }

    if (res.intent == ChatIntent::ClassroomLookup) {
        const std::string target = res.extra;
        const json rooms = QueryRows(
            db, "SELECT room_number, building, floor, capacity, room_type FROM classrooms;");
        for (const auto &cr : rooms) {
            std::string roomNum = Lowercase(cr.at("room_number").get<std::string>());
            std::string roomType = Lowercase(cr.at("room_type").get<std::string>());
            bool match = false;
            if (target.find("101") != std::string::npos && roomNum.find("101") != std::string::npos) match = true;
            else if (target.find("102") != std::string::npos && roomNum.find("102") != std::string::npos) match = true;
            else if (target.find("201") != std::string::npos && roomNum.find("201") != std::string::npos) match = true;
            else if (target.find("202") != std::string::npos && roomNum.find("202") != std::string::npos) match = true;
            else if (target.find("301") != std::string::npos && roomNum.find("301") != std::string::npos) match = true;
            else if ((target.find("cs1") != std::string::npos || target.find("cs 1") != std::string::npos) && roomNum.find("cs1") != std::string::npos) match = true;
            else if ((target.find("ec1") != std::string::npos || target.find("ec 1") != std::string::npos) && roomNum.find("ec1") != std::string::npos) match = true;
            else if ((target.find("me1") != std::string::npos || target.find("workshop") != std::string::npos) && (roomNum.find("me1") != std::string::npos || roomType.find("workshop") != std::string::npos)) match = true;
            else if ((target.find("ce1") != std::string::npos || target.find("structural") != std::string::npos) && (roomNum.find("ce1") != std::string::npos || roomType.find("structural") != std::string::npos)) match = true;
            else if (target.find("seminar") != std::string::npos && roomNum.find("mb-101") != std::string::npos) match = true;

            if (match) {
                std::ostringstream ans;
                ans << (hinglish ? "Classroom / Lab ki Jankari:" : "Classroom / Facility Information:");
                ans << "\n• Room: " << cr.at("room_number").get<std::string>();
                ans << "\n• Building: " << cr.at("building").get<std::string>();
                ans << "\n• Floor: Floor " << cr.at("floor").get<int>();
                ans << "\n• Room Type: " << cr.at("room_type").get<std::string>();
                ans << "\n• Seating Capacity: " << cr.at("capacity").get<int>() << " students";
                return ans.str();
            }
        }
        return hinglish ? "Kamre ya lab ki jankari record mein nahi mili."
                        : "Classroom or facility location is currently unavailable.";
    }

    if (res.intent == ChatIntent::Announcements) {
        const json notices = QueryRows(
            db, "SELECT title, message, published_at FROM announcements ORDER BY published_at DESC LIMIT 5;");
        if (notices.empty()) {
            return hinglish ? "College ke announcements abhi uplabdh nahi hain."
                            : "College announcements are currently unavailable.";
        }
        std::ostringstream ans;
        ans << (hinglish ? "College ke latest announcements:" : "Latest Campus Announcements:");
        for (const auto &n : notices) {
            ans << "\n• " << n.at("title").get<std::string>() << " — "
                << n.at("message").get<std::string>() << " (" << n.at("published_at").get<std::string>() << ")";
        }
        return ans.str();
    }

    if (res.intent == ChatIntent::AmbiguousClarification) {
        const std::string &top = res.extra;
        if (top == "attendance") {
            return "Could you please specify what you would like to know about attendance?\n"
                   "• 'What is my attendance?' — View your personal attendance count and percentage\n"
                   "• 'Am I detained?' — Check your attendance against the 75% detention threshold\n"
                   "• 'Attendance policy' — View college regulations on minimum attendance and condonation";
        }
        if (top == "fee") {
            return "Could you please specify what you would like to know about fees?\n"
                   "• 'How much is my pending fee?' — Check your pending fee balance and due dates\n"
                   "• 'Online fee payment' — Steps to pay college fees through the online portal\n"
                   "• 'Fee receipt' — How to obtain and download your fee payment receipt";
        }
        if (top == "exam") {
            return "Could you please specify what you would like to know about exams?\n"
                   "• 'When is my next exam?' — View upcoming exam dates from your schedule\n"
                   "• 'Passing marks policy' — Minimum marks required to pass theory and practicals\n"
                   "• 'Re-evaluation rules' — Application procedure for answer sheet rechecking";
        }
        if (top == "timetable") {
            return "Could you please specify what you would like to know about the timetable?\n"
                   "• 'What is my timetable today?' — View today's scheduled classes and classrooms\n"
                   "• 'Kal meri kaunsi class hai?' — View tomorrow's scheduled classes\n"
                   "• 'Monday timetable' — View weekly schedule for a specific day";
        }
        if (top == "result") {
            return "Could you please specify what you would like to know about results?\n"
                   "• 'What are my exam results?' — View your recorded subject scores and marks\n"
                   "• 'Grading system' — Explanation of Letter Grades (O, A+, A, B+, B, C, P, F)\n"
                   "• 'CGPA formula' — How Cumulative Grade Point Average is calculated";
        }
        if (top == "teacher") {
            return "Could you please specify which teacher or department you are inquiring about?\n"
                   "• 'Who is the HOD of CSE?' — View Head of Department contact and office\n"
                   "• 'Teachers in IT department' — View faculty list for a department\n"
                   "• 'Who teaches Database Management Systems?' — Find the teacher for a subject";
        }
        return "EduMind Nexus Assistant Help:\n"
               "You can ask about:\n"
               "• Your attendance, timetable, exam marks, and pending fees\n"
               "• Department locations, faculty members, and HOD contacts\n"
               "• Subjects, credits, classrooms, and latest college notices\n"
               "• College policies on passing marks, detention, re-evaluation, and anti-ragging";
    }

    if (res.intent == ChatIntent::Greeting) {
        if (hinglish) {
            return "• Namaste! Main EduMind Assistant hoon, aapka smart campus sahayak.\n"
                   "• Aap mujhse apni attendance aur detention status, upcoming exams, fee balance, timetable, faculty details, ya campus facilities ke baare mein poochh sakte hain.\n"
                   "• Aaj main aapki kya madad kar sakta hoon?";
        }
        return "• Hello! I am EduMind Assistant, your smart campus companion.\n"
               "• You can ask me about your attendance and detention status, upcoming exams, fee balance, timetable, faculty details, or campus facilities.\n"
               "• How may I assist you today?";
    }

    return "";
}

bool IsGenuineFollowUpQuestion(const std::string &question) {
    const std::string canonical = Lowercase(CanonicalizeText(question));

    // Check if user is asking about an explicit standalone topic
    static const std::vector<std::string> topicWords = {
        "class", "classes", "lecture", "lectures", "period", "periods", "timetable", "schedule",
        "timing", "timings", "time", "routine",
        "fee", "fees", "dues", "payment", "fine", "receipt", "balance",
        "attendance", "haziri", "present", "absent", "detention", "detained", "shortage",
        "result", "results", "marks", "grade", "grades", "score", "scores", "cgpa", "sgpa",
        "exam", "exams", "examination", "paper", "test", "midterm",
        "teacher", "teachers", "faculty", "professor", "sir", "madam", "hod",
        "department", "branch", "subject", "subjects", "syllabus", "course",
        "holiday", "holidays", "vacation", "hostel", "canteen", "library", "placement"
    };
    for (const auto &tw : topicWords) {
        if (canonical.find(tw) != std::string::npos) {
            return false;
        }
    }

    // Check if question is a genuine follow-up phrase
    static const std::vector<std::string> followUpPhrases = {
        "show detail", "show details", "view detail", "view details", "details", "detail",
        "more detail", "more details", "aur detail", "aur details", "poora detail", "full detail",
        "breakdown", "full breakdown",
        "kyun", "kyu", "why", "reason", "phir kyun", "fir kyu", "aisa kyun",
        "kaise", "how", "kaise karein", "kya karein", "what should i do", "what next", "next step",
        "kab tak", "due date", "last date",
        "explain", "explain more", "aur batao", "samjhao", "aur samjhao"
    };
    for (const auto &phrase : followUpPhrases) {
        if (canonical.find(phrase) != std::string::npos) {
            return true;
        }
    }
    return false;
}

int Main(int argc, char **argv) {
    const std::string databasePath =
        argc > 1 ? argv[1] : (std::getenv("EDUMIND_DB") ? std::getenv("EDUMIND_DB")
                                                        : kDefaultDatabasePath);
    g_frontendOrigin = std::getenv("EDUMIND_FRONTEND_ORIGIN")
                           ? std::getenv("EDUMIND_FRONTEND_ORIGIN")
                           : "http://127.0.0.1:5173";
    if (g_frontendOrigin.empty() || g_frontendOrigin == "*" ||
        g_frontendOrigin.back() == '/') {
        throw std::runtime_error(
            "EDUMIND_FRONTEND_ORIGIN must be one exact origin without a trailing slash");
    }
    g_cookieSecure = std::getenv("EDUMIND_COOKIE_SECURE") &&
                     std::string(std::getenv("EDUMIND_COOKIE_SECURE")) == "1";
    g_databasePath = databasePath;
    Database database(databasePath);
    InitializeDatabase(database.get());

    httplib::Server server;
    server.set_payload_max_length(1024 * 1024);
    server.set_default_headers({
        {"Access-Control-Allow-Credentials", "true"},
        {"Access-Control-Allow-Methods", "GET, POST, OPTIONS"},
        {"Access-Control-Allow-Headers", "Content-Type, Cookie"},
        {"Cache-Control", "no-store"},
    });

    server.set_pre_routing_handler([](const httplib::Request &request,
                                      httplib::Response &response) {
        const std::string origin = request.get_header_value("Origin");
        if (IsAllowedFrontendOrigin(request, origin)) {
            response.set_header("Access-Control-Allow-Origin",
                                !origin.empty() ? origin : g_frontendOrigin);
        }
        if (request.method == "OPTIONS") {
            if (IsAllowedFrontendOrigin(request, origin)) {
                response.status = 204;
            } else {
                response.status = 403;
            }
            return httplib::Server::HandlerResponse::Handled;
        }
        return httplib::Server::HandlerResponse::Unhandled;
    });

    server.Options(R"(.*)", [](const httplib::Request &request, httplib::Response &response) {
        const std::string origin = request.get_header_value("Origin");
        if (IsAllowedFrontendOrigin(request, origin)) {
            response.set_header("Access-Control-Allow-Origin",
                                !origin.empty() ? origin : g_frontendOrigin);
            response.status = 204;
        } else {
            response.status = 403;
        }
    });

    server.Get("/api/health", [](const httplib::Request &, httplib::Response &response) {
        SetJsonResponse(response, 200, {{"status", "ok"}, {"service", "EduMind AI API"}});
    });

    server.Post("/api/auth/login", [](const httplib::Request &request,
                                       httplib::Response &response) {
        if (!IsAllowedOrigin(request, response)) {
            return;
        }
        if (!AllowLoginAttempt(request.remote_addr)) {
            SetError(response, 429, "Too many sign-in attempts; try again in one minute");
            return;
        }
        try {
            const json body = json::parse(request.body);
            if (!body.is_object() || !body.contains("username") ||
                !body.at("username").is_string() || !body.contains("password") ||
                !body.at("password").is_string()) {
                SetError(response, 400, "Provide a username and password");
                return;
            }
            const std::string username = body.at("username").get<std::string>();
            const std::string password = body.at("password").get<std::string>();
            if (username.empty() || username.size() > 128) {
                SetError(response, 400, "Username has an invalid length");
                return;
            }
            if (password.empty() || password.size() > 1024) {
                SetError(response, 400, "Password has an invalid length");
                return;
            }

            Database db(g_databasePath);
            const json accounts = QueryRows(
                db.get(),
                "SELECT u.id, u.username, u.password_hash, u.role, u.student_id "
                "FROM users u "
                "LEFT JOIN students s ON u.student_id = s.id "
                "WHERE u.username = ? COLLATE NOCASE "
                "   OR s.student_number = ? COLLATE NOCASE "
                "   OR s.email = ? COLLATE NOCASE "
                "   OR s.full_name = ? COLLATE NOCASE LIMIT 1;",
                [&username](sqlite3_stmt *statement) {
                    BindText(statement, 1, username);
                    BindText(statement, 2, username);
                    BindText(statement, 3, username);
                    BindText(statement, 4, username);
                });
            if (accounts.empty()) {
                SetError(response, 401, "Invalid username or password");
                return;
            }

            const std::string storedHash = accounts.front().at("password_hash").get<std::string>();
            if (argon2id_verify(storedHash.c_str(), password.data(), password.size()) != ARGON2_OK) {
                SetError(response, 401, "Invalid username or password");
                return;
            }

            unsigned char randomToken[32];
            SecureRandom(randomToken, sizeof(randomToken));
            const std::string token = HexEncode(randomToken, sizeof(randomToken));
            const std::string tokenHash = HashSessionToken(token);
            const std::int64_t createdAt = static_cast<std::int64_t>(std::time(nullptr));
            ExecuteBound(db.get(), "DELETE FROM sessions WHERE expires_at <= ?;",
                         [createdAt](sqlite3_stmt *statement) {
                             BindInt64(statement, 1, createdAt);
                         });
            const int userId = accounts.front().at("id").get<int>();

            ExecuteBound(db.get(),
                         "INSERT INTO user_sessions_log (user_id, login_time, last_active_time, duration_seconds, is_active) "
                         "VALUES (?, ?, ?, 0, 1);",
                         [userId, createdAt](sqlite3_stmt *statement) {
                             BindInt(statement, 1, userId);
                             BindInt64(statement, 2, createdAt);
                             BindInt64(statement, 3, createdAt);
                         });
            const int sessionLogId = static_cast<int>(sqlite3_last_insert_rowid(db.get()));

            ExecuteBound(db.get(),
                         "INSERT INTO sessions (token_hash, user_id, created_at, expires_at, session_log_id) "
                         "VALUES (?, ?, ?, ?, ?);",
                         [&tokenHash, userId, createdAt, sessionLogId](sqlite3_stmt *statement) {
                             BindText(statement, 1, tokenHash);
                             BindInt(statement, 2, userId);
                             BindInt64(statement, 3, createdAt);
                             BindInt64(statement, 4,
                                       createdAt + kSessionLifetimeSeconds);
                             BindInt(statement, 5, sessionLogId);
                         });

            RecordActivity(db.get(), userId, sessionLogId, "login", "auth", "login_success", createdAt);

            AuthenticatedUser user;
            user.id = userId;
            user.username = accounts.front().at("username").get<std::string>();
            user.role = accounts.front().at("role").get<std::string>();
            user.studentId = accounts.front().at("student_id").is_null()
                                 ? 0
                                 : accounts.front().at("student_id").get<int>();
            user.sessionLogId = sessionLogId;
            SetSessionCookie(response, token);
            SetJsonResponse(response, 200, {{"user", PublicUser(user)}});
        } catch (const json::parse_error &) {
            SetError(response, 400, "Request body must contain valid JSON");
        } catch (const std::exception &error) {
            std::cerr << "Login API error: " << error.what() << '\n';
            SetError(response, 500, "Could not sign in");
        }
    });

    server.Get("/api/auth/me", [](const httplib::Request &request,
                                   httplib::Response &response) {
        AuthenticatedUser user;
        if (!RequireAuthenticatedUser(request, response, user)) {
            return;
        }
        SetJsonResponse(response, 200, {{"user", PublicUser(user)}});
    });

    server.Post("/api/auth/change-password",
                [](const httplib::Request &request, httplib::Response &response) {
                    if (!IsAllowedOrigin(request, response)) {
                        return;
                    }
                    AuthenticatedUser user;
                    if (!RequireAuthenticatedUser(request, response, user)) {
                        return;
                    }
                    try {
                        const json body = json::parse(request.body);
                        if (!body.is_object() || !body.contains("current_password") ||
                            !body.contains("new_password") ||
                            !body.at("current_password").is_string() ||
                            !body.at("new_password").is_string()) {
                            SetError(response, 400,
                                     "Provide the current password and a new password");
                            return;
                        }
                        const std::string currentPassword =
                            body.at("current_password").get<std::string>();
                        const std::string newPassword =
                            body.at("new_password").get<std::string>();
                        if (currentPassword.empty() || currentPassword.size() > 1024 ||
                            newPassword.empty() || newPassword.size() > 1024) {
                            SetError(response, 400, "Password length is invalid");
                            return;
                        }
                        if (newPassword.size() < 8) {
                            SetError(response, 400,
                                     "New password must be at least 8 characters");
                            return;
                        }
                        if (newPassword == currentPassword) {
                            SetError(response, 400,
                                     "New password must be different from the current password");
                            return;
                        }

                        Database db(g_databasePath);
                        Execute(db.get(), "BEGIN IMMEDIATE;");
                        try {
                            const json accounts = QueryRows(
                                db.get(),
                                "SELECT password_hash FROM users WHERE id = ?;",
                                [&user](sqlite3_stmt *statement) {
                                    BindInt(statement, 1, user.id);
                                });
                            if (accounts.empty() ||
                                argon2id_verify(
                                    accounts.front().at("password_hash").get<std::string>().c_str(),
                                    currentPassword.data(), currentPassword.size()) != ARGON2_OK) {
                                Execute(db.get(), "ROLLBACK;");
                                SetError(response, 400, "Current password is incorrect");
                                return;
                            }

                            const std::string passwordHash = HashPassword(newPassword);
                            ExecuteBound(db.get(),
                                         "UPDATE users SET password_hash = ? WHERE id = ?;",
                                         [&passwordHash, &user](sqlite3_stmt *statement) {
                                             BindText(statement, 1, passwordHash);
                                             BindInt(statement, 2, user.id);
                                         });
                            ExecuteBound(
                                db.get(),
                                "DELETE FROM sessions WHERE user_id = ? AND token_hash <> ?;",
                                [&user](sqlite3_stmt *statement) {
                                    BindInt(statement, 1, user.id);
                                    BindText(statement, 2, user.tokenHash);
                                });
                            Execute(db.get(), "COMMIT;");
                        } catch (...) {
                            if (sqlite3_get_autocommit(db.get()) == 0) {
                                Execute(db.get(), "ROLLBACK;");
                            }
                            throw;
                        }

                        const std::int64_t now = static_cast<std::int64_t>(std::time(nullptr));
                        TouchSessionActive(db.get(), user.sessionLogId, now);
                        RecordActivity(db.get(), user.id, user.sessionLogId, "action", "settings", "change_password", now);

                        SetJsonResponse(response, 200,
                                        {{"message", "Password changed successfully"},
                                         {"current_session", "active"},
                                         {"other_sessions", "revoked"}});
                    } catch (const json::parse_error &) {
                        SetError(response, 400,
                                 "Request body must contain valid JSON");
                    } catch (const std::exception &error) {
                        std::cerr << "Password change API error: " << error.what() << '\n';
                        SetError(response, 500, "Could not change password");
                    }
                });

    server.Post("/api/auth/logout", [](const httplib::Request &request,
                                        httplib::Response &response) {
        if (!IsAllowedOrigin(request, response)) {
            return;
        }
        AuthenticatedUser user;
        if (!RequireAuthenticatedUser(request, response, user)) {
            return;
        }
        try {
            const std::int64_t now = static_cast<std::int64_t>(std::time(nullptr));
            Database db(g_databasePath);
            const int sessionLogId = user.sessionLogId;
            if (sessionLogId > 0) {
                ExecuteBound(db.get(),
                             "UPDATE user_sessions_log SET logout_time = ?, last_active_time = ?, "
                             "duration_seconds = MAX(0, ? - login_time), is_active = 0 "
                             "WHERE id = ?;",
                             [now, sessionLogId](sqlite3_stmt *stmt) {
                                 BindInt64(stmt, 1, now);
                                 BindInt64(stmt, 2, now);
                                 BindInt64(stmt, 3, now);
                                 BindInt(stmt, 4, sessionLogId);
                             });
            }
            RecordActivity(db.get(), user.id, user.sessionLogId, "logout", "auth", "logout", now);
            ExecuteBound(db.get(), "DELETE FROM sessions WHERE token_hash = ?;",
                         [&user](sqlite3_stmt *statement) {
                             BindText(statement, 1, user.tokenHash);
                         });
            SetSessionCookie(response, "", true);
            response.status = 204;
        } catch (const std::exception &error) {
            std::cerr << "Logout API error: " << error.what() << '\n';
            SetError(response, 500, "Could not sign out");
        }
    });

    server.Get(R"(/api/students/(\d+))",
               [](const httplib::Request &request, httplib::Response &response) {
                   AuthenticatedUser user;
                   if (!RequireAuthenticatedUser(request, response, user)) {
                       return;
                   }
                   try {
                       Database db(g_databasePath);
                       const int studentId = ParseStudentId(request);
                       if (!AuthorizeStudent(user, studentId, response)) {
                           return;
                       }
                       const json student = GetStudent(db.get(), studentId);
                       if (student.is_null()) {
                           SetError(response, 404, "Student not found");
                           return;
                       }
                       SetJsonResponse(response, 200, {{"student", student}});
                   } catch (const ClientInputError &error) {
                       SetError(response, 400, error.what());
                   } catch (const std::exception &error) {
                       std::cerr << "Student API error: " << error.what() << '\n';
                       SetError(response, 500, "Could not load student information");
                   }
               });

    server.Get(R"(/api/students/(\d+)/attendance)",
               [](const httplib::Request &request, httplib::Response &response) {
                   AuthenticatedUser user;
                   if (!RequireAuthenticatedUser(request, response, user)) {
                       return;
                   }
                   try {
                       Database db(g_databasePath);
                       const int studentId = ParseStudentId(request);
                       if (!AuthorizeStudent(user, studentId, response)) {
                           return;
                       }
                       if (GetStudent(db.get(), studentId).is_null()) {
                           SetError(response, 404, "Student not found");
                           return;
                       }
                       const json records = QueryRows(
                           db.get(),
                           "SELECT id, course_code, course_name, class_date, status "
                           "FROM attendance WHERE student_id = ? ORDER BY class_date DESC, id DESC;",
                           [studentId](sqlite3_stmt *statement) { BindInt(statement, 1, studentId); });
                       int present = 0;
                       for (const auto &record : records) {
                           if (record.at("status") == "present") {
                               ++present;
                           }
                       }
                       const int total = static_cast<int>(records.size());
                       const double percentage =
                           total == 0 ? 0.0 : (100.0 * present / total);
                       SetJsonResponse(response, 200,
                                       {{"records", records},
                                        {"summary", {{"total_classes", total},
                                                     {"present", present},
                                                     {"percentage", percentage}}}});
                   } catch (const ClientInputError &error) {
                       SetError(response, 400, error.what());
                   } catch (const std::exception &error) {
                       std::cerr << "Attendance API error: " << error.what() << '\n';
                       SetError(response, 500, "Could not load attendance");
                   }
               });

    server.Get(R"(/api/students/(\d+)/results)",
               [](const httplib::Request &request, httplib::Response &response) {
                   AuthenticatedUser user;
                   if (!RequireAuthenticatedUser(request, response, user)) {
                       return;
                   }
                   try {
                       Database db(g_databasePath);
                       const int studentId = ParseStudentId(request);
                       if (!AuthorizeStudent(user, studentId, response)) {
                           return;
                       }
                       if (GetStudent(db.get(), studentId).is_null()) {
                           SetError(response, 404, "Student not found");
                           return;
                       }
                       const json results = QueryRows(
                           db.get(),
                           "SELECT id, course_code, course_name, exam_name, exam_date, score, max_score "
                           "FROM exam_results WHERE student_id = ? ORDER BY exam_date DESC, id DESC;",
                           [studentId](sqlite3_stmt *statement) { BindInt(statement, 1, studentId); });
                       SetJsonResponse(response, 200, {{"results", results}});
                   } catch (const ClientInputError &error) {
                       SetError(response, 400, error.what());
                   } catch (const std::exception &error) {
                       std::cerr << "Results API error: " << error.what() << '\n';
                       SetError(response, 500, "Could not load exam results");
                   }
               });

    server.Get(R"(/api/students/(\d+)/fees)",
               [](const httplib::Request &request, httplib::Response &response) {
                   AuthenticatedUser user;
                   if (!RequireAuthenticatedUser(request, response, user)) {
                       return;
                   }
                   try {
                       Database db(g_databasePath);
                       const int studentId = ParseStudentId(request);
                       if (!AuthorizeStudent(user, studentId, response)) {
                           return;
                       }
                       if (GetStudent(db.get(), studentId).is_null()) {
                           SetError(response, 404, "Student not found");
                           return;
                       }
                       const json fees = QueryRows(
                           db.get(),
                           "SELECT id, description, amount, due_date, status "
                           "FROM fees WHERE student_id = ? ORDER BY due_date;",
                           [studentId](sqlite3_stmt *statement) { BindInt(statement, 1, studentId); });
                       double pendingAmount = 0.0;
                       for (const auto &fee : fees) {
                           if (fee.at("status") == "pending") {
                               pendingAmount += fee.at("amount").get<double>();
                           }
                       }
                       SetJsonResponse(response, 200,
                                       {{"fees", fees}, {"pending_amount", pendingAmount}});
                   } catch (const ClientInputError &error) {
                       SetError(response, 400, error.what());
                   } catch (const std::exception &error) {
                       std::cerr << "Fees API error: " << error.what() << '\n';
                       SetError(response, 500, "Could not load fee information");
                   }
               });

    server.Get(R"(/api/students/(\d+)/timetable)",
               [](const httplib::Request &request, httplib::Response &response) {
                   AuthenticatedUser user;
                   if (!RequireAuthenticatedUser(request, response, user)) {
                       return;
                   }
                   try {
                       Database db(g_databasePath);
                       const int studentId = ParseStudentId(request);
                       if (!AuthorizeStudent(user, studentId, response)) {
                           return;
                       }
                       const json student = GetStudent(db.get(), studentId);
                       if (student.is_null()) {
                           SetError(response, 404, "Student not found");
                           return;
                       }
                       const int year = student.at("year").get<int>();
                       const std::string department = student.at("department").get<std::string>();
                       const json timetable = QueryRows(
                           db.get(),
                           "SELECT id, day_of_week, start_time, end_time, course_code, course_name, room "
                           "FROM timetable WHERE department = ? AND year = ? "
                           "ORDER BY CASE day_of_week WHEN 'Monday' THEN 1 WHEN 'Tuesday' THEN 2 "
                           "WHEN 'Wednesday' THEN 3 WHEN 'Thursday' THEN 4 WHEN 'Friday' THEN 5 "
                           "WHEN 'Saturday' THEN 6 ELSE 7 END, start_time;",
                           [&department, year](sqlite3_stmt *statement) {
                               if (sqlite3_bind_text(statement, 1, department.c_str(), -1,
                                                     SQLITE_TRANSIENT) != SQLITE_OK) {
                                   throw std::runtime_error("Could not bind department");
                               }
                               BindInt(statement, 2, year);
                           });
                       SetJsonResponse(response, 200, {{"timetable", timetable}});
                   } catch (const ClientInputError &error) {
                       SetError(response, 400, error.what());
                   } catch (const std::exception &error) {
                       std::cerr << "Timetable API error: " << error.what() << '\n';
                       SetError(response, 500, "Could not load timetable");
                   }
               });

    server.Get("/api/announcements",
               [](const httplib::Request &request, httplib::Response &response) {
                   AuthenticatedUser user;
                   if (!RequireAuthenticatedUser(request, response, user)) {
                       return;
                   }
                   try {
                       Database db(g_databasePath);
                       const json announcements = QueryRows(
                           db.get(),
                           "SELECT id, title, message, published_at FROM announcements "
                           "ORDER BY published_at DESC, id DESC;");
                       SetJsonResponse(response, 200, {{"announcements", announcements}});
                   } catch (const std::exception &error) {
                       std::cerr << "Announcements API error: " << error.what() << '\n';
                       SetError(response, 500, "Could not load announcements");
                   }
               });

    server.Get("/api/faqs", [](const httplib::Request &request, httplib::Response &response) {
        AuthenticatedUser user;
        if (!RequireAuthenticatedUser(request, response, user)) {
            return;
        }
        try {
            Database db(g_databasePath);
            const json faqs = QueryRows(db.get(), "SELECT id, question, answer FROM faqs ORDER BY id;");
            SetJsonResponse(response, 200, {{"faqs", faqs}});
        } catch (const std::exception &error) {
            std::cerr << "FAQ API error: " << error.what() << '\n';
            SetError(response, 500, "Could not load FAQs");
        }
    });

    server.Post("/api/chat", [](const httplib::Request &request, httplib::Response &response) {
        AuthenticatedUser user;
        if (!RequireAuthenticatedUser(request, response, user)) {
            return;
        }
        const std::int64_t chatTime = static_cast<std::int64_t>(std::time(nullptr));
        try {
            Database dbAct(g_databasePath);
            TouchSessionActive(dbAct.get(), user.sessionLogId, chatTime);
            RecordActivity(dbAct.get(), user.id, user.sessionLogId, "chat_query", "assistant", "ask_question", chatTime);
        } catch (...) {}
        try {
            const json body = json::parse(request.body);
            if (!body.is_object() || !body.contains("question") ||
                !body.at("question").is_string() ||
                NormalizeText(body.at("question").get<std::string>()).empty()) {
                SetError(response, 400, "Provide a non-empty question string");
                return;
            }
            const std::string originalQuestion = body.at("question").get<std::string>();
            if (originalQuestion.size() > 1000) {
                SetError(response, 400, "Question is too long");
                return;
            }
            std::string intentQuestion = originalQuestion;
            IntentResult intentRes = DetectChatIntent(intentQuestion);
            if (body.contains("history")) {
                if (!body.at("history").is_array() || body.at("history").size() > 6) {
                    SetError(response, 400, "Chat history must contain at most six messages");
                    return;
                }
                for (auto item = body.at("history").rbegin();
                     item != body.at("history").rend(); ++item) {
                    if (!item->is_object() || !item->contains("role") ||
                        !item->contains("text") || !item->at("role").is_string() ||
                        !item->at("text").is_string() ||
                        item->at("text").get<std::string>().size() > 1000) {
                        SetError(response, 400, "Chat history contains an invalid message");
                        return;
                    }
                    if (item->at("role") != "student") {
                        continue;
                    }
                    const std::string previousQuestion =
                        item->at("text").get<std::string>();
                    const IntentResult previousIntentRes = DetectChatIntent(previousQuestion);
                    // Use conversation history only to understand genuine follow-up questions.
                    // Do not reuse previous intent/answer if current question is a distinct question.
                    if (intentRes.intent == ChatIntent::Unknown &&
                        previousIntentRes.intent != ChatIntent::Unknown &&
                        IsGenuineFollowUpQuestion(originalQuestion)) {
                        intentRes = previousIntentRes;
                        intentQuestion = previousQuestion + " " + originalQuestion;
                    }
                    break;
                }
            }

            int studentId = user.studentId;
            if (user.role == "admin") {
                if (body.contains("student_id")) {
                    if (!body.at("student_id").is_number_integer() ||
                        body.at("student_id").get<int>() <= 0) {
                        SetError(response, 400, "Provide a valid selected student ID");
                        return;
                    }
                    studentId = body.at("student_id").get<int>();
                }
            } else if (body.contains("student_id")) {
                SetError(response, 403, "Students cannot select another student record");
                return;
            }

            static const std::vector<std::string> intentNames = {
                "unknown", "timetable", "attendance", "detention_check", "results", "fees",
                "next_exam", "student_info", "announcements", "hod_lookup", "teacher_lookup",
                "department_lookup", "subject_lookup", "classroom_lookup", "clarification", "greeting"
            };

            if (IsPersonalStudentIntent(intentRes.intent)) {
                if (user.role == "admin" && studentId <= 0) {
                    SetJsonResponse(response, 200,
                                    {{"answer", "Select a student to view their records."},
                                     {"intent", "student_selection"},
                                     {"matched_question", nullptr}});
                    return;
                }
                Database db(g_databasePath);
                const std::string answer =
                    BuildStudentDataAnswer(db.get(), studentId, intentRes.intent, intentQuestion);
                const std::string intentStr = static_cast<std::size_t>(intentRes.intent) < intentNames.size()
                                                  ? intentNames[static_cast<std::size_t>(intentRes.intent)]
                                                  : "student_data";
                SetJsonResponse(response, 200,
                                {{"answer", answer},
                                 {"intent", intentStr},
                                 {"matched_question", nullptr}});
                return;
            } else if (intentRes.intent != ChatIntent::Unknown) {
                Database db(g_databasePath);
                const std::string answer = BuildCollegeDataAnswer(db.get(), intentRes, intentQuestion);
                const std::string intentStr = static_cast<std::size_t>(intentRes.intent) < intentNames.size()
                                                  ? intentNames[static_cast<std::size_t>(intentRes.intent)]
                                                  : "college_data";
                SetJsonResponse(response, 200,
                                {{"answer", answer},
                                 {"intent", intentStr},
                                 {"matched_question", nullptr}});
                return;
            }

            const std::string question = CanonicalizeText(originalQuestion);
            Database db(g_databasePath);
            const json faqs = QueryRows(db.get(), "SELECT question, answer, keywords FROM faqs;");
            int bestScore = 0;
            json bestMatch;
            for (const auto &faq : faqs) {
                const int questionScore =
                    ScoreFaqCandidate(question, faq.at("question").get<std::string>());
                if (questionScore > bestScore) {
                    bestScore = questionScore;
                    bestMatch = faq;
                }
                const std::string keywords = faq.at("keywords").get<std::string>();
                std::size_t start = 0;
                while (start <= keywords.size()) {
                    const std::size_t end = keywords.find('|', start);
                    const std::string keyword =
                        keywords.substr(start, end == std::string::npos ? end : end - start);
                    const int score = ScoreFaqCandidate(question, keyword);
                    if (score > bestScore) {
                        bestScore = score;
                        bestMatch = faq;
                    }
                    if (end == std::string::npos) {
                        break;
                    }
                    start = end + 1;
                }
            }
            if (bestScore < 70) {
                SetJsonResponse(response, 200,
                                {{"answer", IsHinglishQuestion(originalQuestion)
                                                ? "Main aapka sawaal samajh nahi paaya. Kripya attendance, timetable, results, fees, announcements ya college information ke baare mein thoda alag tarike se poochhein."
                                                : "I could not understand that question. Please rephrase it or ask about attendance, timetable, results, fees, announcements, or college information."},
                                 {"intent", "unknown"},
                                 {"matched_question", nullptr}});
                return;
            }
            std::string answerContent = bestMatch.at("answer").get<std::string>();
            if (answerContent.find("•") != 0 && answerContent.find("Answer:") != 0) {
                answerContent = "• " + answerContent;
            }
            SetJsonResponse(response, 200,
                            {{"answer", answerContent},
                             {"intent", "faq"},
                             {"matched_question", bestMatch.at("question")}});
        } catch (const json::parse_error &) {
            SetError(response, 400, "Request body must contain valid JSON");
        } catch (const std::exception &error) {
            std::cerr << "Chat API error: " << error.what() << '\n';
            SetError(response, 500, "Could not answer the question");
        }
    });

    server.Post("/api/activity", [](const httplib::Request &request, httplib::Response &response) {
        if (!IsAllowedOrigin(request, response)) {
            return;
        }
        AuthenticatedUser user;
        if (!RequireAuthenticatedUser(request, response, user)) {
            return;
        }
        try {
            const json body = json::parse(request.body);
            if (!body.is_object()) {
                SetError(response, 400, "Request body must contain valid JSON");
                return;
            }
            const std::string activityType = body.value("type", "page_view");
            const std::string page = body.value("page", "");
            const std::string actionName = body.value("action", "");

            if (activityType != "page_view" && activityType != "action") {
                SetError(response, 400, "Invalid activity type");
                return;
            }
            if (page.empty() && actionName.empty()) {
                SetError(response, 400, "Page or action must be specified");
                return;
            }

            const std::int64_t now = static_cast<std::int64_t>(std::time(nullptr));
            Database db(g_databasePath);
            TouchSessionActive(db.get(), user.sessionLogId, now);

            if (activityType == "page_view") {
                const json recent = QueryRows(db.get(),
                    "SELECT id FROM user_activities "
                    "WHERE user_id = ? AND activity_type = 'page_view' AND page = ? "
                    "AND created_at >= ? LIMIT 1;",
                    [&user, &page, now](sqlite3_stmt *stmt) {
                        BindInt(stmt, 1, user.id);
                        BindText(stmt, 2, page);
                        BindInt64(stmt, 3, now - 5);
                    });
                if (!recent.empty()) {
                    SetJsonResponse(response, 200, {{"status", "deduplicated"}, {"page", page}});
                    return;
                }
            }

            RecordActivity(db.get(), user.id, user.sessionLogId, activityType, page, actionName, now);
            SetJsonResponse(response, 200, {{"status", "recorded"}, {"type", activityType}, {"page", page}});
        } catch (const json::parse_error &) {
            SetError(response, 400, "Request body must contain valid JSON");
        } catch (const std::exception &error) {
            std::cerr << "Activity API error: " << error.what() << '\n';
            SetError(response, 500, "Could not record activity");
        }
    });

    server.Get("/api/admin/analytics", [](const httplib::Request &request, httplib::Response &response) {
        if (!IsAllowedOrigin(request, response)) {
            return;
        }
        AuthenticatedUser user;
        if (!RequireAuthenticatedUser(request, response, user)) {
            return;
        }
        if (user.role != "admin") {
            SetError(response, 403, "Admin access required for analytics");
            return;
        }

        try {
            const std::int64_t now = static_cast<std::int64_t>(std::time(nullptr));
            Database db(g_databasePath);

            SyncDailyUsageSummaries(db.get(), now);

            const json userStats = QueryRows(db.get(),
                "SELECT "
                "(SELECT COUNT(*) FROM users) AS total_users, "
                "(SELECT COUNT(*) FROM users WHERE role = 'student') AS total_students, "
                "(SELECT COUNT(*) FROM users WHERE role = 'admin') AS total_admins;");

            const json activeStats = QueryRows(db.get(),
                "SELECT "
                "(SELECT COUNT(DISTINCT user_id) FROM user_sessions_log "
                " WHERE is_active = 1 AND last_active_time >= (? - 1800)) AS active_now, "
                "(SELECT COUNT(DISTINCT user_id) FROM user_activities "
                " WHERE strftime('%Y-%m-%d', created_at, 'unixepoch', 'localtime') = "
                "       strftime('%Y-%m-%d', ?, 'unixepoch', 'localtime')) AS active_today, "
                "(SELECT COUNT(*) FROM user_sessions_log) AS total_sessions, "
                "(SELECT COALESCE(AVG(duration_seconds), 0.0) FROM user_sessions_log WHERE duration_seconds > 0) AS avg_duration_seconds, "
                "(SELECT COUNT(*) FROM user_activities WHERE activity_type = 'chat_query') AS total_chat_queries, "
                "(SELECT COUNT(*) FROM user_activities WHERE activity_type = 'page_view') AS total_page_views;",
                [now](sqlite3_stmt *stmt) {
                    BindInt64(stmt, 1, now);
                    BindInt64(stmt, 2, now);
                });

            json summary = json::object();
            if (!userStats.empty() && !activeStats.empty()) {
                summary["total_users"] = userStats.front().value("total_users", 0);
                summary["total_students"] = userStats.front().value("total_students", 0);
                summary["total_admins"] = userStats.front().value("total_admins", 0);
                summary["active_now"] = activeStats.front().value("active_now", 0);
                summary["active_today"] = activeStats.front().value("active_today", 0);
                summary["total_sessions"] = activeStats.front().value("total_sessions", 0);
                summary["avg_session_duration_seconds"] = static_cast<int>(activeStats.front().value("avg_duration_seconds", 0.0));
                summary["total_chat_queries"] = activeStats.front().value("total_chat_queries", 0);
                summary["total_page_views"] = activeStats.front().value("total_page_views", 0);
            }

            const json pageStats = QueryRows(db.get(),
                "SELECT page, COUNT(*) AS count "
                "FROM user_activities "
                "WHERE activity_type = 'page_view' AND page IS NOT NULL AND page != '' "
                "GROUP BY page "
                "ORDER BY count DESC LIMIT 10;");

            const std::int64_t totalPageViews = summary.value("total_page_views", 0);
            json mostVisitedPages = json::array();
            for (const auto &p : pageStats) {
                const std::string pName = p.value("page", "unknown");
                const std::int64_t count = p.value("count", 0);
                const double percentage = totalPageViews > 0 ? (static_cast<double>(count) / static_cast<double>(totalPageViews) * 100.0) : 0.0;
                mostVisitedPages.push_back({
                    {"page", pName},
                    {"count", count},
                    {"percentage", std::round(percentage * 10.0) / 10.0}
                });
            }

            const json dailySummaries = QueryRows(db.get(),
                "SELECT summary_date, total_active_users, total_sessions, "
                "total_page_views, total_chat_queries, ROUND(avg_duration_seconds, 1) AS avg_duration_seconds "
                "FROM daily_usage_summaries "
                "ORDER BY summary_date DESC LIMIT 14;");

            const json weeklySummaries = QueryRows(db.get(),
                "SELECT "
                "strftime('%Y-W%W', created_at, 'unixepoch', 'localtime') AS period, "
                "COUNT(DISTINCT user_id) AS total_active_users, "
                "SUM(CASE WHEN activity_type = 'page_view' THEN 1 ELSE 0 END) AS total_page_views, "
                "SUM(CASE WHEN activity_type = 'chat_query' THEN 1 ELSE 0 END) AS total_chat_queries "
                "FROM user_activities "
                "WHERE created_at IS NOT NULL "
                "GROUP BY period "
                "ORDER BY period DESC LIMIT 8;");

            const json monthlySummaries = QueryRows(db.get(),
                "SELECT "
                "strftime('%Y-%m', created_at, 'unixepoch', 'localtime') AS period, "
                "COUNT(DISTINCT user_id) AS total_active_users, "
                "SUM(CASE WHEN activity_type = 'page_view' THEN 1 ELSE 0 END) AS total_page_views, "
                "SUM(CASE WHEN activity_type = 'chat_query' THEN 1 ELSE 0 END) AS total_chat_queries "
                "FROM user_activities "
                "WHERE created_at IS NOT NULL "
                "GROUP BY period "
                "ORDER BY period DESC LIMIT 12;");

            const json recentActivities = QueryRows(db.get(),
                "SELECT a.id, u.username, u.role, a.activity_type, a.page, a.action_name, a.created_at "
                "FROM user_activities a "
                "JOIN users u ON u.id = a.user_id "
                "ORDER BY a.created_at DESC, a.id DESC LIMIT 30;");

            SetJsonResponse(response, 200, {
                {"summary", summary},
                {"most_visited_pages", mostVisitedPages},
                {"daily_summaries", dailySummaries},
                {"weekly_summaries", weeklySummaries},
                {"monthly_summaries", monthlySummaries},
                {"recent_activities", recentActivities}
            });
        } catch (const std::exception &error) {
            std::cerr << "Admin Analytics API error: " << error.what() << '\n';
            SetError(response, 500, "Could not load analytics");
        }
    });

    const char *staticDirEnv = std::getenv("EDUMIND_STATIC_DIR");
    if (staticDirEnv && staticDirEnv[0]) {
        if (!server.set_mount_point("/", staticDirEnv)) {
            throw std::runtime_error(
                std::string("EDUMIND_STATIC_DIR is not a valid directory: ") + staticDirEnv);
        }
        std::cout << "Serving static frontend from: " << staticDirEnv << '\n';
    }

#ifdef _WIN32
    const int port = (std::getenv("EDUMIND_PORT") && std::getenv("EDUMIND_PORT")[0])
                         ? std::stoi(std::getenv("EDUMIND_PORT"))
                         : 8080;
    const char *bindAddress = "127.0.0.1";
#else
    const char *edumindPortEnv = std::getenv("EDUMIND_PORT");
    const char *vercelPortEnv = std::getenv("PORT");
    const int port = (edumindPortEnv && edumindPortEnv[0])
                         ? std::stoi(edumindPortEnv)
                         : ((vercelPortEnv && vercelPortEnv[0])
                                ? std::stoi(vercelPortEnv)
                                : 80);
    const char *bindAddress = "0.0.0.0";
#endif
    std::cout << "EduMind API listening at http://" << bindAddress << ":" << port << '\n'
              << "Using SQLite database: " << databasePath << '\n';
    if (!server.listen(bindAddress, port)) {
        std::cerr << "Could not start HTTP server on port " << port << '\n';
        return 1;
    }
    return 0;
}

} // namespace

int main(int argc, char **argv) {
    try {
        return Main(argc, argv);
    } catch (const std::exception &error) {
        std::cerr << "Startup error: " << error.what() << '\n';
        return 1;
    }
}
