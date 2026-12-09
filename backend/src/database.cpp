#include "database.h"

#include <sqlite3.h>

namespace db {

namespace {

// Runs one prepared statement and cleans up afterwards.
class Statement {
public:
    Statement(sqlite3* conn, const std::string& sql) {
        if (sqlite3_prepare_v2(conn, sql.c_str(), -1, &stmt_, nullptr) != SQLITE_OK) {
            error_ = sqlite3_errmsg(conn);
            stmt_ = nullptr;
        }
    }
    ~Statement() { if (stmt_) sqlite3_finalize(stmt_); }
    Statement(const Statement&) = delete;
    Statement& operator=(const Statement&) = delete;

    bool ok() const { return stmt_ != nullptr; }
    const std::string& error() const { return error_; }

    void bindText(int index, const std::string& value) {
        sqlite3_bind_text(stmt_, index, value.c_str(), -1, SQLITE_TRANSIENT);
    }
    void bindInt(int index, int value) { sqlite3_bind_int(stmt_, index, value); }
    bool step() { return sqlite3_step(stmt_) == SQLITE_ROW; }   // true = a row is ready
    bool run() { return sqlite3_step(stmt_) == SQLITE_DONE; }   // true = finished without error

    std::string text(int column) const {
        const unsigned char* t = sqlite3_column_text(stmt_, column);
        return t ? reinterpret_cast<const char*>(t) : "";
    }
    int integer(int column) const { return sqlite3_column_int(stmt_, column); }

private:
    sqlite3_stmt* stmt_ = nullptr;
    std::string error_;
};

bool exec(sqlite3* conn, const std::string& sql, std::string& error) {
    char* message = nullptr;
    if (sqlite3_exec(conn, sql.c_str(), nullptr, nullptr, &message) != SQLITE_OK) {
        error = message ? message : "SQLite error";
        sqlite3_free(message);
        return false;
    }
    return true;
}

// Columns shared by listProblems() and getProblem().
const char* PROBLEM_SELECT =
    "SELECT p.code, p.number, p.title, p.level, p.category, p.type, p.mode, p.ready, "
    "p.summary, p.note, p.book_text, p.fields_json, p.defaults_json, p.asks_json, p.find_json, "
    "COALESCE(g.attempts, 0), COALESCE(g.completed, 0) "
    "FROM problems p LEFT JOIN progress g ON g.problem_code = p.code ";

ProblemRow readRow(const Statement& s) {
    ProblemRow p;
    p.code = s.text(0);
    p.number = s.integer(1);
    p.title = s.text(2);
    p.level = s.text(3);
    p.category = s.text(4);
    p.type = s.text(5);
    p.mode = s.text(6);
    p.ready = s.integer(7) != 0;
    p.summary = s.text(8);
    p.note = s.text(9);
    p.bookText = s.text(10);
    p.fieldsJson = s.text(11);
    p.defaultsJson = s.text(12);
    p.asksJson = s.text(13);
    p.findJson = s.text(14);
    p.attempts = s.integer(15);
    p.completed = s.integer(16) != 0;
    return p;
}

}  // namespace

Database::Database() = default;

Database::~Database() {
    if (conn_) sqlite3_close(conn_);
}

bool Database::open(const std::string& path, std::string& error) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (conn_) { sqlite3_close(conn_); conn_ = nullptr; }
    if (sqlite3_open(path.c_str(), &conn_) != SQLITE_OK) {
        error = conn_ ? sqlite3_errmsg(conn_) : "Could not open the database.";
        if (conn_) { sqlite3_close(conn_); conn_ = nullptr; }
        return false;
    }
    sqlite3_busy_timeout(conn_, 3000);

    const char* schema =
        "PRAGMA foreign_keys = ON;"
        "CREATE TABLE IF NOT EXISTS problems ("
        "  code TEXT PRIMARY KEY,"
        "  number INTEGER NOT NULL,"
        "  title TEXT NOT NULL,"
        "  level TEXT NOT NULL DEFAULT '',"
        "  category TEXT NOT NULL DEFAULT '',"
        "  type TEXT NOT NULL DEFAULT '',"
        "  mode TEXT NOT NULL DEFAULT '',"
        "  ready INTEGER NOT NULL DEFAULT 0,"
        "  summary TEXT NOT NULL DEFAULT '',"
        "  note TEXT NOT NULL DEFAULT '',"
        "  book_text TEXT NOT NULL DEFAULT '',"
        "  fields_json TEXT NOT NULL DEFAULT '[]',"
        "  defaults_json TEXT NOT NULL DEFAULT '{}',"
        "  asks_json TEXT NOT NULL DEFAULT '[]',"
        "  find_json TEXT NOT NULL DEFAULT '[]'"
        ");"
        "CREATE TABLE IF NOT EXISTS progress ("
        "  problem_code TEXT PRIMARY KEY REFERENCES problems(code) ON DELETE CASCADE,"
        "  attempts INTEGER NOT NULL DEFAULT 0,"
        "  completed INTEGER NOT NULL DEFAULT 0,"
        "  completed_at TEXT,"
        "  last_attempt_at TEXT"
        ");"
        "CREATE TABLE IF NOT EXISTS attempts ("
        "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  problem_code TEXT NOT NULL REFERENCES problems(code) ON DELETE CASCADE,"
        "  inputs_json TEXT NOT NULL,"
        "  original INTEGER NOT NULL,"
        "  created_at TEXT NOT NULL DEFAULT (datetime('now'))"
        ");";
    return exec(conn_, schema, error);
}

