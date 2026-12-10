#pragma once

#include <string>

#include "api/openapi/Schema.h"

// Schemas of the fields every DTO shares, so the same kind of value is described the same way everywhere
namespace tripsplit::api::openapi::fields {

// An id the server generated (UUIDv7, docs/adr/0011)
[[nodiscard]] Schema id(const std::string& description);
// Text the validators trim and check: not blank and at most maxLength characters
[[nodiscard]] Schema text(const std::string& description, std::size_t maxLength);
// YYYY-MM-DD
[[nodiscard]] Schema date(const std::string& description);
// YYYY-MM-DDTHH:MM:SSZ, in UTC
[[nodiscard]] Schema timestamp(const std::string& description);
// The version optimistic concurrency checks (docs/adr/0008); the ETag header carries it too
[[nodiscard]] Schema version();
// Money in cents of currencyCode (docs/adr/0012), from 1 to shared::kMaxAmountCents
[[nodiscard]] Schema amountCents(const std::string& description);
// ISO 4217, three capital letters
[[nodiscard]] Schema currencyCode();

} // namespace tripsplit::api::openapi::fields
