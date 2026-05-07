#pragma once
#include <string>
#include <vector>

struct MessageSuggestion {
    std::string text;          // Текст варианта сообщения
    int score;                 // Оценка удачности (0-100)
    std::string tone;          // Тон: "дружелюбный", "деловой", "игривый" и т.д.
    std::string reaction;      // Вероятная реакция собеседника
    int replyProbability;      // Вероятность получить ответ (0-100%)
};

struct AnalysisResult {
    std::vector<MessageSuggestion> suggestions; // 3 варианта
    std::string contextNote;                    // Заметка об общем контексте диалога
    std::string bestChoice;                     // Какой вариант лучший и почему
};

class OpenAIClient {
public:
    explicit OpenAIClient(const std::string& apiKey);

    // Генерирует варианты продолжения диалога
    AnalysisResult generateSuggestions(
        const std::string& dialogHistory,
        const std::string& userIntent,
        const std::string& targetTone,
        const std::string& langInstruction = "Reply in Russian."
    );

    // Download file from Telegram
    std::string downloadFile(const std::string& fileUrl);
    // Analyze image and extract dialog text
    std::string analyzeImage(const std::string& imageBase64);

private:
    std::string apiKey_;
    std::string makeRequest(const std::string& prompt);
    AnalysisResult parseResponse(const std::string& jsonResponse);
};
