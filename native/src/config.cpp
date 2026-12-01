#include "config.h"
#include <fstream>
#include <sstream>
#include <cctype>

static std::string Trim(const std::string& s)
{
    size_t a = s.find_first_not_of(" \t\r\n");
    size_t b = s.find_last_not_of(" \t\r\n");
    return (a == std::string::npos) ? std::string() : s.substr(a, b - a + 1);
}

static int HexVal(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

// The ini stores chat colors as text like \x01 (backslash, x, two hex digits).
// Convert them to real bytes. Exactly two hex digits are consumed.
static std::string Unescape(const std::string& in)
{
    std::string out;
    for (size_t i = 0; i < in.size(); ++i)
    {
        if (in[i] == '\\' && i + 3 < in.size() && in[i + 1] == 'x'
            && HexVal(in[i + 2]) >= 0 && HexVal(in[i + 3]) >= 0)
        {
            out.push_back(static_cast<char>(HexVal(in[i + 2]) * 16 + HexVal(in[i + 3])));
            i += 3;
        }
        else
        {
            out.push_back(in[i]);
        }
    }
    return out;
}

bool PluginConfig::Load(const char* path)
{
    std::ifstream f(path);
    if (!f.is_open())
        return false;

    std::string line;
    while (std::getline(f, line))
    {
        line = Trim(line);
        if (line.empty() || line[0] == '#' || line[0] == '/')
            continue;

        size_t eq = line.find('=');
        if (eq == std::string::npos)
            continue;

        std::string key = Trim(line.substr(0, eq));
        std::string val = Trim(line.substr(eq + 1));

        if (key == "NotVipMessage")
        {
            // Keep the leading space the C# message had (chat prefix).
            NotVipMessage = " " + Unescape(val);
        }
        else if (key == "AllowedGroups")
        {
            AllowedGroups.clear();
            std::stringstream ss(val);
            std::string token;
            while (std::getline(ss, token, ','))
            {
                token = Trim(token);
                if (!token.empty())
                    AllowedGroups.push_back(token);
            }
        }
    }
    return true;
}
