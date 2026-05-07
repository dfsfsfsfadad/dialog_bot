#pragma once
#include <string>
#include <vector>
#include <unordered_map>
#include <mutex>

struct UserSession {
    enum class State {
        IDLE,
        WAITING_LANGUAGE,
        WAITING_HISTORY,
        WAITING_INTENT,
        WAITING_TONE,
        SHOWING_RESULTS
    };

    State state = State::IDLE;
    std::string language = "ru";
    std::string dialogHistory;
    std::string userIntent;
    std::string targetTone;
    int requestCount = 0;
};

class DialogAnalyzer {
public:
    DialogAnalyzer() = default;
    UserSession& getSession(int64_t userId);
    void resetSession(int64_t userId);
    std::string formatResultMessage(const struct AnalysisResult& result, const std::string& intent, const std::string& lang);

private:
    std::unordered_map<int64_t, UserSession> sessions_;
    std::mutex mutex_;
    std::string scoreBar(int score);
    std::string probabilityLabel(int prob, const std::string& lang);
};
