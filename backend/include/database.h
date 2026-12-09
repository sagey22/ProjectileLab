#pragma once

#include <mutex>
#include <string>
#include <vector>

struct sqlite3;

// Local SQLite storage for the problem library and the student's progress.
// The database is one file on this computer, so the app works offline.

namespace db {

struct ProblemRow {
    std::string code;      // "3.16"
    int number = 0;        // 16 (used for ordering)
    std::string title;
    std::string level;     // Beginner, Intermediate, Advanced (empty = not set yet)
    std::string category;
    std::string type;      // "projectile"
    std::string mode;      // which solver mode the backend uses
    bool ready = false;    // false = shown as "Coming soon"
    std::string summary;
    std::string note;
    std::string bookText;
    // These are stored as JSON text and sent to the frontend as real JSON.
    std::string fieldsJson = "[]";
    std::string defaultsJson = "{}";
    std::string asksJson = "[]";
    std::string findJson = "[]";
    // Progress for this problem.
    int attempts = 0;
    bool completed = false;
};

struct Progress {
    int total = 0;      // problems in the library
    int completed = 0;  // problems solved with their original values
    int attempts = 0;   // every Generate Answer on a saved problem
};

struct AttemptResult {
    int attempts = 0;           // attempts on this problem, including this one
    bool completed = false;     // is the problem completed now?
    bool newlyCompleted = false;
};

class Database {
public:
    Database();
    ~Database();
    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;

    // Opens (or creates) the file and makes sure the tables exist. ":memory:" works for tests.
    bool open(const std::string& path, std::string& error);

    // Adds a problem, or updates its text if the code already exists. Progress is kept.
    bool upsertProblem(const ProblemRow& problem, std::string& error);

    std::vector<ProblemRow> listProblems();                       // ordered by number
    bool getProblem(const std::string& code, ProblemRow& out);    // false if not found

    // Saves one Generate Answer. `original` = it used the problem's original values.
    bool recordAttempt(const std::string& code, const std::string& inputsJson, bool original,
                       AttemptResult& result, std::string& error);

    Progress progress();
    bool resetProgress(std::string& error);  // clears attempts and completion for every problem

private:
    sqlite3* conn_ = nullptr;
    std::mutex mutex_;  // Crow answers requests on several threads
};

}  // namespace db