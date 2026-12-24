// Status and messages.
#include "compat.hpp"

#include <atomic>
#include <cstdio>

namespace {

thread_local ut_status status = UT_SUCCESS;
std::atomic<ut_error_message_handler> handler{ut_write_to_stderr};

ut_status status_of(udu::Errc code) {
    switch (code) {
        case udu::Errc::syntax:
        case udu::Errc::invalid_utf8:
        case udu::Errc::invalid_date:
            return UT_SYNTAX;
        case udu::Errc::unknown_identifier:
            return UT_UNKNOWN;
        case udu::Errc::different_systems:
            return UT_NOT_SAME_SYSTEM;
        case udu::Errc::null_unit:
        case udu::Errc::wrong_base:
        case udu::Errc::size_mismatch:
            return UT_BAD_ARG;
        case udu::Errc::already_defined:
            return UT_EXISTS;
        case udu::Errc::not_installed:
            return UT_NO_UNIT;
        case udu::Errc::circular_definition:
        case udu::Errc::invalid_database:
            return UT_PARSE;
        case udu::Errc::not_convertible:
        case udu::Errc::reciprocal_only:
        case udu::Errc::offset_in_operation:
        case udu::Errc::level_in_operation:
        case udu::Errc::overflow:
            break;
    }
    return UT_MEANINGLESS;
}

}  // namespace

void compat::set(ut_status s) {
    status = s;
}

void compat::fail(ut_status s, const std::string& message) {
    status = s;
    ut_handle_error_message("%s", message.c_str());
}

void compat::fail(const char* function, const udu::Error& e) {
    fail(status_of(e.code), std::string(function) + "(): " + e.message);
}

ut_status ut_get_status() {
    return status;
}

void ut_set_status(ut_status s) {
    status = s;
}

int ut_handle_error_message(const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    const int n = handler.load()(fmt, args);
    va_end(args);
    return n;
}

ut_error_message_handler ut_set_error_message_handler(
    ut_error_message_handler h) {
    return handler.exchange(h ? h : ut_ignore);
}

int ut_write_to_stderr(const char* fmt, va_list args) {
    const int n = std::vfprintf(stderr, fmt, args);
    if (n < 0 || std::fputc('\n', stderr) == EOF)
        return -1;
    return n + 1;
}

int ut_ignore(const char*, va_list) {
    return 0;
}
