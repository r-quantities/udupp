// Names, symbols and prefixes: those of the database, and those that the
// program adds and removes.
#include "compat.hpp"
#include "parser.hpp"

#include <cmath>

using namespace udu::detail;
using compat::Identifiers;

namespace {

bool is_ascii(const std::string& s) {
    return std::all_of(s.begin(), s.end(),
                       [](char c) { return static_cast<signed char>(c) >= 0; });
}

bool is_utf8(const std::string& s) {
    return find_invalid_utf8(s) == s.npos;
}

/// Lower case only for ASCII, as udunits2.
std::string lower(std::string s) {
    for (char& c : s)
        if (c >= 'A' && c <= 'Z')
            c = static_cast<char>(c + 32);
    return s;
}

/// The text as it is in the tables. If it is not UTF-8, it can only be Latin-1.
std::string key_of(const char* id, bool name, int encoding = UT_UTF8) {
    std::string s = id;
    if (encoding == UT_LATIN1 || !is_utf8(s))
        s = compat::from_latin1(s);
    return name ? lower(std::move(s)) : s;
}

bool same_word(const std::string& a, const std::string& b) {
    return lower(a) == lower(b);
}

const Identifiers& table(const ut_system& s, bool name) {
    return name ? s.names : s.symbols;
}

Identifiers& table(ut_system& s, bool name) {
    return name ? s.names : s.symbols;
}

/// Without prefixes. `id` is a text of the tables.
std::optional<udu::Unit> find(const ut_system& s, const std::string& id,
                              bool name) {
    const Identifiers& t = table(s, name);
    if (auto i = t.added.find(id); i != t.added.end())
        return i->second;
    if (t.removed.contains(id))
        return std::nullopt;
    const udu::Lookup found = s.system.lookup(id);
    if (!found.entry || !found.prefix.empty())
        return std::nullopt;
    const udu::Definition& d = found.entry->definition;
    bool is_symbol =
        std::find(d.symbols.begin(), d.symbols.end(), id) != d.symbols.end();
    if (name && is_symbol)
        is_symbol = std::none_of(
            d.names.begin(), d.names.end(), [&](const udu::Name& n) {
                return same_word(n.singular, id) ||
                       (n.plural && same_word(*n.plural, id));
            });
    if (name == is_symbol)
        return std::nullopt;
    auto u = s.system.try_parse(id);
    return u ? std::optional(*u) : std::nullopt;
}

/// The unit as a factor of an expression.
const Symbol* symbol_of(const ut_system& s, const std::string& text,
                        const udu::Unit& u) {
    const Node& n = *Access::node(u);
    const Expression& e = n.expression;
    if (e.factors.size() == 1 && e.factors[0].exp == udu::Rational(1) &&
        e.coefficient.is_one() && e.shift.num == 0 && !e.dated)
        return e.factors[0].symbol;
    if (n.canon->type == Canon::Type::instant)
        return nullptr;
    return s.impl->intern_symbol(text, n.canon);
}

/// As udunits2: a name, a symbol, or the longest prefix and the rest of the
/// text. Only one of the prefixes can be a symbol. Null if there is no such
/// unit.
const Symbol* find_symbol(const ut_system& s, const std::string& id) {
    Magnitude factor;
    std::string rest = id;
    bool symbol_seen = false;
    while (!rest.empty()) {
        for (bool name : {true, false}) {
            const auto u = find(s, name ? lower(rest) : rest, name);
            const Symbol* symbol = u ? symbol_of(s, rest, *u) : nullptr;
            if (!symbol)
                continue;
            if (rest.size() == id.size())
                return symbol;
            auto canon = s.impl->scaled(*symbol->canon, factor);
            return canon ? s.impl->intern_symbol(id, *canon) : nullptr;
        }
        std::size_t length = 0;
        for (bool name : {true, false}) {
            if (!name && symbol_seen)
                break;
            const auto& prefixes = table(s, name).prefixes;
            const std::string text = name ? lower(rest) : rest;
            for (length = rest.size(); length > 0; --length) {
                const auto i = prefixes.find(text.substr(0, length));
                if (i == prefixes.end())
                    continue;
                auto product = combine(factor, i->second);
                if (!product)
                    return nullptr;
                factor = std::move(*product);
                break;
            }
            if (length > 0) {
                symbol_seen |= !name;
                break;
            }
        }
        if (length == 0)
            return nullptr;
        rest.erase(0, length);
    }
    return nullptr;
}

/// Whether udunits2 writes the unit with its identifiers. For the units of its
/// own database, only if they are in the list: inches are "0.0254 m".
bool is_written(const udu::Definition& d) {
    static const std::set<std::string> written = {
        "meter",      "kilogram",     "second",
        "ampere",     "kelvin",       "mole",
        "candela",    "radian",       "steradian",
        "hertz",      "gram",         "newton",
        "pascal",     "joule",        "watt",
        "coulomb",    "volt",         "farad",
        "ohm",        "siemens",      "weber",
        "tesla",      "henry",        "degree_Celsius",
        "lumen",      "lux",          "katal",
        "gray",       "minute",       "hour",
        "day",        "arc_degree",   "arc_minute",
        "arc_second", "liter",        "metric_ton",
        "molecule",   "electronvolt", "unified_atomic_mass_unit"};
    static const udu::System own;
    for (const udu::Name& n : d.names)
        if (written.contains(n.singular))
            return true;
    const std::string& id =
        d.names.empty() ? d.symbols[0] : d.names[0].singular;
    const udu::Lookup found = own.lookup(id);
    return !found.entry || !found.prefix.empty();
}

/// How a unit of the database is written in an encoding.
std::optional<std::string> spelling(const udu::Definition& d, bool name,
                                    int encoding) {
    auto encoded = [&](const std::string& s) {
        return encoding == UT_LATIN1                ? compat::to_latin1(s)
               : encoding == UT_UTF8 || is_ascii(s) ? std::optional(s)
                                                    : std::nullopt;
    };
    if (!name) {
        if (encoding == UT_UTF8)  // the prime of minutes, not the apostrophe
            for (const std::string& symbol : d.symbols)
                if (!is_ascii(symbol))
                    return symbol;
        for (const std::string& symbol : d.symbols)
            if (auto text = encoded(symbol))
                return text;
        return std::nullopt;
    }
    for (const udu::Name& n : d.names) {
        std::string text = n.singular;
        if (encoding != UT_ASCII)  // no-break spaces, as udunits2
            for (std::size_t k = 0; (k = text.find('_', k)) != text.npos;)
                text.replace(k, 1, "\u00a0");
        if (auto out = encoded(text))
            return out;
    }
    return std::nullopt;
}

ut_status bad_argument(const char* function, const std::string& why) {
    compat::fail(UT_BAD_ARG, std::string(function) + "(): " + why);
    return UT_BAD_ARG;
}

ut_status exists(const char* function, const std::string& why) {
    compat::fail(UT_EXISTS, std::string(function) + "(): " + why);
    return UT_EXISTS;
}

ut_unit* unit_by(const char* function, const ut_system* s, const char* id,
                 bool name) {
    return compat::guard<ut_unit*>(nullptr, [&]() -> ut_unit* {
        if (!s || !id) {
            bad_argument(function, "NULL argument");
            return nullptr;
        }
        const auto u = find(*s, key_of(id, name), name);
        return u ? compat::wrap(function, const_cast<ut_system*>(s), *u)
                 : nullptr;
    });
}

const char* identifier_of(const char* function, const ut_unit* u, bool name,
                          ut_encoding encoding) {
    return compat::guard<const char*>(nullptr, [&]() -> const char* {
        if (!u) {
            bad_argument(function, "NULL argument");
            return nullptr;
        }
        ut_system& s = *compat::get(u).system;
        auto text =
            compat::identifier(s, compat::node(u).canon, name, encoding);
        if (!text)
            return nullptr;
        std::lock_guard<std::mutex> lock(s.lock);
        return s.texts.insert(std::move(*text)).first->c_str();
    });
}

ut_status map_to_unit(const char* function, const char* id, bool name,
                      ut_encoding encoding, const ut_unit* u) {
    return compat::guard(UT_OS, [&] {
        if (!id || !u)
            return bad_argument(function, "NULL argument");
        ut_system& s = *compat::get(u).system;
        const std::string key = key_of(id, name, encoding);
        if (const auto old = find(s, key, name)) {
            if (Access::node(*old)->canon == compat::node(u).canon)
                return UT_SUCCESS;
            return exists(function, "'" + key + "' is another unit");
        }
        table(s, name).added.insert_or_assign(key, compat::get(u).unit);
        s.modified = true;
        return UT_SUCCESS;
    });
}

ut_status unmap_to_unit(const char* function, ut_system* s, const char* id,
                        bool name, ut_encoding encoding) {
    return compat::guard(UT_OS, [&] {
        if (!s || !id)
            return bad_argument(function, "NULL argument");
        Identifiers& t = table(*s, name);
        const std::string key = key_of(id, name, encoding);
        t.added.erase(key);
        t.removed.insert(key);
        s->modified = true;
        return UT_SUCCESS;
    });
}

ut_status map_to_text(const char* function, const ut_unit* u, const char* text,
                      bool name, int encoding) {
    return compat::guard(UT_OS, [&] {
        if (!u || !text)
            return bad_argument(function, "NULL argument");
        if (encoding == UT_UTF8 && !is_utf8(text))
            return bad_argument(function, "The text is not UTF-8");
        if (encoding != UT_UTF8)
            encoding = is_ascii(text) ? UT_ASCII : UT_LATIN1;
        const auto [i, added] = table(*compat::get(u).system, name)
                                    .written[encoding]
                                    .emplace(compat::node(u).canon, text);
        if (!added && i->second != text)
            return exists(function,
                          "The unit is already written '" + i->second + "'");
        return UT_SUCCESS;
    });
}

ut_status unmap_to_text(const char* function, const ut_unit* u, bool name,
                        ut_encoding encoding) {
    return compat::guard(UT_OS, [&] {
        if (!u)
            return bad_argument(function, "NULL argument");
        table(*compat::get(u).system, name)
            .written[encoding]
            .erase(compat::node(u).canon);
        return UT_SUCCESS;
    });
}

ut_status add_prefix(const char* function, ut_system* s, const char* prefix,
                     double value, bool name) {
    return compat::guard(UT_OS, [&] {
        if (!s || !prefix || !*prefix)
            return bad_argument(function, "NULL or empty argument");
        if (value == 0 || !std::isfinite(value))
            return bad_argument(function, "Invalid value");
        Magnitude m = from_decimal(compat::decimal(std::fabs(value)));
        m.negative = value < 0;
        const auto [i, added] =
            table(*s, name).prefixes.emplace(key_of(prefix, name), m);
        if (!added && !(i->second == m))
            return exists(function, "The prefix has another value");
        s->modified |= added;
        return UT_SUCCESS;
    });
}

}  // namespace

