#include "config.h"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cctype>

static std::string Trim(const std::string& s)
{
    size_t a = s.find_first_not_of(" \t\r\n");
    size_t b = s.find_last_not_of(" \t\r\n");
    return (a == std::string::npos) ? "" : s.substr(a, b - a + 1);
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

        if      (key == "NotVipMessage")          NotVipMessage = val;
        else if (key == "TeleportVtableLinux")     TeleportVtableLinux   = std::stoi(val);
        else if (key == "TeleportVtableWindows")   TeleportVtableWindows = std::stoi(val);
        else if (key == "PlayerPawnOffset")        PlayerPawnOffset      = std::stoi(val);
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
