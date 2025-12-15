#include "Achievement.h"
#include <fstream>
#include <iostream>
#include <sstream>
#include <ctime>
#include <algorithm>
#include <filesystem>
#include <iomanip>
#include <map>

namespace fs = std::filesystem;

AchievementManager::AchievementManager() : totalScore(0), playerName("") {
    saveFilePath = "achievements.dat";
    initializeAchievements();
}

AchievementManager::AchievementManager(const std::string& playerName) 
    : totalScore(0), playerName(playerName) {
    
    saveFilePath = "achievements_" + playerName + ".dat";
    initializeAchievements();
    
    // Автоматически загружаем достижения при создании
    loadFromFile();
}

void AchievementManager::setPlayerName(const std::string& name) { 
    playerName = name; 
    saveFilePath = "achievements_" + playerName + ".dat";
    
    // Загружаем достижения для нового пользователя
    loadFromFile();
}

void AchievementManager::initializeAchievements() {
    achievements.clear();
    
    // Игровые достижения
    achievements.emplace_back(
        AchievementType::FIRST_GAME, 
        "First Step", 
        "Play your first game",
        AchievementRarity::COMMON, 
        "🎮", 1
    );
    
    achievements.emplace_back(
        AchievementType::PERFECT_GAME, 
        "Perfect Game", 
        "Find all pairs with minimum moves",
        AchievementRarity::RARE, 
        "⭐", 3  // Требуется 3 раза
    );
    
    achievements.emplace_back(
        AchievementType::SPEED_RUNNER, 
        "Speed Runner", 
        "Complete a game in less than 60 seconds",
        AchievementRarity::EPIC, 
        "⚡", 1
    );
    
    achievements.emplace_back(
        AchievementType::COMBO_MASTER, 
        "Combo Master", 
        "Find 3 pairs in a row without mistakes",
        AchievementRarity::RARE, 
        "🔥", 5  // Требуется 5 раз
    );
    
    achievements.emplace_back(
        AchievementType::DIFFICULTY_MASTER, 
        "Difficulty Master", 
        "Complete a game on Expert difficulty",
        AchievementRarity::EPIC, 
        "👑", 1
    );
    
    achievements.emplace_back(
        AchievementType::THEME_COLLECTOR, 
        "Theme Collector", 
        "Play with all card themes",
        AchievementRarity::RARE, 
        "🎨", 5  // Все 5 тем
    );
    
    achievements.emplace_back(
        AchievementType::SCORE_MILESTONE_1000, 
        "Beginner", 
        "Score 1000 points",
        AchievementRarity::COMMON, 
        "🥉", 1000
    );
    
    achievements.emplace_back(
        AchievementType::SCORE_MILESTONE_5000, 
        "Score Master", 
        "Score 5000 points",
        AchievementRarity::EPIC, 
        "🥇", 5000
    );
    
    achievements.emplace_back(
        AchievementType::MOVES_EFFICIENT, 
        "Efficient Player", 
        "Complete a game with 100% efficiency",
        AchievementRarity::RARE, 
        "📈", 3  // Требуется 3 раза
    );
    
    achievements.emplace_back(
        AchievementType::STREAK_5, 
        "Hot Streak", 
        "Win 5 games in a row",
        AchievementRarity::EPIC, 
        "🏆", 5
    );
    
    achievements.emplace_back(
        AchievementType::DAILY_PLAYER, 
        "Daily Player", 
        "Play for 7 consecutive days",
        AchievementRarity::RARE, 
        "📅", 7
    );
    
    achievements.emplace_back(
        AchievementType::MATCH_FANATIC, 
        "Match Fanatic", 
        "Find 100 pairs of cards",
        AchievementRarity::EPIC, 
        "❤️", 100
    );
    
    achievements.emplace_back(
        AchievementType::NO_MISTAKES, 
        "No Mistakes", 
        "Complete a game without wrong moves",
        AchievementRarity::LEGENDARY, 
        "💎", 1
    );
    
    achievements.emplace_back(
        AchievementType::ALL_DIFFICULTIES, 
        "Difficulty Conqueror", 
        "Complete all difficulty levels",
        AchievementRarity::LEGENDARY, 
        "👑", 4  // Все 4 уровня сложности
    );
    
    achievements.emplace_back(
        AchievementType::QUICK_THINKER, 
        "Quick Thinker", 
        "Find a pair in less than 3 seconds",
        AchievementRarity::RARE, 
        "⏱️", 10  // Требуется 10 раз
    );
}

