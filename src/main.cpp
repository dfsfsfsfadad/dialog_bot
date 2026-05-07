#include <iostream>
#include <cstdlib>
#include <stdexcept>
#include "bot_handler.h"

int main() {
    // Читаем токены из переменных окружения
    const char* tgToken   = std::getenv("TELEGRAM_BOT_TOKEN");
    const char* openaiKey = std::getenv("OPENAI_API_KEY");

    if (!tgToken || std::string(tgToken).empty()) {
        std::cerr << "❌ Error: TELEGRAM_BOT_TOKEN environment variable not set.\n";
        std::cerr << "   Export it: export TELEGRAM_BOT_TOKEN=your_token_here\n";
        return 1;
    }
    if (!openaiKey || std::string(openaiKey).empty()) {
        std::cerr << "❌ Error: OPENAI_API_KEY environment variable not set.\n";
        std::cerr << "   Export it: export OPENAI_API_KEY=your_key_here\n";
        return 1;
    }

    std::cout << "🚀 Starting DialogHelper Bot...\n";

    try {
        BotHandler bot(tgToken, openaiKey);
        bot.run();
    } catch (const std::exception& e) {
        std::cerr << "Fatal error: " << e.what() << "\n";
        return 1;
    }

    return 0;
}
