#pragma once

#include <string_view>

#include <drogon/orm/Exception.h>

namespace tripsplit::shared {

// SQLite reports which constraint a write broke only in the message text. These checks read it so repositories can
// turn the failure into a domain error; the text itself never reaches the client.

// A UNIQUE constraint on `columns`, written as SQLite names them: "participants.trip_id, participants.email".
[[nodiscard]] bool isUniqueViolation(const drogon::orm::DrogonDbException& error, std::string_view columns);

// A REFERENCES constraint (needs PRAGMA foreign_keys = ON, see SqlitePragmas.h). SQLite does not say which one: on
// insert or update a referenced row is missing, on delete another row still points at the deleted one.
[[nodiscard]] bool isForeignKeyViolation(const drogon::orm::DrogonDbException& error);

} // namespace tripsplit::shared
