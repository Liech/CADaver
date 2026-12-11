#include "Windows/ProjectExplorer/CardTextFormatter.h"

#include <algorithm>
#include <iomanip>
#include <sstream>

CardTextFormatter::CardTextFormatter() {}

CardTextFormatter::~CardTextFormatter() {}

std::string CardTextFormatter::formatCount(size_t count)
{
    if (count < 1000)
    {
        return std::to_string(count);
    }

    std::ostringstream oss;
    oss << std::fixed << std::setprecision(1);
    if (count < 1000000)
    {
        oss << (static_cast<double>(count) / 1000.0) << "k";
    }
    else
    {
        oss << (static_cast<double>(count) / 1000000.0) << "M";
    }
    return oss.str();
}

std::string CardTextFormatter::formatSingleLinePreview(const std::string& text, size_t maxChars)
{
    std::string preview;
    preview.reserve(std::min(text.size(), maxChars + 3));
    bool lastWasSpace = true;
    for (char ch : text)
    {
        bool isSpace = (ch == '\r' || ch == '\n' || ch == '\t' || ch == ' ');
        if (isSpace)
        {
            if (!lastWasSpace)
            {
                if (preview.size() >= maxChars)
                {
                    preview += "...";
                    return preview;
                }
                preview.push_back(' ');
                lastWasSpace = true;
            }
        }
        else
        {
            if (preview.size() >= maxChars)
            {
                preview += "...";
                return preview;
            }
            preview.push_back(ch);
            lastWasSpace = false;
        }
    }

    while (!preview.empty() && preview.back() == ' ')
    {
        preview.pop_back();
    }
    return preview;
}
