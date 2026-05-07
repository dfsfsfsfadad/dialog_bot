#include "bot_handler.h"
#include <iostream>
#include <stdexcept>

BotHandler::BotHandler(const std::string& tgToken, const std::string& openaiKey)
    : bot_(tgToken)
    , ai_(std::make_unique<OpenAIClient>(openaiKey))
{
    setupHandlers();
}

void BotHandler::sendTyping(int64_t chatId) {
    bot_.getApi().sendChatAction(chatId, "typing");
}

void BotHandler::sendText(int64_t chatId, const std::string& text, bool markdown) {
    std::string parseMode = markdown ? "Markdown" : "";
    bot_.getApi().sendMessage(chatId, text, nullptr, nullptr, nullptr, parseMode);
}

TgBot::InlineKeyboardMarkup::Ptr BotHandler::makeToneKeyboard(const std::string& lang) {
    auto kb = std::make_shared<TgBot::InlineKeyboardMarkup>();
    auto btn = [](const std::string& t, const std::string& d) {
        auto b = std::make_shared<TgBot::InlineKeyboardButton>();
        b->text = t; b->callbackData = d; return b;
    };
    std::vector<TgBot::InlineKeyboardButton::Ptr> r1, r2, r3;
    if (lang == "en") {
        r1.push_back(btn("Friendly",  "tone:friendly"));
        r1.push_back(btn("Business",  "tone:business"));
        r2.push_back(btn("Playful",   "tone:playful"));
        r2.push_back(btn("Soft",      "tone:soft"));
        r3.push_back(btn("Direct",    "tone:direct"));
        r3.push_back(btn("Any - pick best", "tone:any"));
    } else if (lang == "kz") {
        r1.push_back(btn("Dostyq",    "tone:friendly"));
        r1.push_back(btn("Istelik",   "tone:business"));
        r2.push_back(btn("Oyyndy",    "tone:playful"));
        r2.push_back(btn("Zhymdy",    "tone:soft"));
        r3.push_back(btn("Tikeley",   "tone:direct"));
        r3.push_back(btn("Kez kelgen", "tone:any"));
    } else {
        r1.push_back(btn("Druzhelyubny", "tone:friendly"));
        r1.push_back(btn("Delovoy",      "tone:business"));
        r2.push_back(btn("Igrivyy",      "tone:playful"));
        r2.push_back(btn("Myagkiy",      "tone:soft"));
        r3.push_back(btn("Pryamoy",      "tone:direct"));
        r3.push_back(btn("Lyuboy",       "tone:any"));
    }
    kb->inlineKeyboard = {r1, r2, r3};
    return kb;
}

TgBot::InlineKeyboardMarkup::Ptr BotHandler::makeLanguageKeyboard() {
    auto kb = std::make_shared<TgBot::InlineKeyboardMarkup>();
    auto btn = [](const std::string& t, const std::string& d) {
        auto b = std::make_shared<TgBot::InlineKeyboardButton>();
        b->text = t; b->callbackData = d; return b;
    };
    std::vector<TgBot::InlineKeyboardButton::Ptr> row;
    row.push_back(btn("Русский",  "lang:ru"));
    row.push_back(btn("English",  "lang:en"));
    row.push_back(btn("Қазақша", "lang:kz"));
    kb->inlineKeyboard = {row};
    return kb;
}

void BotHandler::handleStart(TgBot::Message::Ptr msg) {
    analyzer_.resetSession(msg->from->id);
    auto& session = analyzer_.getSession(msg->from->id);
    session.state = UserSession::State::WAITING_LANGUAGE;
    bot_.getApi().sendMessage(msg->chat->id,
        "Choose language / Выберите язык / Тілді таңдаңыз:",
        nullptr, nullptr, makeLanguageKeyboard());
}

void BotHandler::handleNew(TgBot::Message::Ptr msg) {
    auto& session = analyzer_.getSession(msg->from->id);
    std::string lang = session.language;
    analyzer_.resetSession(msg->from->id);
    session = analyzer_.getSession(msg->from->id);
    session.language = lang;
    session.state = UserSession::State::WAITING_HISTORY;
    stepAskHistory(msg->chat->id, lang);
}

void BotHandler::handleHelp(TgBot::Message::Ptr msg) {
    auto& session = analyzer_.getSession(msg->from->id);
    std::string lang = session.language;
    if (lang == "en")
        sendText(msg->chat->id, "/new - new request\n/help - help\n1. Paste dialog history\n2. Say what you want\n3. Choose tone\n4. Get 3 variants!", false);
    else if (lang == "kz")
        sendText(msg->chat->id, "/new - zhana suranym\n1. Tarikhdyn koyyn\n2. Ne aytqys ekenin zhaz\n3. Ton tanda\n4. 3 variantty al!", false);
    else
        sendText(msg->chat->id, "/new - novyy zapros\n1. Vstavь istoriyu\n2. Chto hochesh skazat\n3. Vyberi ton\n4. Poluchi 3 varianta!", false);
}

