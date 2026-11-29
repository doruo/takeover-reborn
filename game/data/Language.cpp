#include "game/data/Language.h"

#include <nlohmann/json.hpp>

#include <cctype>
#include <fstream>
#include <map>
#include <set>
#include <stdexcept>
#include <vector>

namespace takeover::language {

    namespace {

        using Texts = std::map<std::string, std::string, std::less<>>;

        Texts translations;
        std::map<std::string, std::string> fontFiles;
        std::set<std::string> missing;
        std::filesystem::path missingFile;

        /// Reads a JSON file, // comments allowed.
        nlohmann::json readJson(const std::filesystem::path& file) {
            std::ifstream stream(file);

            if (!stream)
                throw std::runtime_error("missing language file " + file.string());

            try {
                return nlohmann::json::parse(stream, nullptr, true, true);
            } catch (const nlohmann::json::exception& error) {
                throw std::runtime_error(file.string() + ": " + error.what());
            }
        }

        Texts readTexts(const std::filesystem::path& file) {
            return readJson(file).value("texts", nlohmann::json::object()).get<Texts>();
        }

        /// `text` with every number replaced by {n}, and the numbers.
        std::string withoutNumbers(const std::string& text, std::vector<std::string>& numbers) {
            std::string key;

            for (std::size_t i = 0; i < text.size();) {
                if (std::isdigit(static_cast<unsigned char>(text[i]))) {
                    std::size_t end = i;

                    while (end < text.size() && (std::isdigit(static_cast<unsigned char>(text[end])) || text[end] == '.'))
                        ++end;

                    numbers.push_back(text.substr(i, end - i));
                    key += "{n}";
                    i = end;
                } else {
                    key += text[i++];
                }
            }

            return key;
        }

        bool hasLetter(const std::string& text) {
            for (const char c : text)
                if (std::isalpha(static_cast<unsigned char>(c)))
                    return true;

            return false;
        }

    } // namespace

    void load(const std::filesystem::path& file) {
        const nlohmann::json language = readJson(file);
        translations = language.value("texts", nlohmann::json::object()).get<Texts>();
        fontFiles = language.value("fonts", nlohmann::json::object()).get<std::map<std::string, std::string>>();
    }

    const std::map<std::string, std::string>& fonts() { return fontFiles; }

    std::string translate(const std::string& padded) {
        // The spaces around a text are not part of its key.
        const std::size_t first = padded.find_first_not_of(" \t\r\n");

        if (first == std::string::npos)
            return padded;

        const std::size_t last = padded.find_last_not_of(" \t\r\n");
        const std::string before = padded.substr(0, first), after = padded.substr(last + 1);
        const std::string text = padded.substr(first, last - first + 1);

        if (const auto found = translations.find(text); found != translations.end() && !found->second.empty())
            return before + found->second + after;

        std::vector<std::string> numbers;
        const std::string key = withoutNumbers(text, numbers);

        if (!numbers.empty()) {
            if (const auto found = translations.find(key); found != translations.end() && !found->second.empty()) {
                std::string result = found->second;
                std::size_t at = 0;

                for (const std::string& number : numbers) {
                    at = result.find("{n}", at);

                    if (at == std::string::npos)
                        break;

                    result.replace(at, 3, number);
                    at += number.size();
                }

                return before + result + after;
            }
        }

        if (!missingFile.empty() && hasLetter(text))
            missing.insert(numbers.empty() ? text : key);

        return padded;
    }

    void collectMissing(const std::filesystem::path& file) { missingFile = file; }

    void writeMissing() {
        if (missingFile.empty())
            return;

        nlohmann::json texts = nlohmann::json::object();

        if (std::filesystem::exists(missingFile))
            for (const auto& [english, translated] : readTexts(missingFile))
                texts[english] = translated;

        for (const std::string& english : missing)
            if (!texts.contains(english))
                texts[english] = "";

        std::ofstream(missingFile) << nlohmann::json{{"texts", texts}}.dump(4) << '\n';
    }

} // namespace takeover::language
