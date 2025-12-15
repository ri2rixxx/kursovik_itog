#include "UserManager.h"
#include <iostream>
#include <iomanip>
#include <sstream>
#include <ctime>
#include <algorithm>

// Простая функция хеширования пароля (без OpenSSL для простоты)
std::string simpleHash(const std::string& password) {
    // Простой хеш для демонстрации - в реальном проекте используйте bcrypt/scrypt
    unsigned int hash = 5381;
    
    for (char c : password) {
        hash = ((hash << 5) + hash) + c; // hash * 33 + c
    }
    
    std::stringstream ss;
    ss << std::hex << hash;
    return ss.str();
}

UserManager::UserManager(const std::string& dbPath) 
    : db(nullptr), dbPath(dbPath), isLoggedIn(false) {
    std::cout << "UserManager создан, путь к БД: " << dbPath << std::endl;
}

UserManager::~UserManager() {
    if (db) {
        sqlite3_close(db);
    }
    std::cout << "UserManager уничтожен" << std::endl;
}

bool UserManager::initialize() {
    int rc = sqlite3_open(dbPath.c_str(), &db);
    if (rc != SQLITE_OK) {
        std::cerr << "❌ Не удалось открыть БД пользователей: " << sqlite3_errmsg(db) << std::endl;
        return false;
    }
    
    std::cout << "✅ БД пользователей открыта: " << dbPath << std::endl;
    
    if (!createUsersTable() || !createStatsTable()) {
        std::cerr << "❌ Ошибка создания таблиц пользователей" << std::endl;
        return false;
    }
    
    std::cout << "✅ Таблицы пользователей созданы" << std::endl;
    return true;
}

bool UserManager::createUsersTable() {
    const char* sql = 
        "CREATE TABLE IF NOT EXISTS users ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "username TEXT UNIQUE NOT NULL,"
        "password TEXT NOT NULL,"
        "email TEXT UNIQUE NOT NULL,"
        "registration_date TEXT NOT NULL,"
        "last_login TEXT"
        ");";
    
    char* errMsg = nullptr;
    int rc = sqlite3_exec(db, sql, nullptr, nullptr, &errMsg);
    
    if (rc != SQLITE_OK) {
        std::cerr << "❌ Ошибка SQL (users): " << errMsg << std::endl;
        sqlite3_free(errMsg);
        return false;
    }
    
    return true;
}

bool UserManager::createStatsTable() {
    const char* sql = 
        "CREATE TABLE IF NOT EXISTS user_stats ("
        "user_id INTEGER UNIQUE NOT NULL,"
        "total_score INTEGER DEFAULT 0,"
        "games_played INTEGER DEFAULT 0,"
        "games_won INTEGER DEFAULT 0,"
        "total_play_time REAL DEFAULT 0,"
        "FOREIGN KEY(user_id) REFERENCES users(id)"
        ");";
    
    char* errMsg = nullptr;
    int rc = sqlite3_exec(db, sql, nullptr, nullptr, &errMsg);
    
    if (rc != SQLITE_OK) {
        std::cerr << "❌ Ошибка SQL (stats): " << errMsg << std::endl;
        sqlite3_free(errMsg);
        return false;
    }
    
    return true;
}

std::string UserManager::hashPassword(const std::string& password) {
    return simpleHash(password);
}

bool UserManager::verifyPassword(const std::string& password, const std::string& hash) {
    return hashPassword(password) == hash;
}