ut_system::ut_system(udu::System s) : system(std::move(s)) {
    impl = Access::node(system.parse("1"))->system;
    const auto second = system.try_parse("second");
    has_second = second && impl->is_time(*Access::node(*second)->canon);
    for (const udu::Prefix& p : system.prefixes()) {
        const Magnitude value = from_decimal(read_decimal(p.value));
        for (const std::string& name : p.names)
            names.prefixes.emplace(lower(name), value);
        for (const std::string& symbol : p.symbols)
            symbols.prefixes.emplace(symbol, value);
    }
    std::unordered_set<const Canon*> seen;
    for (const udu::Entry& e : system.entries()) {
        const udu::Definition& d = e.definition;
        if (!is_written(d))
            continue;
        const auto u = system.try_parse(d.symbols.empty() ? d.names[0].singular
                                                          : d.symbols[0]);
        if (!u)
            continue;
        const Canon* c = Access::node(*u)->canon;
        // Numbers, such as percent, are written as such.
        if (c->dimension.empty() || !seen.insert(c).second)
            continue;
        for (bool name : {true, false})
            for (int encoding : {UT_ASCII, UT_LATIN1, UT_UTF8}) {
                auto text = spelling(d, name, encoding);
                if (text &&
                    text != compat::identifier(*this, c, name,
                                               static_cast<unsigned>(encoding)))
                    table(*this, name).written[encoding].emplace(c, *text);
            }
    }
}

