// Systems of units.
#include "compat.hpp"

#include <cstdlib>
#include <fstream>

namespace {

constexpr const char* variable = "UDUNITS2_XML_PATH";

/// Where the database is installed. That of the library is the same.
constexpr const char* installed = UDUPP_DATABASE;

ut_unit* new_base(const char* function, ut_system* s, bool dimensionless) {
    return compat::guard<ut_unit*>(nullptr, [&]() -> ut_unit* {
        if (!s) {
            compat::fail(UT_BAD_ARG,
                         std::string(function) + "(): NULL argument");
            return nullptr;
        }
        udu::detail::Expression e;
        {
            std::lock_guard editing(s->impl->editing);
            // Only seen in messages: formats need a name of the user
            const std::string text =
                "unit " + std::to_string(++s->impl->new_dimensions);
            const std::size_t base = s->impl->intern_base(
                "dimension of " + text, text, dimensionless);
            e.factors.push_back({s->impl->base(base).symbol, 1});
        }
        s->modified = true;
        return compat::wrap(function, s, compat::intern(s, std::move(e)));
    });
}

}  // namespace

const char* ut_get_path_xml(const char* path, ut_status* status) {
    ut_status s = UT_OPEN_ARG;
    if (!path) {
        path = std::getenv(variable);
        s = UT_OPEN_ENV;
    }
    if (!path) {
        path = installed;
        s = UT_OPEN_DEFAULT;
    }
    if (status)
        *status = s;
    return path;
}

ut_system* ut_read_xml(const char* path) {
    return compat::guard<ut_system*>(nullptr, [&]() -> ut_system* {
        ut_status cannot_open;
        path = ut_get_path_xml(path, &cannot_open);
        if (std::string(path) == installed)
            return new ut_system(udu::System());
        if (!std::ifstream(path)) {
            compat::fail(cannot_open,
                         "Couldn't open file \"" + std::string(path) + "\"");
            return nullptr;
        }
        udu::System system = udu::System::empty();
        if (auto r = system.try_load_file(path); !r) {
            compat::fail(UT_PARSE, r.error().message);
            return nullptr;
        }
        return new ut_system(std::move(system));
    });
}

ut_system* ut_new_system() {
    return compat::guard<ut_system*>(
        nullptr, [] { return new ut_system(udu::System::empty()); });
}

void ut_free_system(ut_system* s) {
    compat::set(UT_SUCCESS);
    delete s;
}

ut_unit* ut_new_base_unit(ut_system* s) {
    return new_base("ut_new_base_unit", s, false);
}

ut_unit* ut_new_dimensionless_unit(ut_system* s) {
    return new_base("ut_new_dimensionless_unit", s, true);
}

ut_status ut_set_second(const ut_unit* second) {
    return compat::guard(UT_OS, [&] {
        if (!second) {
            compat::fail(UT_BAD_ARG, "ut_set_second(): NULL argument");
            return UT_BAD_ARG;
        }
        ut_system& s = *compat::get(second).system;
        const udu::detail::Canon& c = *compat::node(second).canon;
        const compat::Shape shape = compat::shape_of(c);
        const bool is_base = shape.type == compat::Shape::Type::plain &&
                             shape.scale == 1 && shape.offset == 0 &&
                             c.dimension.size() == 1 &&
                             c.dimension.begin()->exp == udu::Rational(1);
        if (s.has_second) {
            if (is_base && s.impl->is_time(c))
                return UT_SUCCESS;
            compat::fail(UT_EXISTS, "ut_set_second(): There is another second");
            return UT_EXISTS;
        }
        if (!is_base) {
            compat::fail(UT_MEANINGLESS,
                         "ut_set_second(): The second must be a base unit");
            return UT_MEANINGLESS;
        }
        s.impl->set_dimension(c.dimension.begin()->base, "time");
        s.has_second = true;
        return UT_SUCCESS;
    });
}