void BotHandler::stepAskHistory(int64_t chatId, const std::string& lang) {
    if (lang == "en")
        sendText(chatId, "Step 1/3\nPaste your chat history. If none - write: no", false);
    else if (lang == "kz")
        sendText(chatId, "1/3 \u049b\u0430\u0434\u0430\u043c\n\u0421\u04b1\u0445\u0431\u0430\u0442 \u0442\u0430\u0440\u0438\u0445\u044b\u043d \u049b\u043e\u0439\u044b\u04a3\u044b\u0437. \u0411\u043e\u043b\u043c\u0430\u0441\u0430: \u0436\u043e\u049b", false);
    else
        sendText(chatId, "Shag 1/3\nVstavь istoriyu perepiski. Esli net - napishi: net", false);
}

void BotHandler::stepAskIntent(int64_t chatId, const std::string& lang) {
    if (lang == "en")
        sendText(chatId, "Step 2/3\nWhat do you want to say? Write freely.", false);
    else if (lang == "kz")
        sendText(chatId, "2/3 \u049b\u0430\u0434\u0430\u043c\n\u041d\u0435 \u0430\u0439\u0442\u049b\u044b\u04a3\u044b\u0437 \u043a\u0435\u043b\u0435\u0434\u0456? \u0415\u0440\u043a\u0456\u043d \u0436\u0430\u0437\u044b\u04a3\u044b\u0437.", false);
    else
        sendText(chatId, "\u0428\u0430\u0433 2/3\n\u0427\u0442\u043e \u0445\u043e\u0447\u0435\u0448\u044c \u0441\u043a\u0430\u0437\u0430\u0442\u044c? \u041f\u0438\u0448\u0438 \u043a\u0430\u043a \u0435\u0441\u0442\u044c.", false);
}

void BotHandler::stepAskTone(int64_t chatId, const std::string& lang) {
    std::string text;
    if (lang == "en") text = "Step 3/3\nChoose tone:";
    else if (lang == "kz") text = "3/3 \u049b\u0430\u0434\u0430\u043c\n\u0422\u043e\u043d \u0442\u0430\u04a3\u0434\u0430\u04a3\u044b\u0437:";
    else text = "\u0428\u0430\u0433 3/3\n\u0412\u044b\u0431\u0435\u0440\u0438 \u0442\u043e\u043d:";
    bot_.getApi().sendMessage(chatId, text, nullptr, nullptr, makeToneKeyboard(lang));
}

void BotHandler::stepProcess(int64_t chatId, TgBot::Message::Ptr msg) {
    auto& session = analyzer_.getSession(msg->from->id);
    std::string lang = session.language;
    sendTyping(chatId);
    if (lang == "en") sendText(chatId, "Generating variants...", false);
    else if (lang == "kz") sendText(chatId, "\u0412\u0430\u0440\u0438\u0430\u043d\u0442\u0442\u0430\u0440 \u0436\u0430\u0441\u0430\u043b\u0443\u0434\u0430...", false);
    else sendText(chatId, "\u0413\u0435\u043d\u0435\u0440\u0438\u0440\u0443\u044e \u0432\u0430\u0440\u0438\u0430\u043d\u0442\u044b...", false);
    sendTyping(chatId);

    std::string langInstruction;
    if (lang == "en") langInstruction = "Reply ONLY in English.";
    else if (lang == "kz") langInstruction = "Reply ONLY in Kazakh language.";
    else langInstruction = "Reply ONLY in Russian language.";

    try {
        auto result = ai_->generateSuggestions(
            session.dialogHistory, session.userIntent,
            session.targetTone, langInstruction);
        std::string formatted = analyzer_.formatResultMessage(result, session.userIntent, lang);
        sendText(chatId, formatted, true);
        session.state = UserSession::State::SHOWING_RESULTS;
        session.requestCount++;
    } catch (const std::exception& e) {
        sendText(chatId, std::string("Error: ") + e.what() + " Try /new.", false);
        analyzer_.resetSession(msg->from->id);
    }
}

void BotHandler::handleMessage(TgBot::Message::Ptr msg) {
    if (!msg || !msg->from) return;
    int64_t userId = msg->from->id;
    int64_t chatId = msg->chat->id;
    std::string text = msg->text;
    if (text.empty()) { sendText(chatId, "Write /new to start.", false); return; }
    auto& session = analyzer_.getSession(userId);
    std::string lang = session.language;
    switch (session.state) {
        case UserSession::State::IDLE:
        case UserSession::State::WAITING_LANGUAGE:
            bot_.getApi().sendMessage(chatId,
                "Choose language / Выберите язык / Тілді таңдаңыз:",
                nullptr, nullptr, makeLanguageKeyboard());
            break;
        case UserSession::State::WAITING_HISTORY:
            session.dialogHistory = (text=="net"||text=="-"||text=="no"||text=="zhok") ? "No history." : text;
            session.state = UserSession::State::WAITING_INTENT;
            stepAskIntent(chatId, lang); break;
        case UserSession::State::WAITING_INTENT:
            session.userIntent = text;
            session.state = UserSession::State::WAITING_TONE;
            stepAskTone(chatId, lang); break;
        case UserSession::State::WAITING_TONE:
            session.targetTone = text;
            session.state = UserSession::State::SHOWING_RESULTS;
            stepProcess(chatId, msg); break;
        case UserSession::State::SHOWING_RESULTS:
            session.userIntent = text;
            stepProcess(chatId, msg); break;
    }
}