std::optional<std::string> compat::identifier(const ut_system& s,
                                              const Canon* c, bool name,
                                              unsigned encoding) {
    for (unsigned e = encoding + 1; e-- > 0;) {
        const auto& texts = table(s, name).written[e];
        if (const auto i = texts.find(c); i != texts.end())
            return e == UT_LATIN1 && encoding == UT_UTF8
                       ? from_latin1(i->second)
                       : i->second;
    }
    return std::nullopt;
}

udu::Result<udu::Unit> compat::read(const ut_system& s,
                                    const std::string& text) {
    udu::ParseOptions strict;
    strict.strict = true;
    auto u = s.system.try_parse(text, strict);
    if (u && !s.modified)
        return u;
    if (!u && u.error().code == udu::Errc::invalid_utf8)
        return u;
    auto word = [&](std::string_view w) -> udu::Result<Word> {
        const std::string_view id = without_digits(w);
        // For udunits2, "a1" is always a power of "a"
        if (id.size() != w.size() && s.system.lookup(w).entry)
            if (const Symbol* symbol = find_symbol(s, std::string(w)))
                return Word{symbol, w.size()};
        if (const Symbol* symbol = find_symbol(s, std::string(id)))
            return Word{symbol, id.size()};
        udu::Error e;
        e.code = udu::Errc::unknown_identifier;
        e.message = "Unknown unit '" + std::string(id) + "'.";
        return e;
    };
    auto e = parse_expression(*s.impl, text, word, strict);
    if (!e)
        return e.error();
    return intern(const_cast<ut_system*>(&s), *e);
}