void AchievementManager::updateAchievement(AchievementType type, int progress) {
    for (auto& achievement : achievements) {
        if (achievement.type == type) {
            achievement.addProgress(progress);
            
            if (achievement.unlocked && 
                std::find(unlockedAchievements.begin(), unlockedAchievements.end(), type) == unlockedAchievements.end()) {
                unlockedAchievements.push_back(type);
                
                // Добавляем очки за достижение
                switch (achievement.rarity) {
                    case AchievementRarity::COMMON: totalScore += 10; break;
                    case AchievementRarity::RARE: totalScore += 25; break;
                    case AchievementRarity::EPIC: totalScore += 50; break;
                    case AchievementRarity::LEGENDARY: totalScore += 100; break;
                }
                
                std::cout << "🎉 Achievement unlocked: " << achievement.title 
                          << " (" << achievement.getRarityString() << ")" << std::endl;
            }
            break;
        }
    }
}

void AchievementManager::unlockAchievement(AchievementType type) {
    updateAchievement(type, 1000);
}

void AchievementManager::checkGameAchievements(int score, int moves, int totalPairs, 
                                              double time, const std::string& difficulty, 
                                              const std::string& theme) {
    // Первая игра
    updateAchievement(AchievementType::FIRST_GAME);
    
    // Набор очков
    if (score >= 1000) updateAchievement(AchievementType::SCORE_MILESTONE_1000, score);
    if (score >= 5000) updateAchievement(AchievementType::SCORE_MILESTONE_5000, score);
    
    // Идеальная игра (ходы = пары)
    if (moves == totalPairs) {
        updateAchievement(AchievementType::PERFECT_GAME);
        updateAchievement(AchievementType::NO_MISTAKES);
    }
    
    // Эффективность
    if (moves == totalPairs) {
        updateAchievement(AchievementType::MOVES_EFFICIENT);
    }
    
    // Скоростной проход
    if (time < 60.0) { // Меньше 60 секунд
        updateAchievement(AchievementType::SPEED_RUNNER);
    }
    
    // Сложность Expert
    if (difficulty == "Expert") {
        updateAchievement(AchievementType::DIFFICULTY_MASTER);
    }
    
    // Все сложности
    static std::map<std::string, bool> difficultyPlayed;
    difficultyPlayed[difficulty] = true;
    if (difficultyPlayed.size() >= 4) { // Easy, Medium, Hard, Expert
        updateAchievement(AchievementType::ALL_DIFFICULTIES);
    }
    
    // Темы
    static std::map<std::string, bool> themePlayed;
    themePlayed[theme] = true;
    if (themePlayed.size() >= 5) { // Все 5 тем
        updateAchievement(AchievementType::THEME_COLLECTOR);
    }
    
    // Фанат карточек (общее количество найденных пар)
    static int totalPairsFound = 0;
    totalPairsFound += totalPairs;
    if (totalPairsFound >= 100) {
        updateAchievement(AchievementType::MATCH_FANATIC, totalPairs);
    }
}

bool AchievementManager::isAchievementUnlocked(AchievementType type) const {
    for (const auto& achievement : achievements) {
        if (achievement.type == type && achievement.unlocked) {
            return true;
        }
    }
    return false;
}

Achievement* AchievementManager::getAchievement(AchievementType type) {
    for (auto& achievement : achievements) {
        if (achievement.type == type) {
            return &achievement;
        }
    }
    return nullptr;
}

std::vector<Achievement> AchievementManager::getUnlockedAchievements() const {
    std::vector<Achievement> unlocked;
    for (const auto& achievement : achievements) {
        if (achievement.unlocked) {
            unlocked.push_back(achievement);
        }
    }
    return unlocked;
}

int AchievementManager::getUnlockedCount() const {
    int count = 0;
    for (const auto& achievement : achievements) {
        if (achievement.unlocked) {
            count++;
        }
    }
    return count;
}

void AchievementManager::resetProgress() {
    for (auto& achievement : achievements) {
        achievement.unlocked = false;
        achievement.progress = 0;
    }
    unlockedAchievements.clear();
    totalScore = 0;
}

void AchievementManager::saveToFile() {
    if (playerName.empty()) {
        std::cerr << "❌ Нельзя сохранить достижения: имя пользователя не установлено" << std::endl;
        return;
    }
    saveToFile(saveFilePath);
}

