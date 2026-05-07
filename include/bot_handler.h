#pragma once
#include <tgbot/tgbot.h>
#include <memory>
#include "openai_client.h"
#include "dialog_analyzer.h"

class BotHandler {
public:
    BotHandler(const std::string& tgToken, const std::string& openaiKey);
    void run();

private:
    TgBot::Bot bot_;
    std::unique_ptr<OpenAIClient> ai_;
    DialogAnalyzer analyzer_;

    void setupHandlers();

    // Обработчики команд
    void handleStart(TgBot::Message::Ptr msg);
    void handleNew(TgBot::Message::Ptr msg);
    void handleHelp(TgBot::Message::Ptr msg);

    // Главная машина состояний
    void handleMessage(TgBot::Message::Ptr msg);

    // Шаги сбора данных
    void stepAskHistory(int64_t chatId, const std::string& lang);
    void stepAskIntent(int64_t chatId, const std::string& lang);
    void stepAskTone(int64_t chatId, const std::string& lang);
    void stepProcess(int64_t chatId, TgBot::Message::Ptr msg);

    // Утилиты
    void sendTyping(int64_t chatId);
    void sendText(int64_t chatId, const std::string& text, bool markdown = false);
    TgBot::InlineKeyboardMarkup::Ptr makeToneKeyboard(const std::string& lang);
    TgBot::InlineKeyboardMarkup::Ptr makeLanguageKeyboard();
};
