#include "dialog_analyzer.h"
#include "openai_client.h"
#include <sstream>

UserSession& DialogAnalyzer::getSession(int64_t userId) {
    std::lock_guard<std::mutex> lock(mutex_);
    return sessions_[userId];
}

void DialogAnalyzer::resetSession(int64_t userId) {
    std::lock_guard<std::mutex> lock(mutex_);
    sessions_[userId] = UserSession{};
}

std::string DialogAnalyzer::scoreBar(int score) {
    int filled = score / 10;
    std::string bar = "[";
    for (int i = 0; i < 10; ++i)
        bar += (i < filled) ? "#" : ".";
    bar += "]";
    return bar;
}

std::string DialogAnalyzer::probabilityLabel(int prob, const std::string& lang) {
    if (lang == "en") {
        if (prob >= 80) return "High";
        if (prob >= 55) return "Medium";
        if (prob >= 35) return "Low";
        return "Very Low";
    } else if (lang == "kz") {
        if (prob >= 80) return "Zhogary";
        if (prob >= 55) return "Orta";
        if (prob >= 35) return "Tomен";
        return "Ote tomen";
    } else {
        if (prob >= 80) return "Vysokaya";
        if (prob >= 55) return "Srednyaya";
        if (prob >= 35) return "Nizkaya";
        return "Ochen nizkaya";
    }
}

std::string DialogAnalyzer::formatResultMessage(
    const AnalysisResult& result,
    const std::string& intent,
    const std::string& lang)
{
    std::ostringstream out;

    if (lang == "en") {
        out << "*Analysis*\n";
        out << "You want: _" << intent << "_\n";
        if (!result.contextNote.empty()) out << result.contextNote << "\n";
        out << "\n";
        const std::string labels[] = {"1)", "2)", "3)"};
        for (size_t i = 0; i < result.suggestions.size() && i < 3; ++i) {
            const auto& s = result.suggestions[i];
            out << "-----\n";
            out << labels[i] << " *Variant " << (i+1) << "* - " << s.tone << "\n\n";
            out << "`" << s.text << "`\n\n";
            out << "Quality: *" << s.score << "/100* " << scoreBar(s.score) << "\n";
            out << "Reply chance: *" << s.replyProbability << "%* (" << probabilityLabel(s.replyProbability, lang) << ")\n";
            if (!s.reaction.empty()) out << "_" << s.reaction << "_\n";
            out << "\n";
        }
        out << "-----\n";
        if (!result.bestChoice.empty()) out << result.bestChoice << "\n\n";
        out << "/new - new request";
    } else if (lang == "kz") {
        out << "*Talday*\n";
        out << "Siz aytqys keledi: _" << intent << "_\n";
        if (!result.contextNote.empty()) out << result.contextNote << "\n";
        out << "\n";
        const std::string labels[] = {"1)", "2)", "3)"};
        for (size_t i = 0; i < result.suggestions.size() && i < 3; ++i) {
            const auto& s = result.suggestions[i];
            out << "-----\n";
            out << labels[i] << " *Variant " << (i+1) << "* - " << s.tone << "\n\n";
            out << "`" << s.text << "`\n\n";
            out << "Sapasy: *" << s.score << "/100* " << scoreBar(s.score) << "\n";
            out << "Zhauap beру: *" << s.replyProbability << "%* (" << probabilityLabel(s.replyProbability, lang) << ")\n";
            if (!s.reaction.empty()) out << "_" << s.reaction << "_\n";
            out << "\n";
        }
        out << "-----\n";
        if (!result.bestChoice.empty()) out << result.bestChoice << "\n\n";
        out << "/new - zhana suranym";
    } else {
        out << "*Analiz zaprosa*\n";
        out << "Ty hochesh: _" << intent << "_\n";
        if (!result.contextNote.empty()) out << result.contextNote << "\n";
        out << "\n";
        const std::string labels[] = {"1)", "2)", "3)"};
        for (size_t i = 0; i < result.suggestions.size() && i < 3; ++i) {
            const auto& s = result.suggestions[i];
            out << "-----\n";
            out << labels[i] << " *Variant " << (i+1) << "* - " << s.tone << "\n\n";
            out << "`" << s.text << "`\n\n";
            out << "Udachnost: *" << s.score << "/100* " << scoreBar(s.score) << "\n";
            out << "Veroyatnost otveta: *" << s.replyProbability << "%* (" << probabilityLabel(s.replyProbability, lang) << ")\n";
            if (!s.reaction.empty()) out << "_" << s.reaction << "_\n";
            out << "\n";
        }
        out << "-----\n";
        if (!result.bestChoice.empty()) out << result.bestChoice << "\n\n";
        out << "/new - novyy zapros";
    }
    return out.str();
}