void AchievementManager::saveToFile(const std::string& filename) {
    try {
        std::ofstream file(filename, std::ios::binary);
        if (!file.is_open()) {
            std::cerr << "❌ Failed to save achievements: " << filename << std::endl;
            return;
        }
        
        // Сохраняем общую статистику
        file << "PLAYER:" << playerName << "\n";
        file << "TOTAL_SCORE:" << totalScore << "\n";
        file << "UNLOCKED_COUNT:" << getUnlockedCount() << "\n";
        
        // Сохраняем каждое достижение
        for (const auto& achievement : achievements) {
            file << "ACHIEVEMENT:" 
                 << static_cast<int>(achievement.type) << ","
                 << achievement.title << ","
                 << achievement.description << ","
                 << static_cast<int>(achievement.rarity) << ","
                 << (achievement.unlocked ? "1" : "0") << ","
                 << achievement.progress << ","
                 << achievement.requirement << ","
                 << achievement.icon << "\n";
        }
        
        file.close();
        std::cout << "✅ Achievements saved for " << playerName << ": " << filename << std::endl;
        
    } catch (const std::exception& e) {
        std::cerr << "❌ Error saving achievements: " << e.what() << std::endl;
    }
}

void AchievementManager::loadFromFile() {
    if (playerName.empty()) {
        std::cout << "⚠ Имя пользователя не установлено, пропускаем загрузку достижений" << std::endl;
        return;
    }
    loadFromFile(saveFilePath);
}

void AchievementManager::loadFromFile(const std::string& filename) {
    try {
        std::ifstream file(filename);
        if (!file.is_open()) {
            std::cout << "📁 Achievement file not found: " << filename << ", creating new" << std::endl;
            return;
        }
        
        std::string line;
        while (std::getline(file, line)) {
            if (line.find("PLAYER:") == 0) {
                // Проверяем, что файл принадлежит текущему пользователю
                std::string filePlayerName = line.substr(7);
                if (filePlayerName != playerName && !playerName.empty()) {
                    std::cout << "⚠ File belongs to different player: " << filePlayerName 
                              << ", expected: " << playerName << std::endl;
                }
            } else if (line.find("TOTAL_SCORE:") == 0) {
                totalScore = std::stoi(line.substr(12));
            } else if (line.find("ACHIEVEMENT:") == 0) {
                std::string data = line.substr(12);
                std::stringstream ss(data);
                std::string token;
                std::vector<std::string> tokens;
                
                while (std::getline(ss, token, ',')) {
                    tokens.push_back(token);
                }
                
                if (tokens.size() >= 8) {
                    AchievementType type = static_cast<AchievementType>(std::stoi(tokens[0]));
                    
                    for (auto& achievement : achievements) {
                        if (achievement.type == type) {
                            achievement.title = tokens[1];
                            achievement.description = tokens[2];
                            achievement.rarity = static_cast<AchievementRarity>(std::stoi(tokens[3]));
                            achievement.unlocked = (tokens[4] == "1");
                            achievement.progress = std::stoi(tokens[5]);
                            achievement.requirement = std::stoi(tokens[6]);
                            achievement.icon = tokens[7];
                            
                            if (achievement.unlocked) {
                                unlockedAchievements.push_back(type);
                            }
                            break;
                        }
                    }
                }
            }
        }
        
        file.close();
        std::cout << "✅ Achievements loaded for " << playerName << ": " << filename << std::endl;
        
    } catch (const std::exception& e) {
        std::cerr << "❌ Error loading achievements: " << e.what() << std::endl;
    }
}

void AchievementManager::recordGameResult(int score, const std::string& difficulty, const std::string& theme) {
    // Для серии побед
    static int winStreak = 0;
    static std::string lastDifficulty = "";
    
    if (score > 0) { // Победа
        winStreak++;
        if (winStreak >= 5) {
            updateAchievement(AchievementType::STREAK_5);
        }
    } else {
        winStreak = 0;
    }
    
    // Для проверки всех сложностей
    if (lastDifficulty != difficulty) {
        lastDifficulty = difficulty;
    }
}

void AchievementManager::recordDailyPlay() {
    static std::string lastPlayDate = "";
    static int consecutiveDays = 0;
    
    std::time_t now = std::time(nullptr);
    std::tm* localTime = std::localtime(&now);
    char currentDate[11];
    std::strftime(currentDate, sizeof(currentDate), "%Y-%m-%d", localTime);
    
    if (lastPlayDate != currentDate) {
        if (lastPlayDate.empty()) {
            consecutiveDays = 1;
        } else {
            consecutiveDays++;
        }
        lastPlayDate = currentDate;
        
        updateAchievement(AchievementType::DAILY_PLAYER, 1);
    }
}

void AchievementManager::recordPerfectMatch() {
    static int perfectMatchesInRow = 0;
    perfectMatchesInRow++;
    
    if (perfectMatchesInRow >= 3) {
        updateAchievement(AchievementType::COMBO_MASTER);
    }
}

void AchievementManager::recordQuickMatch(double time) {
    if (time < 3.0) { // Меньше 3 секунд
        updateAchievement(AchievementType::QUICK_THINKER);
    }
}
