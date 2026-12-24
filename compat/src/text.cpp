// Encodings, and the dates that only udunits2 reads.
#include "compat.hpp"

#include <cstdio>

namespace {

bool digit(char c) {
    return c >= '0' && c <= '9';
}

bool letter(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
           static_cast<signed char>(c) < 0;
}

std::string trimmed(const std::string& s) {
    const std::size_t from = s.find_first_not_of(' ');
    return from == s.npos ? ""
                          : s.substr(from, s.find_last_not_of(' ') - from + 1);
}

/// Reads the text from left to right.
struct Reader {
    const std::string& text;
    std::size_t at = 0;

    char peek() const { return at < text.size() ? text[at] : '\0'; }

    bool take(char c) {
        if (peek() != c)
            return false;
        ++at;
        return true;
    }

    std::string digits() {
        const std::size_t from = at;
        while (digit(peek()))
            ++at;
        return text.substr(from, at - from);
    }

    void spaces() {
        while (take(' ')) {
        }
    }
};

bool two(const std::string& s) {
    return s.size() == 1 || s.size() == 2;
}

/// [+-]H[H][:MM], or packed: [+-][H]HMM. Without sign, it is positive.
std::optional<std::string> full_zone(const std::string& text) {
    if (text.empty() || letter(text[0]))
        return text;
    Reader r{text};
    std::string out = r.take('-') ? "-" : "+";
    if (out == "+")
        r.take('+');
    std::string hour = r.digits(), minute = "00";
    if (r.take(':')) {
        minute = r.digits();
    } else if (hour.size() == 3 || hour.size() == 4) {
        minute = hour.substr(hour.size() - 2);
        hour.resize(hour.size() - 2);
    }
    if (!two(hour) || minute.size() != 2 || r.at < text.size())
        return std::nullopt;
    return out + (hour.size() == 1 ? "0" : "") + hour + ":" + minute;
}

/// [-]YYYY[-MM[-DD]] or YYYY[MM[DD]], and [T]HH[:MM[:SS]] or [T]HH[MM[SS]].
/// Returns it in full, or nothing if it has another form.
std::optional<compat::Modern> full_date(const std::string& text) {
    Reader r{text};
    const bool negative = r.take('-');
    std::string year = r.digits(), month = "1", day = "1";
    if (r.take('-')) {
        month = r.digits();
        if (r.take('-'))
            day = r.digits();
    } else if (!negative && (year.size() == 6 || year.size() == 8)) {
        if (year.size() == 8)
            day = year.substr(6);
        month = year.substr(4, 2);
        year.resize(4);
    }
    if (year.empty() || year.size() > 4 || !two(month) || !two(day))
        return std::nullopt;
    if (r.at < text.size() && r.peek() != ' ' && r.peek() != 'T' &&
        r.peek() != 't' && r.peek() != 'Z' && r.peek() != 'U')
        return std::nullopt;
    r.spaces();
    if (!r.take('T'))
        r.take('t');

    std::string hour = "0", minute = "0", second = "0", decimals;
    if (digit(r.peek())) {
        hour = r.digits();
        if (r.take(':')) {
            minute = r.digits();
            if (r.take(':'))
                second = r.digits();
        } else if (hour.size() == 4 || hour.size() == 6) {
            if (hour.size() == 6)
                second = hour.substr(4);
            minute = hour.substr(2, 2);
            hour.resize(2);
        }
        if (r.take('.')) {
            decimals = r.digits();
            decimals.erase(decimals.find_last_not_of('0') + 1);
        }
    }
    const auto zone = full_zone(trimmed(text.substr(r.at)));
    if (!two(hour) || !two(minute) || !two(second) || !zone)
        return std::nullopt;

    int y = std::stoi(year), m = std::stoi(month), d = std::stoi(day);
    compat::Modern out;
    if (y == 0) {
        y = 1;  // there is no year 0
    } else if (negative) {
        const double date = ut_encode_date(-y, m, d);
        int y2, m2, d2, hour2, minute2;
        double second2, resolution;
        ut_decode_time(date, &y2, &m2, &d2, &hour2, &minute2, &second2,
                       &resolution);
        if (y2 != -y || m2 != m || d2 != d)
            return std::nullopt;  // the date does not exist
        out.shift = static_cast<std::int64_t>(date - ut_encode_date(1, 1, 1));
        y = m = d = 1;
    }
    char date[60];
    std::snprintf(date, sizeof date, "%04d-%02d-%02d %02d:%02d:%02d", y, m, d,
                  std::stoi(hour), std::stoi(minute), std::stoi(second));
    out.text = date;
    if (!decimals.empty())
        out.text += "." + decimals;
    if (!zone->empty())
        out.text += " " + *zone;
    return out;
}

/// Where "@", "since", "after", "from" or "ref" is, and its length.
std::pair<std::size_t, std::size_t> origin_word(const std::string& text) {
    std::string lower = text;
    for (char& c : lower)
        if (c >= 'A' && c <= 'Z')
            c = static_cast<char>(c + 32);
    std::pair<std::size_t, std::size_t> found(text.npos, 0);
    for (const char* word : {"@", " since ", " after ", " from ", " ref "}) {
        const std::size_t i = lower.find(word);
        if (i < found.first)
            found = {i, std::string(word).size()};
    }
    return found;
}

/// meter-second^-1 as meter.second^-1
std::string without_hyphens(std::string s) {
    for (std::size_t i = 1; i + 1 < s.size(); ++i)
        if (s[i] == '-' && letter(s[i + 1]) &&
            (letter(s[i - 1]) || digit(s[i - 1]) || s[i - 1] == ')'))
            s[i] = '.';
    return s;
}

/// Without the decimals that a double cannot hold, which are not exact in
/// udu++ either.
std::string short_numbers(const std::string& s) {
    std::string out;
    int digits = 0;
    bool decimals = false;
    for (char c : s) {
        if (!digit(c) && (c != '.' || decimals)) {
            digits = 0;
            decimals = false;
        } else if (c == '.') {
            decimals = true;
        } else {
            digits += digits > 0 || c != '0';
            if (decimals && digits > 18)
                continue;
        }
        out += c;
    }
    return out;
}

/// "0.01 1", as ut_format() writes numbers, as "0.01"
std::string without_one(std::string s) {
    if (s.size() > 2 && s.compare(s.size() - 2, 2, " 1") == 0)
        s.resize(s.size() - 2);
    return trimmed(s);
}

}  // namespace

