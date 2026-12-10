#include "api/openapi/Fields.h"

#include "shared/validation/Money.h"

namespace tripsplit::api::openapi::fields {

Schema id(const std::string& description) {
    return Schema::string(description).format("uuid");
}

Schema text(const std::string& description, std::size_t maxLength) {
    return Schema::string(description +
                          ". Spaces at both ends are removed; then it must not be blank and have at most " +
                          std::to_string(maxLength) + " characters")
        .minLength(1)
        .maxLength(static_cast<std::int64_t>(maxLength));
}

Schema date(const std::string& description) {
    return Schema::string(description).format("date").example("2027-01-12");
}

Schema timestamp(const std::string& description) {
    return Schema::string(description + ", in UTC").format("date-time").example("2027-01-12T18:00:00Z");
}

Schema version() {
    return Schema::integer("Goes up by one on every change; send it back in If-Match").minimum(1);
}

Schema amountCents(const std::string& description) {
    return Schema::integer(description + ", in cents of currencyCode (12.50 is 1250)")
        .minimum(1)
        .maximum(shared::kMaxAmountCents);
}

Schema currencyCode() {
    return Schema::string("ISO 4217 currency code").pattern("^[A-Z]{3}$").example("COP");
}

} // namespace tripsplit::api::openapi::fields
