#include "game/data/Language.h"

#include "engine/core/Utf8.h"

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
        Texts lowercase; ///< The translations by lowercase English, for texts shown in capitals.
        std::map<std::string, std::string> fontFiles;
        std::set<std::string> missing;
        std::filesystem::path missingFile;

        /// Reads a JSON file.
        nlohmann::json readJson(const std::filesystem::path& file) {
            std::ifstream stream(file);

            if (!stream)
                throw std::runtime_error("missing language file " + file.string());

            try {
                return nlohmann::json::parse(stream);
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

        /// Capitals of the Latin letters, accents included.
        std::string upper(const std::string& text) {
            std::u32string letters = kiln::decodeUtf8(text);

            for (char32_t& c : letters) {
                if ((c >= U'a' && c <= U'z') || (c >= 0xE0 && c <= 0xFE && c != 0xF7))
                    c -= 0x20;
                else if (c == 0x153)
                    c = 0x152; // œ
            }

            return kiln::encodeUtf8(letters);
        }

        std::string lower(std::string text) {
            for (char& c : text)
                c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));

            return text;
        }

        /// Whether a key is written in capitals, its {n} aside.
        bool inCapitals(std::string key) {
            for (std::size_t at; (at = key.find("{n}")) != std::string::npos;)
                key.erase(at, 3);

            return lower(key) != key && upper(key) == key;
        }

        /// The translation of a key, or nothing. A text in capitals takes the
        /// translation of its lowercase form, in capitals.
        const std::string* find(const std::string& key, std::string& capitals) {
            if (const auto found = translations.find(key); found != translations.end() && !found->second.empty())
                return &found->second;

            if (!inCapitals(key))
                return nullptr;

            const auto found = lowercase.find(lower(key));
            if (found == lowercase.end())
                return nullptr;

            capitals = upper(found->second);

            for (std::size_t at; (at = capitals.find("{N}")) != std::string::npos;)
                capitals.replace(at, 3, "{n}");

            return &capitals;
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
        lowercase.clear();

        for (const auto& [english, translated] : translations)
            if (!translated.empty())
                lowercase.emplace(lower(english), translated);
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

        std::string capitals;

        if (const std::string* found = find(text, capitals))
            return before + *found + after;

        std::vector<std::string> numbers;
        const std::string key = withoutNumbers(text, numbers);

        if (!numbers.empty()) {
            if (const std::string* found = find(key, capitals)) {
                std::string result = *found;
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
