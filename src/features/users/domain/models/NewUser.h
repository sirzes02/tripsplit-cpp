#pragma once

#include <string>

namespace tripsplit::users {

// The data a client provides to create or replace a user; the repository assigns id and timestamps.
struct NewUser {
    std::string name;
    std::string email;
};

} // namespace tripsplit::users