ut_unit* ut_get_unit_by_name(const ut_system* s, const char* name) {
    return unit_by("ut_get_unit_by_name", s, name, true);
}

ut_unit* ut_get_unit_by_symbol(const ut_system* s, const char* symbol) {
    return unit_by("ut_get_unit_by_symbol", s, symbol, false);
}

const char* ut_get_name(const ut_unit* u, ut_encoding encoding) {
    return identifier_of("ut_get_name", u, true, encoding);
}

const char* ut_get_symbol(const ut_unit* u, ut_encoding encoding) {
    return identifier_of("ut_get_symbol", u, false, encoding);
}

ut_status ut_add_name_prefix(ut_system* s, const char* name, double value) {
    return add_prefix("ut_add_name_prefix", s, name, value, true);
}

ut_status ut_add_symbol_prefix(ut_system* s, const char* symbol, double value) {
    return add_prefix("ut_add_symbol_prefix", s, symbol, value, false);
}

ut_status ut_map_name_to_unit(const char* name, ut_encoding encoding,
                              const ut_unit* u) {
    return map_to_unit("ut_map_name_to_unit", name, true, encoding, u);
}

ut_status ut_map_symbol_to_unit(const char* symbol, ut_encoding encoding,
                                const ut_unit* u) {
    return map_to_unit("ut_map_symbol_to_unit", symbol, false, encoding, u);
}

ut_status ut_unmap_name_to_unit(ut_system* s, const char* name,
                                ut_encoding encoding) {
    return unmap_to_unit("ut_unmap_name_to_unit", s, name, true, encoding);
}

ut_status ut_unmap_symbol_to_unit(ut_system* s, const char* symbol,
                                  ut_encoding encoding) {
    return unmap_to_unit("ut_unmap_symbol_to_unit", s, symbol, false, encoding);
}

ut_status ut_map_unit_to_name(const ut_unit* u, const char* name,
                              ut_encoding encoding) {
    return map_to_text("ut_map_unit_to_name", u, name, true, encoding);
}

ut_status ut_map_unit_to_symbol(const ut_unit* u, const char* symbol,
                                ut_encoding encoding) {
    return map_to_text("ut_map_unit_to_symbol", u, symbol, false, encoding);
}

ut_status ut_unmap_unit_to_name(const ut_unit* u, ut_encoding encoding) {
    return unmap_to_text("ut_unmap_unit_to_name", u, true, encoding);
}

ut_status ut_unmap_unit_to_symbol(const ut_unit* u, ut_encoding encoding) {
    return unmap_to_text("ut_unmap_unit_to_symbol", u, false, encoding);
}
