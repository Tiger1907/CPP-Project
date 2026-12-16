#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <algorithm>
#include <chrono>
#include <random>
#include <cctype>
#include <limits>

#ifdef _WIN32
#include <windows.h>
#endif

using namespace std;

struct Question {
    string category;
    string text;
    string options[4];
    char correctOption;
    int points;
};

struct PlayerScore {
    string name;
    int score;
    double percentage;
};

vector<Question> loadQuestions(const string& filename) {
    vector<Question> questions;
    ifstream file(filename);

    if (!file.is_open()) {
        cout << "Error: Could not open " << filename << "\n";
        return questions;
    }

    string line;
    bool isHeader = true;

    while (getline(file, line)) {
        if (line.empty()) continue;

        if (isHeader) {
            isHeader = false;
            if (line.find("Category,Question") != string::npos) {
                continue;
            }
        }

        stringstream ss(line);
        Question q;
        string correctStr, pointsStr;

        getline(ss, q.category, ',');
        getline(ss, q.text, ',');
        getline(ss, q.options[0], ',');
        getline(ss, q.options[1], ',');
        getline(ss, q.options[2], ',');
        getline(ss, q.options[3], ',');
        getline(ss, correctStr, ',');
        getline(ss, pointsStr, ',');

        if (!correctStr.empty() && !pointsStr.empty()) {
            q.correctOption = static_cast<char>(toupper(static_cast<unsigned char>(correctStr[0])));
            try {
                q.points = stoi(pointsStr);
            } catch (...) {
                q.points = 100;
            }
            questions.push_back(q);
        }
    }

    file.close();
    return questions;
}

vector<PlayerScore> loadLeaderboard(const string& filename) {
    vector<PlayerScore> board;
    ifstream file(filename);
    if (!file.is_open()) return board;

    string line;
    while (getline(file, line)) {
        if (line.empty()) continue;
        stringstream ss(line);
        PlayerScore p;
        string scoreStr, percStr;

        getline(ss, p.name, ',');
        getline(ss, scoreStr, ',');
        getline(ss, percStr, ',');

        if (!p.name.empty() && !scoreStr.empty() && !percStr.empty()) {
            try {
                p.score = stoi(scoreStr);
                p.percentage = stod(percStr);
                board.push_back(p);
            } catch (...) {
                continue;
            }
        }
    }

    file.close();
    return board;
}

void saveLeaderboard(const string& filename, vector<PlayerScore>& board) {
    sort(board.begin(), board.end(), [](const PlayerScore& a, const PlayerScore& b) {
        if (a.score != b.score) {
            return a.score > b.score;
        }
        return a.percentage > b.percentage;
    });

    if (board.size() > 10) {
        board.resize(10);
    }

    ofstream file(filename);
    for (const auto& p : board) {
        file << p.name << "," << p.score << "," << p.percentage << "\n";
    }
    file.close();
}

void displayLeaderboard(const vector<PlayerScore>& board) {
    cout << "\n================ TOP 10 LEADERBOARD ================\n";
    if (board.empty()) {
        cout << "No scores recorded yet. Be the first to play!\n";
    } else {
        for (size_t i = 0; i < board.size(); ++i) {
            cout << i + 1 << ". " << board[i].name
                 << " | Score: " << board[i].score << " pts"
                 << " | Accuracy: " << board[i].percentage << "%\n";
        }
    }
    cout << "====================================================\n\n";
}

int readSafeInt(int minVal, int maxVal) {
    int val;
    while (true) {
        if (cin >> val && val >= minVal && val <= maxVal) {
            return val;
        }
        cout << "Invalid input. Enter a number between " << minVal << " and " << maxVal << ": ";
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
    }
}