void BotHandler::setupHandlers() {
    bot_.getEvents().onCommand("start", [this](TgBot::Message::Ptr msg){ handleStart(msg); });
    bot_.getEvents().onCommand("new",   [this](TgBot::Message::Ptr msg){ handleNew(msg); });
    bot_.getEvents().onCommand("help",  [this](TgBot::Message::Ptr msg){ handleHelp(msg); });
    bot_.getEvents().onNonCommandMessage([this](TgBot::Message::Ptr msg){ handleMessage(msg); });
    // Handle photo messages
    bot_.getEvents().onAnyMessage([this](TgBot::Message::Ptr msg) {
        if (!msg || !msg->from) return;
        if (msg->photo.empty()) return;
        int64_t userId = msg->from->id;
        int64_t chatId = msg->chat->id;
        auto& session = analyzer_.getSession(userId);
        std::string lang = session.language;

        // Get largest photo
        auto photo = msg->photo.back();
        std::string fileId = photo->fileId;

        sendTyping(chatId);
        if (lang == "en") sendText(chatId, "Reading your screenshot...", false);
        else if (lang == "kz") sendText(chatId, "\u0421\u0443\u0440\u0435\u0442 \u043e\u049b\u044b\u043b\u0443\u0434\u0430...", false);
        else sendText(chatId, "\u0427\u0438\u0442\u0430\u044e \u0441\u043a\u0440\u0438\u043d\u0448\u043e\u0442...", false);

        try {
            // Get file path from Telegram
            auto file = bot_.getApi().getFile(fileId);
            std::string fileUrl = "https://api.telegram.org/file/bot" +
                bot_.getToken() + "/" + file->filePath;

            // Download and encode to base64
            std::string base64 = ai_->downloadFile(fileUrl);

            // Extract dialog text via Vision
            std::string extractedText = ai_->analyzeImage(base64);

            // Save as dialog history and ask what to reply
            session.dialogHistory = extractedText;
            session.state = UserSession::State::WAITING_INTENT;

            if (lang == "en")
                sendText(chatId, "Got it! I read the conversation.\n\nWhat do you want to say or reply?", false);
            else if (lang == "kz")
                sendText(chatId, "\u0422\u04af\u0441\u0456\u043d\u0456\u043a\u0442\u0456! \u0421\u04b1\u0445\u0431\u0430\u0442\u0442\u044b \u043e\u049b\u044b\u0434\u044b\u043c.\n\n\u041d\u0435 \u0430\u0439\u0442\u049b\u044b\u04a3\u044b\u0437 \u043a\u0435\u043b\u0435\u0434\u0456?", false);
            else
                sendText(chatId, "\u041f\u043e\u043d\u044f\u043b! \u041f\u0440\u043e\u0447\u0438\u0442\u0430\u043b \u043f\u0435\u0440\u0435\u043f\u0438\u0441\u043a\u0443.\n\n\u0427\u0442\u043e \u0445\u043e\u0447\u0435\u0448\u044c \u043e\u0442\u0432\u0435\u0442\u0438\u0442\u044c \u0438\u043b\u0438 \u0441\u043a\u0430\u0437\u0430\u0442\u044c?", false);

        } catch (const std::exception& e) {
            sendText(chatId, std::string("Error reading image: ") + e.what(), false);
        }
    });

    bot_.getEvents().onCallbackQuery([this](TgBot::CallbackQuery::Ptr query) {
        std::string data = query->data;
        int64_t userId = query->from->id;
        int64_t chatId = query->message->chat->id;
        auto& session = analyzer_.getSession(userId);

        if (data.find("lang:") == 0) {
            std::string lang = data.substr(5);
            session.language = lang;
            session.state = UserSession::State::WAITING_HISTORY;
            std::string label = (lang=="en") ? "English" : (lang=="kz") ? "Kazakh" : "Russian";
            bot_.getApi().answerCallbackQuery(query->id, label);
            bot_.getApi().editMessageText("Language: " + label, chatId, query->message->messageId, "", "");
            stepAskHistory(chatId, lang);
        } else if (data.find("tone:") == 0) {
            std::string tone = data.substr(5);
            session.targetTone = tone;
            session.state = UserSession::State::SHOWING_RESULTS;
            bot_.getApi().answerCallbackQuery(query->id, tone);
            bot_.getApi().editMessageText("Tone: " + tone, chatId, query->message->messageId, "", "");
            auto fakeMsg = std::make_shared<TgBot::Message>();
            fakeMsg->from = query->from;
            fakeMsg->chat = query->message->chat;
            stepProcess(chatId, fakeMsg);
        }
    });
}

void BotHandler::run() {
    std::cout << "Bot started: @" << bot_.getApi().getMe()->username << "\n";
    TgBot::TgLongPoll longPoll(bot_);
    while (true) {
        try { longPoll.start(); }
        catch (const std::exception& e) { std::cerr << "Error: " << e.what() << "\n"; }
    }
}
