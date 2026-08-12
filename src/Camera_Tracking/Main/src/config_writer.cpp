#include "config_writer.h"

#include <cctype>
#include <chrono>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>

namespace fs = std::filesystem;
using namespace std;

namespace
{
    // __FILE__ resolves to this translation unit's absolute path at compile
    // time (".../Main/src/config_writer.cpp"); config.h always lives one
    // directory up, under include/. This lets the running executable find
    // the exact config.h it was built from regardless of the working
    // directory it happens to be launched from.
    fs::path configHeaderPath()
    {
        fs::path thisFile(__FILE__);
        return thisFile.parent_path().parent_path() / "include" / "config.h";
    }

    string timestampSuffix()
    {
        time_t t = chrono::system_clock::to_time_t(chrono::system_clock::now());
        tm localTm{};

#ifdef _WIN32
        localtime_s(&localTm, &t);
#else
        localtime_r(&t, &localTm);
#endif

        ostringstream out;
        out << put_time(&localTm, "%Y%m%d_%H%M%S");
        return out.str();
    }

    bool isIdentifierChar(char c)
    {
        return isalnum(static_cast<unsigned char>(c)) != 0 || c == '_';
    }

    // One physical line of config.h plus whichever line terminator it
    // originally had ("\r\n", "\n", or "" for a trailing partial line), so
    // rewriting the file does not touch unrelated lines' encoding.
    struct RawLine
    {
        string content;
        string terminator;
    };

    vector<RawLine> splitPreservingTerminators(const string& text)
    {
        vector<RawLine> lines;
        size_t pos = 0;

        while (pos < text.size())
        {
            size_t next = text.find('\n', pos);

            if (next == string::npos)
            {
                lines.push_back({ text.substr(pos), "" });
                break;
            }

            size_t end = next;
            string terminator = "\n";

            if (end > pos && text[end - 1] == '\r')
            {
                end--;
                terminator = "\r\n";
            }

            lines.push_back({ text.substr(pos, end - pos), terminator });
            pos = next + 1;
        }

        return lines;
    }

    // If `line` reads "#define <macroName> <value>...", replaces just
    // <value> with newValue and returns true, leaving spacing and any
    // trailing comment untouched. Returns false (line unmodified) unless the
    // line defines exactly macroName.
    bool tryReplaceDefineValue(string& line, const string& macroName, const string& newValue)
    {
        size_t i = 0;
        size_t n = line.size();

        while (i < n && isspace(static_cast<unsigned char>(line[i])))
            i++;

        static const string directive = "#define";
        if (line.compare(i, directive.size(), directive) != 0)
            return false;

        i += directive.size();

        if (i >= n || !isspace(static_cast<unsigned char>(line[i])))
            return false;

        while (i < n && isspace(static_cast<unsigned char>(line[i])))
            i++;

        size_t nameStart = i;
        while (i < n && isIdentifierChar(line[i]))
            i++;

        if (line.substr(nameStart, i - nameStart) != macroName)
            return false;

        while (i < n && isspace(static_cast<unsigned char>(line[i])))
            i++;

        if (i >= n)
            return false; // Macro has no value token; nothing safe to replace.

        size_t valueStart = i;
        while (i < n && !isspace(static_cast<unsigned char>(line[i])))
            i++;

        size_t valueEnd = i;

        line = line.substr(0, valueStart) + newValue + line.substr(valueEnd);
        return true;
    }
}

bool saveTunedValuesToConfigHeader(const vector<TunedConfigValue>& values, string& errorMessage)
{
    errorMessage.clear();

    if (values.empty())
    {
        errorMessage = "No tuned values to save.";
        return false;
    }

    fs::path path = configHeaderPath();

    ifstream in(path, ios::binary);
    if (!in)
    {
        errorMessage = "Could not open config.h for reading at: " + path.string();
        return false;
    }

    ostringstream buffer;
    buffer << in.rdbuf();
    in.close();

    vector<RawLine> lines = splitPreservingTerminators(buffer.str());
    vector<bool> applied(values.size(), false);

    for (RawLine& rawLine : lines)
    {
        for (size_t i = 0; i < values.size(); ++i)
        {
            if (applied[i])
                continue;

            if (tryReplaceDefineValue(rawLine.content, values[i].first, values[i].second))
            {
                applied[i] = true;
                break;
            }
        }
    }

    size_t missingCount = 0;
    for (size_t i = 0; i < values.size(); ++i)
    {
        if (!applied[i])
        {
            missingCount++;
            errorMessage += "Macro not found in config.h (skipped): " + values[i].first + "\n";
        }
    }

    fs::path backupPath = path;
    backupPath += (".bak." + timestampSuffix());

    error_code copyError;
    fs::copy_file(path, backupPath, fs::copy_options::overwrite_existing, copyError);
    if (copyError)
        errorMessage += "Warning: could not write backup file: " + backupPath.string() + "\n";

    ofstream out(path, ios::binary | ios::trunc);
    if (!out)
    {
        errorMessage += "Could not open config.h for writing at: " + path.string();
        return false;
    }

    for (const RawLine& rawLine : lines)
        out << rawLine.content << rawLine.terminator;

    out.close();

    return missingCount == 0;
}