compat::Modern compat::modern(const ut_system& s, const std::string& text) {
    const auto [at, length] = origin_word(text);
    if (at == text.npos)
        return {without_hyphens(without_one(short_numbers(text)))};
    const std::string unit = without_hyphens(
                          short_numbers(trimmed(text.substr(0, at)))),
                      origin = trimmed(text.substr(at + length));
    const auto u = read(s, unit);
    if (!u)
        return {text};
    const udu::detail::Canon& c = *udu::detail::Access::node(*u)->canon;
    if (c.is_point() || !s.impl->is_time(c))
        return {unit + " @ " + origin};
    auto date = full_date(origin);
    if (!date)
        return {text};
    date->text = unit + " since " + date->text;
    return *date;
}

std::string compat::from_latin1(const std::string& s) {
    std::string out;
    for (char c : s) {
        const auto x = static_cast<unsigned char>(c);
        if (x < 0x80) {
            out += c;
        } else {
            out += static_cast<char>(0xc0 | (x >> 6));
            out += static_cast<char>(0x80 | (x & 0x3f));
        }
    }
    return out;
}

std::optional<std::string> compat::to_latin1(const std::string& s) {
    std::string out;
    for (std::size_t i = 0; i < s.size(); ++i) {
        const auto x = static_cast<unsigned char>(s[i]);
        if (x < 0x80) {
            out += s[i];
        } else if ((x == 0xc2 || x == 0xc3) && i + 1 < s.size()) {
            ++i;
            out += static_cast<char>(((x & 3) << 6) |
                                     (static_cast<unsigned char>(s[i]) & 0x3f));
        } else {
            return std::nullopt;
        }
    }
    return out;
}
