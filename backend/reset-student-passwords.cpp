#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <windows.h>
#include <bcrypt.h>
#include <conio.h>
#include <argon2.h>
#include <sqlite3.h>

#include <cstdint>
#include <cstring>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <unordered_set>
#include <vector>

namespace {

const int kExpectedStudentCount = 7;
const std::size_t kPasswordLength = 24;
const char kPasswordAlphabet[] =
    "ABCDEFGHJKLMNPQRSTUVWXYZabcdefghijkmnopqrstuvwxyz23456789";

struct StudentCredential {
    int userId;
    std::string name;
    std::string username;
    std::string password;
    std::string passwordHash;
};

class Database {
public:
    explicit Database(const char *path) {
        const int result = sqlite3_open_v2(
            path, &handle_, SQLITE_OPEN_READWRITE | SQLITE_OPEN_FULLMUTEX, nullptr);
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

class Statement {
public:
    Statement(sqlite3 *db, const char *sql) {
        if (sqlite3_prepare_v2(db, sql, -1, &statement_, nullptr) != SQLITE_OK) {
            throw std::runtime_error("SQLite statement could not be prepared");
        }
    }

    ~Statement() {
        if (statement_) {
            sqlite3_finalize(statement_);
        }
    }

    Statement(const Statement &) = delete;
    Statement &operator=(const Statement &) = delete;

    sqlite3_stmt *get() const { return statement_; }

private:
    sqlite3_stmt *statement_ = nullptr;
};

int ReadCount(sqlite3 *db, const char *sql) {
    Statement statement(db, sql);
    const int result = sqlite3_step(statement.get());
    if (result != SQLITE_ROW) {
        throw std::runtime_error("Could not verify sample accounts in SQLite");
    }
    return sqlite3_column_int(statement.get(), 0);
}

void SecureRandom(unsigned char *buffer, std::size_t length) {
    if (length > std::numeric_limits<ULONG>::max() ||
        !BCRYPT_SUCCESS(BCryptGenRandom(nullptr, buffer, static_cast<ULONG>(length),
                                        BCRYPT_USE_SYSTEM_PREFERRED_RNG))) {
        throw std::runtime_error("Windows secure random number generation failed");
    }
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
    SecureZeroMemory(salt, sizeof(salt));
    if (result != ARGON2_OK) {
        throw std::runtime_error(std::string("Argon2id password hashing failed: ") +
                                 argon2_error_message(result));
    }
    return std::string(encoded.data());
}

std::string GeneratePassword() {
    const std::size_t alphabetLength = sizeof(kPasswordAlphabet) - 1;
    const unsigned int acceptedByteLimit =
        256U - (256U % static_cast<unsigned int>(alphabetLength));
    std::string password;
    password.reserve(kPasswordLength);
    while (password.size() < kPasswordLength) {
        unsigned char randomBytes[32];
        SecureRandom(randomBytes, sizeof(randomBytes));
        for (unsigned char randomByte : randomBytes) {
            if (randomByte < acceptedByteLimit) {
                password.push_back(
                    kPasswordAlphabet[randomByte % alphabetLength]);
                if (password.size() == kPasswordLength) {
                    break;
                }
            }
        }
        SecureZeroMemory(randomBytes, sizeof(randomBytes));
    }
    return password;
}

void ClearCredentials(std::vector<StudentCredential> &credentials) {
    for (auto &credential : credentials) {
        if (!credential.password.empty()) {
            SecureZeroMemory(&credential.password[0], credential.password.size());
            credential.password.clear();
        }
    }
}

void Execute(sqlite3 *db, const char *sql) {
    char *error = nullptr;
    if (sqlite3_exec(db, sql, nullptr, nullptr, &error) != SQLITE_OK) {
        const std::string message = error ? error : sqlite3_errmsg(db);
        sqlite3_free(error);
        throw std::runtime_error("SQLite operation failed: " + message);
    }
}

std::vector<StudentCredential> ReadStudentCredentials(sqlite3 *db) {
    const int studentRows = ReadCount(db, "SELECT COUNT(*) FROM students;");
    const int studentAccounts = ReadCount(
        db, "SELECT COUNT(*) FROM users WHERE role = 'student';");
    const int linkedAccounts = ReadCount(
        db, "SELECT COUNT(*) FROM users AS u "
            "JOIN students AS s ON s.id = u.student_id "
            "WHERE u.role = 'student';");
    const int distinctLinkedAccounts = ReadCount(
        db, "SELECT COUNT(DISTINCT u.student_id) FROM users AS u "
            "JOIN students AS s ON s.id = u.student_id "
            "WHERE u.role = 'student';");
    if (studentRows != kExpectedStudentCount ||
        studentAccounts != kExpectedStudentCount ||
        linkedAccounts != kExpectedStudentCount ||
        distinctLinkedAccounts != kExpectedStudentCount) {
        throw std::runtime_error(
            "Safety check failed: expected exactly seven linked sample student accounts; "
            "no database changes were made");
    }

    Statement query(db,
                    "SELECT u.id, s.full_name, u.username "
                    "FROM users AS u JOIN students AS s ON s.id = u.student_id "
                    "WHERE u.role = 'student' ORDER BY s.id;");
    std::vector<StudentCredential> credentials;
    std::unordered_set<int> userIds;
    std::unordered_set<std::string> generatedPasswords;
    int result = SQLITE_OK;
    while ((result = sqlite3_step(query.get())) == SQLITE_ROW) {
        StudentCredential credential;
        credential.userId = sqlite3_column_int(query.get(), 0);
        const unsigned char *name = sqlite3_column_text(query.get(), 1);
        const unsigned char *username = sqlite3_column_text(query.get(), 2);
        credential.name = name ? reinterpret_cast<const char *>(name) : "";
        credential.username =
            username ? reinterpret_cast<const char *>(username) : "";
        if (credential.userId <= 0 || credential.name.empty() ||
            credential.username.empty() ||
            !userIds.insert(credential.userId).second) {
            throw std::runtime_error(
                "Safety check failed: student account details are incomplete or duplicated");
        }
        do {
            credential.password = GeneratePassword();
        } while (!generatedPasswords.insert(credential.password).second);
        credential.passwordHash = HashPassword(credential.password);
        credentials.push_back(std::move(credential));
    }
    if (result != SQLITE_DONE ||
        credentials.size() != static_cast<std::size_t>(kExpectedStudentCount)) {
        ClearCredentials(credentials);
        throw std::runtime_error("Could not read all seven sample Student accounts");
    }
    return credentials;
}

void ResetStudentPasswords(sqlite3 *db,
                           const std::vector<StudentCredential> &credentials) {
    Execute(db, "BEGIN IMMEDIATE;");
    try {
        Statement update(db,
                         "UPDATE users SET password_hash = ? "
                         "WHERE id = ? AND role = 'student';");
        for (const auto &credential : credentials) {
            if (sqlite3_bind_text(update.get(), 1, credential.passwordHash.c_str(),
                                  static_cast<int>(credential.passwordHash.size()),
                                  SQLITE_TRANSIENT) != SQLITE_OK ||
                sqlite3_bind_int(update.get(), 2, credential.userId) != SQLITE_OK ||
                sqlite3_step(update.get()) != SQLITE_DONE ||
                sqlite3_changes(db) != 1) {
                throw std::runtime_error(
                    "Could not update every sample Student password hash");
            }
            if (sqlite3_reset(update.get()) != SQLITE_OK ||
                sqlite3_clear_bindings(update.get()) != SQLITE_OK) {
                throw std::runtime_error("Could not prepare the next password update");
            }
        }

        Execute(db, "DELETE FROM sessions WHERE user_id IN "
                    "(SELECT id FROM users WHERE role = 'student');");
        Execute(db, "COMMIT;");
    } catch (...) {
        sqlite3_exec(db, "ROLLBACK;", nullptr, nullptr, nullptr);
        throw;
    }
}

} // namespace

int main(int argc, char **argv) {
    if (argc != 2 || !argv[1] || !argv[1][0]) {
        std::cerr << "Usage: reset_student_password.exe <existing-database-path>\n";
        return 2;
    }

    std::vector<StudentCredential> credentials;
    try {
        Database database(argv[1]);
        credentials = ReadStudentCredentials(database.get());
        ResetStudentPasswords(database.get(), credentials);
        std::cout << "Reset completed. Save these unique passwords now; "
                     "they cannot be retrieved again.\n\n"
                  << "Student name\tUsername\tPassword\n";
        for (const auto &credential : credentials) {
            std::cout << credential.name << '\t' << credential.username << '\t'
                      << credential.password << '\n';
        }
        std::cout << "\nPasswords are stored as Argon2id hashes. Student records "
                     "were not changed; existing Student sessions were revoked.\n";
        ClearCredentials(credentials);
        return 0;
    } catch (const std::exception &error) {
        ClearCredentials(credentials);
        std::cerr << "Student password reset failed: " << error.what() << '\n';
        return 1;
    }
}
