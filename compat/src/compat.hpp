// Shared by the files that implement udunits2.h.
#pragma once

#include "core.hpp"

// The header is that of udunits2, without changes. All it declares is visible.
#ifdef __GNUC__
#pragma GCC visibility push(default)
#endif
#include <udunits2.h>
#ifdef __GNUC__
#pragma GCC visibility pop
#endif

#include <cstring>
#include <mutex>
#include <optional>
#include <set>
#include <string>
#include <unordered_map>
#include <unordered_set>

namespace compat {

/// What the program changes in the names or in the symbols of a system. All the
/// texts are in UTF-8, and names are in lower case.
struct Identifiers {
    std::unordered_map<std::string, udu::Unit> added;
    std::unordered_set<std::string> removed;  ///< from the database
    /// All of them, also those of the database.
    std::unordered_map<std::string, udu::detail::Magnitude> prefixes;
    /// How units are written in ASCII, Latin-1 and UTF-8. If there is no text
    /// in an encoding, that of the previous one is used.
    std::unordered_map<const udu::detail::Canon*, std::string> written[3];
};

}  // namespace compat

/// Definitions are not in the system of udu++, but in the tables above, which
/// are looked up first.
struct ut_system {
    explicit ut_system(udu::System s);

    udu::System system;
    udu::detail::SystemImpl* impl;
    compat::Identifiers names, symbols;
    bool modified = false;  ///< by the program
    bool has_second = false;
    /// Texts whose address was given to the user.
    std::mutex lock;
    std::set<std::string> texts;
};

namespace compat {

/// What a ut_unit points to.
struct Handle {
    udu::Unit unit;
    ut_system* system;
};

inline const Handle& get(const ut_unit* u) {
    return *reinterpret_cast<const Handle*>(u);
}

inline const udu::detail::Node& node(const ut_unit* u) {
    return *udu::detail::Access::node(get(u).unit);
}

void set(ut_status);
/// Sets the status, and calls the handler of the user with the message.
void fail(ut_status, const std::string& message);
/// The same for an error of udu++.
void fail(const char* function, const udu::Error&);

/// A new unit. Those that udunits2 cannot represent, such as m^(1/2) and dB/m,
/// are an error.
ut_unit* wrap(const char* function, ut_system*, const udu::Result<udu::Unit>&);
udu::Result<udu::Unit> intern(ut_system*, udu::detail::Expression);
/// magnitude * product @ offset
udu::Result<udu::Unit> build(ut_system*, const udu::detail::PowerList& product,
                             const udu::detail::Magnitude&,
                             udu::detail::Fraction offset = {});

/// Calls `f` with the status of success. Exceptions do not leave the library.
template <class T, class F>
T guard(T failure, F f) {
    try {
        set(UT_SUCCESS);
        return f();
    } catch (const std::exception& e) {
        fail(UT_OS, e.what());
        return failure;
    }
}

/// `x` as it is usually written: the shortest text that gives it back.
udu::detail::Decimal decimal(double x);

// ---- Structure ----

/// A unit as udunits2 sees it.
struct Shape {
    enum class Type {
        plain,  ///< scale * product @ offset
        level,  ///< scale * log(re reference * product) @ offset
        time    ///< scale * second since origin
    } type = Type::plain;
    udu::detail::PowerList product;
    double scale = 1, offset = 0;
    double base = 0;                   ///< of the logarithm
    udu::detail::Magnitude reference;  ///< of the logarithm
    double origin = 0;                 ///< as ut_encode_time()
};

Shape shape_of(const udu::detail::Canon&);

/// The unit of a text, which can have the identifiers defined by the program
/// and, as in udunits2, several prefixes together.
udu::Result<udu::Unit> read(const ut_system&, const std::string& text);

/// The preferred name or symbol of a unit in an encoding, if it has one.
std::optional<std::string> identifier(const ut_system&,
                                      const udu::detail::Canon*, bool name,
                                      unsigned encoding);

// ---- Encodings ----

std::optional<std::string> to_latin1(const std::string& utf8);
std::string from_latin1(const std::string&);

// ---- Times ----

/// From 1970-01-01 to 2001-01-01, in seconds.
constexpr double epoch = 978307200;

/// A text in the form that udu++ reads.
struct Modern {
    std::string text;
    /// Seconds to add to the date. Years before 1 are not in the text.
    std::int64_t shift = 0;
};

/// Translates the forms that only udunits2 accepts, such as "days since
/// 19700101", "second after 1970-1-1 0" and "kg-m".
Modern modern(const ut_system&, const std::string& text);

cv_converter* wrap(udu::Converter);

}  // namespace compat