bool Database::upsertProblem(const ProblemRow& p, std::string& error) {
    std::lock_guard<std::mutex> lock(mutex_);
    Statement s(conn_,
        "INSERT INTO problems (code, number, title, level, category, type, mode, ready, summary, note, "
        "book_text, fields_json, defaults_json, asks_json, find_json) "
        "VALUES (?1,?2,?3,?4,?5,?6,?7,?8,?9,?10,?11,?12,?13,?14,?15) "
        "ON CONFLICT(code) DO UPDATE SET number=?2, title=?3, level=?4, category=?5, type=?6, mode=?7, "
        "ready=?8, summary=?9, note=?10, book_text=?11, fields_json=?12, defaults_json=?13, "
        "asks_json=?14, find_json=?15");
    if (!s.ok()) { error = s.error(); return false; }
    s.bindText(1, p.code);
    s.bindInt(2, p.number);
    s.bindText(3, p.title);
    s.bindText(4, p.level);
    s.bindText(5, p.category);
    s.bindText(6, p.type);
    s.bindText(7, p.mode);
    s.bindInt(8, p.ready ? 1 : 0);
    s.bindText(9, p.summary);
    s.bindText(10, p.note);
    s.bindText(11, p.bookText);
    s.bindText(12, p.fieldsJson);
    s.bindText(13, p.defaultsJson);
    s.bindText(14, p.asksJson);
    s.bindText(15, p.findJson);
    if (!s.run()) { error = sqlite3_errmsg(conn_); return false; }
    return true;
}

std::vector<ProblemRow> Database::listProblems() {
    std::lock_guard<std::mutex> lock(mutex_);
    std::vector<ProblemRow> rows;
    Statement s(conn_, std::string(PROBLEM_SELECT) + "ORDER BY p.number");
    if (!s.ok()) return rows;
    while (s.step()) rows.push_back(readRow(s));
    return rows;
}

bool Database::getProblem(const std::string& code, ProblemRow& out) {
    std::lock_guard<std::mutex> lock(mutex_);
    Statement s(conn_, std::string(PROBLEM_SELECT) + "WHERE p.code = ?1");
    if (!s.ok()) return false;
    s.bindText(1, code);
    if (!s.step()) return false;
    out = readRow(s);
    return true;
}

bool Database::recordAttempt(const std::string& code, const std::string& inputsJson, bool original,
                             AttemptResult& result, std::string& error) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (!exec(conn_, "BEGIN", error)) return false;

    bool ok = true;
    {
        Statement insert(conn_, "INSERT INTO attempts (problem_code, inputs_json, original) VALUES (?1, ?2, ?3)");
        if (!insert.ok()) { error = insert.error(); ok = false; }
        else {
            insert.bindText(1, code);
            insert.bindText(2, inputsJson);
            insert.bindInt(3, original ? 1 : 0);
            if (!insert.run()) { error = sqlite3_errmsg(conn_); ok = false; }
        }
    }
    if (ok) {
        Statement upsert(conn_,
            "INSERT INTO progress (problem_code, attempts, completed, completed_at, last_attempt_at) "
            "VALUES (?1, 1, ?2, CASE WHEN ?2 = 1 THEN datetime('now') END, datetime('now')) "
            "ON CONFLICT(problem_code) DO UPDATE SET "
            "attempts = attempts + 1, "
            "completed_at = CASE WHEN completed = 0 AND ?2 = 1 THEN datetime('now') ELSE completed_at END, "
            "completed = CASE WHEN ?2 = 1 THEN 1 ELSE completed END, "
            "last_attempt_at = datetime('now')");
        if (!upsert.ok()) { error = upsert.error(); ok = false; }
        else {
            upsert.bindText(1, code);
            upsert.bindInt(2, original ? 1 : 0);
            if (!upsert.run()) { error = sqlite3_errmsg(conn_); ok = false; }
        }
    }
    std::string ignored;
    if (!ok) { exec(conn_, "ROLLBACK", ignored); return false; }

    // Read back the new totals for this problem.
    bool wasCompletedBefore = false;
    {
        // "newlyCompleted" = this attempt is the first original one.
        Statement count(conn_, "SELECT COUNT(*) FROM attempts WHERE problem_code = ?1 AND original = 1");
        if (count.ok()) {
            count.bindText(1, code);
            if (count.step()) wasCompletedBefore = count.integer(0) > 1;
        }
    }
    {
        Statement read(conn_, "SELECT attempts, completed FROM progress WHERE problem_code = ?1");
        if (!read.ok()) { error = read.error(); exec(conn_, "ROLLBACK", ignored); return false; }
        read.bindText(1, code);
        if (!read.step()) { error = "Progress row missing."; exec(conn_, "ROLLBACK", ignored); return false; }
        result.attempts = read.integer(0);
        result.completed = read.integer(1) != 0;
    }
    result.newlyCompleted = original && !wasCompletedBefore;
    return exec(conn_, "COMMIT", error);
}

Progress Database::progress() {
    std::lock_guard<std::mutex> lock(mutex_);
    Progress p;
    Statement total(conn_, "SELECT COUNT(*) FROM problems");
    if (total.ok() && total.step()) p.total = total.integer(0);
    Statement sums(conn_, "SELECT COALESCE(SUM(completed), 0), COALESCE(SUM(attempts), 0) FROM progress");
    if (sums.ok() && sums.step()) {
        p.completed = sums.integer(0);
        p.attempts = sums.integer(1);
    }
    return p;
}

bool Database::resetProgress(std::string& error) {
    std::lock_guard<std::mutex> lock(mutex_);
    return exec(conn_, "BEGIN; DELETE FROM attempts; DELETE FROM progress; COMMIT;", error);
}

}  // namespace db