bool UserManager::registerUser(const std::string& username, const std::string& password, 
                             const std::string& email, std::string& errorMsg) {
    
    std::cout << "Попытка регистрации пользователя: " << username << std::endl;
    
    // Простые проверки
    if (username.empty() || password.empty() || email.empty()) {
        errorMsg = "Все поля должны быть заполнены";
        return false;
    }
    
    if (username.length() < 3) {
        errorMsg = "Имя пользователя должно содержать минимум 3 символа";
        return false;
    }
    
    if (password.length() < 4) {
        errorMsg = "Пароль должен содержать минимум 4 символа";
        return false;
    }
    
    if (email.find('@') == std::string::npos) {
        errorMsg = "Введите корректный email";
        return false;
    }
    
    // Проверка существования пользователя
    if (usernameExists(username)) {
        errorMsg = "Имя пользователя уже занято";
        return false;
    }
    
    if (emailExists(email)) {
        errorMsg = "Email уже используется";
        return false;
    }
    
    // Хеширование пароля
    std::string passwordHash = hashPassword(password);
    
    // Текущая дата
    std::time_t now = std::time(nullptr);
    std::tm* localTime = std::localtime(&now);
    char dateStr[20];
    std::strftime(dateStr, sizeof(dateStr), "%Y-%m-%d %H:%M:%S", localTime);
    
    // Вставка в базу данных
    std::string query = "INSERT INTO users (username, password, email, registration_date) VALUES (?, ?, ?, ?);";
    sqlite3_stmt* stmt;
    
    int rc = sqlite3_prepare_v2(db, query.c_str(), -1, &stmt, nullptr);
    if (rc != SQLITE_OK) {
        errorMsg = "Ошибка базы данных";
        return false;
    }
    
    sqlite3_bind_text(stmt, 1, username.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 2, passwordHash.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 3, email.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 4, dateStr, -1, SQLITE_STATIC);
    
    rc = sqlite3_step(stmt);
    bool success = (rc == SQLITE_DONE);
    
    if (success) {
        // Создаем запись статистики
        int userId = sqlite3_last_insert_rowid(db);
        std::string statsQuery = "INSERT INTO user_stats (user_id) VALUES (?);";
        sqlite3_stmt* statsStmt;
        
        if (sqlite3_prepare_v2(db, statsQuery.c_str(), -1, &statsStmt, nullptr) == SQLITE_OK) {
            sqlite3_bind_int(statsStmt, 1, userId);
            sqlite3_step(statsStmt);
            sqlite3_finalize(statsStmt);
        }
        
        std::cout << "✅ Пользователь зарегистрирован: " << username << std::endl;
    } else {
        errorMsg = "Ошибка регистрации пользователя";
    }
    
    sqlite3_finalize(stmt);
    return success;
}

bool UserManager::login(const std::string& username, const std::string& password, std::string& errorMsg) {
    std::cout << "Попытка входа пользователя: " << username << std::endl;
    
    std::string query = "SELECT id, password, email, registration_date FROM users WHERE username = ?;";
    sqlite3_stmt* stmt;
    
    int rc = sqlite3_prepare_v2(db, query.c_str(), -1, &stmt, nullptr);
    if (rc != SQLITE_OK) {
        errorMsg = "Ошибка базы данных";
        return false;
    }
    
    sqlite3_bind_text(stmt, 1, username.c_str(), -1, SQLITE_STATIC);
    
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        int userId = sqlite3_column_int(stmt, 0);
        const char* dbPassword = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
        const char* email = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
        const char* regDate = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3));
        
        if (verifyPassword(password, dbPassword)) {
            // Обновление времени последнего входа
            std::time_t now = std::time(nullptr);
            std::tm* localTime = std::localtime(&now);
            char dateStr[20];
            std::strftime(dateStr, sizeof(dateStr), "%Y-%m-%d %H:%M:%S", localTime);
            
            std::string updateQuery = "UPDATE users SET last_login = ? WHERE id = ?;";
            sqlite3_stmt* updateStmt;
            
            if (sqlite3_prepare_v2(db, updateQuery.c_str(), -1, &updateStmt, nullptr) == SQLITE_OK) {
                sqlite3_bind_text(updateStmt, 1, dateStr, -1, SQLITE_STATIC);
                sqlite3_bind_int(updateStmt, 2, userId);
                sqlite3_step(updateStmt);
                sqlite3_finalize(updateStmt);
            }
            
            // Получение статистики
            std::string statsQuery = "SELECT total_score, games_played, games_won, total_play_time FROM user_stats WHERE user_id = ?;";
            sqlite3_stmt* statsStmt;
            
            if (sqlite3_prepare_v2(db, statsQuery.c_str(), -1, &statsStmt, nullptr) == SQLITE_OK) {
                sqlite3_bind_int(statsStmt, 1, userId);
                
                if (sqlite3_step(statsStmt) == SQLITE_ROW) {
                    currentUser.id = userId;
                    currentUser.username = username;
                    currentUser.email = email;
                    currentUser.registrationDate = regDate;
                    currentUser.lastLogin = dateStr;
                    currentUser.totalScore = sqlite3_column_int(statsStmt, 0);
                    currentUser.gamesPlayed = sqlite3_column_int(statsStmt, 1);
                    currentUser.gamesWon = sqlite3_column_int(statsStmt, 2);
                    currentUser.totalPlayTime = sqlite3_column_double(statsStmt, 3);
                }
                sqlite3_finalize(statsStmt);
            }
            
            isLoggedIn = true;
            std::cout << "✅ Пользователь вошел в систему: " << username << std::endl;
            sqlite3_finalize(stmt);
            return true;
        } else {
            errorMsg = "Неверный пароль";
        }
    } else {
        errorMsg = "Пользователь не найден";
    }
    
    sqlite3_finalize(stmt);
    return false;
}

