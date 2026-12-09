#include "shared/db/SqliteErrors.h"

#include <string>
#include <string_view>

namespace tripsplit::shared {

namespace {

bool messageContains(const drogon::orm::DrogonDbException& error, std::string_view text) {
    return std::string_view(error.base().what()).find(text) != std::string_view::npos;
}

} // namespace

bool isUniqueViolation(const drogon::orm::DrogonDbException& error, std::string_view columns) {
    return messageContains(error, "UNIQUE constraint failed: " + std::string(columns));
}

bool isForeignKeyViolation(const drogon::orm::DrogonDbException& error) {
    return messageContains(error, "FOREIGN KEY constraint failed");
}

} // namespace tripsplit::shared