void playGame(const vector<Question>& allQuestions, const string& leaderboardFile) {
    string playerName;
    cout << "\nEnter player name: ";
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    getline(cin, playerName);
    if (playerName.empty()) playerName = "Player";

    replace(playerName.begin(), playerName.end(), ',', ' ');

    vector<string> categories;
    for (const auto& q : allQuestions) {
        if (find(categories.begin(), categories.end(), q.category) == categories.end()) {
            categories.push_back(q.category);
        }
    }

    cout << "\nAvailable Categories / Difficulty Levels:\n";
    cout << "0. All Categories (" << allQuestions.size() << " questions)\n";
    for (size_t i = 0; i < categories.size(); ++i) {
        cout << i + 1 << ". " << categories[i] << "\n";
    }

    cout << "Choose category number: ";
    int catChoice = readSafeInt(0, static_cast<int>(categories.size()));

    vector<Question> quizQuestions;
    if (catChoice == 0) {
        quizQuestions = allQuestions;
    } else {
        string chosenCat = categories[catChoice - 1];
        for (const auto& q : allQuestions) {
            if (q.category == chosenCat) {
                quizQuestions.push_back(q);
            }
        }
    }

    random_device rd;
    mt19937 gen(rd());
    shuffle(quizQuestions.begin(), quizQuestions.end(), gen);

    int maxQ = static_cast<int>(quizQuestions.size());
    cout << "How many questions do you want to play? (1 - " << maxQ << ", recommended: 5 or 10): ";
    int numQuestions = readSafeInt(1, maxQ);
    quizQuestions.resize(numQuestions);

    int correctCount = 0;
    int totalScore = 0;
    const int TIME_LIMIT = 20;

    cout << "\n--- Quiz Started! (" << TIME_LIMIT << " seconds per question) ---\n";

    for (int i = 0; i < numQuestions; ++i) {
        cout << "\n----------------------------------------------------\n";
        cout << "Question " << i + 1 << "/" << numQuestions
             << " | [" << quizQuestions[i].category << "]"
             << " | (" << quizQuestions[i].points << " pts)\n";
        cout << quizQuestions[i].text << "\n";
        cout << "  A) " << quizQuestions[i].options[0] << "\n";
        cout << "  B) " << quizQuestions[i].options[1] << "\n";
        cout << "  C) " << quizQuestions[i].options[2] << "\n";
        cout << "  D) " << quizQuestions[i].options[3] << "\n";

        auto startTime = chrono::steady_clock::now();

        char answer;
        while (true) {
            cout << "Your answer (A/B/C/D): ";
            cin >> answer;
            answer = static_cast<char>(toupper(static_cast<unsigned char>(answer)));
            if (answer == 'A' || answer == 'B' || answer == 'C' || answer == 'D') {
                break;
            }
            cout << "Please enter A, B, C, or D.\n";
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
        }

        auto endTime = chrono::steady_clock::now();
        auto elapsedSeconds = chrono::duration_cast<chrono::seconds>(endTime - startTime).count();

        if (elapsedSeconds > TIME_LIMIT) {
            cout << "Time's up! You took " << elapsedSeconds << "s (Limit: " << TIME_LIMIT << "s). Answer not counted.\n";
        } else if (answer == quizQuestions[i].correctOption) {
            cout << "Correct! +" << quizQuestions[i].points << " pts (Answered in " << elapsedSeconds << "s)\n";
            correctCount++;
            totalScore += quizQuestions[i].points;
        } else {
            cout << "Wrong! The correct answer was (" << quizQuestions[i].correctOption << ").\n";
        }
    }

    int wrongCount = numQuestions - correctCount;
    double percentage = (numQuestions > 0) ? (static_cast<double>(correctCount) / numQuestions) * 100.0 : 0.0;

    cout << "\n================ QUIZ RESULTS ================\n";
    cout << "Player          : " << playerName << "\n";
    cout << "Correct Answers : " << correctCount << " / " << numQuestions << "\n";
    cout << "Wrong Answers   : " << wrongCount << "\n";
    cout << "Accuracy        : " << percentage << "%\n";
    cout << "Total Score     : " << totalScore << " pts\n";
    cout << "==============================================\n\n";

    vector<PlayerScore> board = loadLeaderboard(leaderboardFile);
    board.push_back({playerName, totalScore, percentage});
    saveLeaderboard(leaderboardFile, board);
}

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    const string QUESTIONS_FILE = "questions.csv";
    const string LEADERBOARD_FILE = "leaderboard.csv";

    vector<Question> questions = loadQuestions(QUESTIONS_FILE);
    if (questions.empty()) {
        cout << "Please make sure 'questions.csv' is in the same folder as the program.\n";
        return 1;
    }

    cout << "Loaded " << questions.size() << " questions successfully from " << QUESTIONS_FILE << "!\n\n";

    int choice;
    do {
        cout << "=== QUIZ BOWL TRIVIA GAME ===\n";
        cout << "1. Start New Quiz\n";
        cout << "2. View Top 10 Leaderboard\n";
        cout << "3. Exit\n";
        cout << "Enter your choice: ";
        choice = readSafeInt(1, 3);

        switch (choice) {
            case 1:
                playGame(questions, LEADERBOARD_FILE);
                break;
            case 2: {
                vector<PlayerScore> board = loadLeaderboard(LEADERBOARD_FILE);
                displayLeaderboard(board);
                break;
            }
            case 3:
                cout << "Thanks for playing! Goodbye.\n";
                break;
        }
    } while (choice != 3);

    return 0;
}
