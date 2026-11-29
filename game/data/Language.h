// Language.h - the texts of the game in the player's language.
//
// English is the language the game is written in, and each English text is
// its own key. A language is a file of data/lang, mapping English texts to
// translated ones. A text missing from the file shows in English.
//
// A language file holds "texts", and "fonts" when the SWF fonts lack its
// letters (see kiln::Library::replaceFont).
//
// Numbers in a text become {n}, so "5 UNITS" and "12 UNITS" share the key
// "{n} UNITS", translated once as "{n} UNITES".
#pragma once

#include <filesystem>
#include <map>
#include <string>

namespace takeover::language {

    /// Reads a language file. Throws std::runtime_error with the file name
    /// when it can't be read.
    void load(const std::filesystem::path& file);

    /// The TrueType files of the language, relative to the data directory,
    /// by the name of the SWF font each one replaces.
    [[nodiscard]] const std::map<std::string, std::string>& fonts();

    /// The translation of `text`, or `text` itself.
    [[nodiscard]] std::string translate(const std::string& text);

    /// Remembers every text shown without a translation, and writes them to
    /// `file` at the end (see writeMissing). For translators.
    void collectMissing(const std::filesystem::path& file);

    /// Adds the texts collected to `file`, with empty translations to fill.
    void writeMissing();

} // namespace takeover::language