bool UserManager::logout() {
    if (isLoggedIn) {
        std::cout << "Пользователь вышел из системы: " << currentUser.username << std::endl;
        currentUser = User();
        isLoggedIn = false;
        return true;
    }
    return false;
}

bool UserManager::usernameExists(const std::string& username) {
    std::string query = "SELECT COUNT(*) FROM users WHERE username = ?;";
    sqlite3_stmt* stmt;
    
    int rc = sqlite3_prepare_v2(db, query.c_str(), -1, &stmt, nullptr);
    if (rc != SQLITE_OK) return true;
    
    sqlite3_bind_text(stmt, 1, username.c_str(), -1, SQLITE_STATIC);
    
    bool exists = false;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        exists = sqlite3_column_int(stmt, 0) > 0;
    }
    
    sqlite3_finalize(stmt);
    return exists;
}

bool UserManager::emailExists(const std::string& email) {
    std::string query = "SELECT COUNT(*) FROM users WHERE email = ?;";
    sqlite3_stmt* stmt;
    
    int rc = sqlite3_prepare_v2(db, query.c_str(), -1, &stmt, nullptr);
    if (rc != SQLITE_OK) return true;
    
    sqlite3_bind_text(stmt, 1, email.c_str(), -1, SQLITE_STATIC);
    
    bool exists = false;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        exists = sqlite3_column_int(stmt, 0) > 0;
    }
    
    sqlite3_finalize(stmt);
    return exists;
}

bool UserManager::updateStats(int score, bool won, double playTime) {
    if (!isLoggedIn) return false;
    
    std::string query = 
        "UPDATE user_stats SET "
        "total_score = total_score + ?, "
        "games_played = games_played + 1, "
        "games_won = games_won + ?, "
        "total_play_time = total_play_time + ? "
        "WHERE user_id = ?;";
    
    sqlite3_stmt* stmt;
    
    if (sqlite3_prepare_v2(db, query.c_str(), -1, &stmt, nullptr) != SQLITE_OK) {
        return false;
    }
    
    sqlite3_bind_int(stmt, 1, score);
    sqlite3_bind_int(stmt, 2, won ? 1 : 0);
    sqlite3_bind_double(stmt, 3, playTime);
    sqlite3_bind_int(stmt, 4, currentUser.id);
    
    bool success = (sqlite3_step(stmt) == SQLITE_DONE);
    sqlite3_finalize(stmt);
    
    if (success) {
        currentUser.totalScore += score;
        currentUser.gamesPlayed++;
        if (won) currentUser.gamesWon++;
        currentUser.totalPlayTime += playTime;
    }
    
    return success;
}

std::vector<User> UserManager::getLeaderboard(int limit) {
    std::vector<User> leaderboard;
    
    std::string query = 
        "SELECT u.username, s.total_score, s.games_played, s.games_won, s.total_play_time "
        "FROM users u "
        "JOIN user_stats s ON u.id = s.user_id "
        "ORDER BY s.total_score DESC "
        "LIMIT ?;";
    
    sqlite3_stmt* stmt;
    
    if (sqlite3_prepare_v2(db, query.c_str(), -1, &stmt, nullptr) != SQLITE_OK) {
        return leaderboard;
    }
    
    sqlite3_bind_int(stmt, 1, limit);
    
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        User user;
        user.username = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
        user.totalScore = sqlite3_column_int(stmt, 1);
        user.gamesPlayed = sqlite3_column_int(stmt, 2);
        user.gamesWon = sqlite3_column_int(stmt, 3);
        user.totalPlayTime = sqlite3_column_double(stmt, 4);
        
        leaderboard.push_back(user);
    }
    
    sqlite3_finalize(stmt);
    return leaderboard;
}
