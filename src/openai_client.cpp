#include "openai_client.h"
#include <curl/curl.h>
#include <nlohmann/json.hpp>
#include <stdexcept>
#include <sstream>

using json = nlohmann::json;

static size_t writeCallback(void* contents, size_t size, size_t nmemb, std::string* out) {
    size_t totalSize = size * nmemb;
    out->append(static_cast<char*>(contents), totalSize);
    return totalSize;
}

OpenAIClient::OpenAIClient(const std::string& apiKey) : apiKey_(apiKey) {}

std::string OpenAIClient::makeRequest(const std::string& prompt) {
    CURL* curl = curl_easy_init();
    if (!curl) throw std::runtime_error("Failed to init CURL");
    std::string response;
    std::string authHeader = "Authorization: Bearer " + apiKey_;
    json body = {
        {"model", "llama-3.3-70b-versatile"},
        {"max_tokens", 1500},
        {"temperature", 0.85},
        {"messages", json::array({
            {{"role", "system"}, {"content",
                "You are an expert in communication psychology. "
                "Help users craft perfect messages. "
                "Always respond STRICTLY in JSON format without markdown. "
                "ALWAYS reply in Russian language. All suggestions, analysis and comments must be in Russian."
            }},
            {{"role", "user"}, {"content", prompt}}
        })}
    };
    std::string bodyStr = body.dump();
    struct curl_slist* headers = nullptr;
    headers = curl_slist_append(headers, "Content-Type: application/json");
    headers = curl_slist_append(headers, authHeader.c_str());
    curl_easy_setopt(curl, CURLOPT_URL, "https://api.groq.com/openai/v1/chat/completions");
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS, bodyStr.c_str());
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, writeCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 30L);
    CURLcode res = curl_easy_perform(curl);
    curl_slist_free_all(headers);
    curl_easy_cleanup(curl);
    if (res != CURLE_OK)
        throw std::runtime_error(std::string("CURL error: ") + curl_easy_strerror(res));
        // Debug: print raw response
    fprintf(stderr, "RAW: %s\n", response.c_str());
    return response;
}

AnalysisResult OpenAIClient::parseResponse(const std::string& rawResponse) {
    AnalysisResult result;
    try {
        auto root = json::parse(rawResponse);
        std::string content = root["choices"][0]["message"]["content"].get<std::string>();
        // Strip markdown code blocks if present
        auto strip = [](std::string s) {
            auto p = s.find("```json");
            if (p != std::string::npos) s = s.substr(p + 7);
            p = s.find("```");
            if (p != std::string::npos) s = s.substr(0, p);
            p = s.find("{");
            if (p != std::string::npos) s = s.substr(p);
            return s;
        };
        content = strip(content);
        auto data = json::parse(content);
        result.contextNote = data.value("contextNote", "");
        result.bestChoice  = data.value("bestChoice", "");
        for (auto& s : data["suggestions"]) {
            MessageSuggestion ms;
            ms.text             = s.value("text", "");
            ms.score            = s.value("score", 50);
            ms.tone             = s.value("tone", "neutral");
            ms.reaction         = s.value("reaction", "");
            ms.replyProbability = s.value("replyProbability", 50);
            result.suggestions.push_back(ms);
        }
    } catch (const std::exception& e) {
        MessageSuggestion err;
        err.text = "Error parsing AI response. Please try again.";
        err.score = 0;
        result.suggestions.push_back(err);
    }
    return result;
}

AnalysisResult OpenAIClient::generateSuggestions(
    const std::string& dialogHistory,
    const std::string& userIntent,
    const std::string& targetTone,
    const std::string& langInstruction)
{
    std::ostringstream prompt;
    prompt << "Dialog history:\n" << dialogHistory << "\n\n";
    prompt << "What the user wants to express: " << userIntent << "\n";
    prompt << "Desired tone: " << targetTone << "\n\n";
    prompt << "Generate EXACTLY 3 message variants. Return ONLY valid JSON:\n";
    prompt << "{\n";
    prompt << "  \"contextNote\": \"brief context analysis\",\n";
    prompt << "  \"bestChoice\": \"which variant is best and why\",\n";
    prompt << "  \"suggestions\": [\n";
    prompt << "    {\"text\": \"message\", \"score\": 85, \"tone\": \"tone name\", \"reaction\": \"likely reaction\", \"replyProbability\": 80}\n";
    prompt << "  ]\n";
    prompt << "}\n";
    prompt << "score = quality (0-100), replyProbability = chance of reply (0-100).\n";
    prompt << "Make 3 variants: direct, soft, creative.\n";
    prompt << langInstruction << "\n";
    std::string raw = makeRequest(prompt.str());
    return parseResponse(raw);
}

// Download file by URL into memory, return base64
std::string OpenAIClient::downloadFile(const std::string& fileUrl) {
    CURL* curl = curl_easy_init();
    if (!curl) throw std::runtime_error("CURL init failed");
    std::string data;
    curl_easy_setopt(curl, CURLOPT_URL, fileUrl.c_str());
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, writeCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &data);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 30L);
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    CURLcode res = curl_easy_perform(curl);
    curl_easy_cleanup(curl);
    if (res != CURLE_OK)
        throw std::runtime_error(std::string("Download error: ") + curl_easy_strerror(res));
    // Base64 encode
    static const char* b64 = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string out;
    int val = 0, valb = -6;
    for (unsigned char c : data) {
        val = (val << 8) + c;
        valb += 8;
        while (valb >= 0) {
            out.push_back(b64[(val >> valb) & 0x3F]);
            valb -= 6;
        }
    }
    if (valb > -6) out.push_back(b64[((val << 8) >> (valb + 8)) & 0x3F]);
    while (out.size() % 4) out.push_back('=');
    return out;
}

// Send image to Groq Vision and extract dialog text
std::string OpenAIClient::analyzeImage(const std::string& imageBase64) {
    CURL* curl = curl_easy_init();
    if (!curl) throw std::runtime_error("CURL init failed");

    std::string response;
    std::string authHeader = "Authorization: Bearer " + apiKey_;

    json body = {
        {"model", "meta-llama/llama-4-scout-17b-16e-instruct"},
        {"max_tokens", 1000},
        {"messages", json::array({
            {{"role", "user"}, {"content", json::array({
                {{"type", "image_url"}, {"image_url", {{"url", "data:image/jpeg;base64," + imageBase64}}}},
                {{"type", "text"}, {"text",
                    "This is a screenshot of a chat conversation. "
                    "Please extract ALL the text messages from this image exactly as written. "
                    "Format: show each message on a new line with sender if visible. "
                    "Return ONLY the extracted dialog text, nothing else."
                }}
            })}}
        })}
    };

    std::string bodyStr = body.dump();
    struct curl_slist* headers = nullptr;
    headers = curl_slist_append(headers, "Content-Type: application/json");
    headers = curl_slist_append(headers, authHeader.c_str());

    curl_easy_setopt(curl, CURLOPT_URL, "https://api.groq.com/openai/v1/chat/completions");
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS, bodyStr.c_str());
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, writeCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 30L);

    CURLcode res = curl_easy_perform(curl);
    curl_slist_free_all(headers);
    curl_easy_cleanup(curl);

    if (res != CURLE_OK)
        throw std::runtime_error(std::string("CURL error: ") + curl_easy_strerror(res));

    try {
        auto root = json::parse(response);
        return root["choices"][0]["message"]["content"].get<std::string>();
    } catch (...) {
        return "Could not extract text from image.";
    }
}
