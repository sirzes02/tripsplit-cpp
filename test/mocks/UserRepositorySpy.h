#pragma once

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "features/users/domain/models/NewUser.h"
#include "features/users/domain/models/User.h"
#include "features/users/domain/repositories/UserRepository.h"
#include "shared/errors/ConflictError.h"
#include "shared/errors/VersionConflictError.h"
#include "shared/pagination/Cursor.h"
#include "shared/pagination/Page.h"

namespace tripsplit::users {

class UserRepositorySpy final : public UserRepository {
public:
    // Stubbed Data
    std::string stubbedId = "user-1";
    std::chrono::sys_seconds stubbedCreatedAt{};
    std::vector<User> stubbedUsers;
    shared::Page<User> stubbedPage;

    // Error Injection
    std::optional<std::runtime_error> errorToThrow;

    // Call Counts
    int createCallCount = 0;
    std::optional<NewUser> lastCreatedUser;
    int findPageCallCount = 0;
    std::optional<std::size_t> lastPageLimit;
    std::optional<shared::Cursor> lastPageAfter;
    int findByIdCallCount = 0;
    std::optional<std::string> lastFoundUserId;
    int updateCallCount = 0;
    std::optional<std::string> lastUpdatedUserId;
    std::optional<NewUser> lastUpdateChanges;
    std::optional<std::int64_t> lastUpdateExpectedVersion;
    int removeCallCount = 0;
    std::optional<std::string> lastRemovedUserId;
    std::optional<std::int64_t> lastRemoveExpectedVersion;

    // UserRepository
    drogon::Task<User> create(NewUser newUser) override {
        ++createCallCount;
        lastCreatedUser = newUser;

        if (errorToThrow) {
            throw *errorToThrow;
        }

        throwIfEmailTaken(newUser.email, std::nullopt);

        co_return User{
            .id = stubbedId,
            .name = newUser.name,
            .email = newUser.email,
            .createdAt = stubbedCreatedAt,
            .updatedAt = stubbedCreatedAt,
            .version = 1,
        };
    }

    drogon::Task<shared::Page<User>> findPage(std::size_t limit, std::optional<shared::Cursor> after) override {
        ++findPageCallCount;
        lastPageLimit = limit;
        lastPageAfter = std::move(after);

        if (errorToThrow) {
            throw *errorToThrow;
        }

        co_return stubbedPage;
    }

    drogon::Task<std::optional<User>> findById(std::string userId) override {
        ++findByIdCallCount;
        lastFoundUserId = userId;

        if (errorToThrow) {
            throw *errorToThrow;
        }

        const auto match = std::ranges::find(stubbedUsers, userId, &User::id);

        if (match == stubbedUsers.end()) {
            co_return std::nullopt;
        }

        co_return *match;
    }

    drogon::Task<std::optional<User>> update(std::string userId, NewUser changes,
                                             std::optional<std::int64_t> expectedVersion) override {
        ++updateCallCount;
        lastUpdatedUserId = userId;
        lastUpdateChanges = changes;
        lastUpdateExpectedVersion = expectedVersion;

        if (errorToThrow) {
            throw *errorToThrow;
        }

        const auto match = std::ranges::find(stubbedUsers, userId, &User::id);

        if (match == stubbedUsers.end()) {
            co_return std::nullopt;
        }

        throwIfVersionDiffers(*match, expectedVersion);
        throwIfEmailTaken(changes.email, userId);

        match->name = std::move(changes.name);
        match->email = std::move(changes.email);
        ++match->version;

        co_return *match;
    }

    drogon::Task<bool> remove(std::string userId, std::optional<std::int64_t> expectedVersion) override {
        ++removeCallCount;
        lastRemovedUserId = userId;
        lastRemoveExpectedVersion = expectedVersion;

        if (errorToThrow) {
            throw *errorToThrow;
        }

        const auto match = std::ranges::find(stubbedUsers, userId, &User::id);

        if (match != stubbedUsers.end()) {
            throwIfVersionDiffers(*match, expectedVersion);
        }

        co_return std::erase_if(stubbedUsers, [&userId](const User& user) { return user.id == userId; }) > 0;
    }

private:
    // Same contracts as the real repository: a stale expectedVersion and a taken email are errors
    static void throwIfVersionDiffers(const User& user, std::optional<std::int64_t> expectedVersion) {
        if (expectedVersion && user.version != *expectedVersion) {
            throw shared::VersionConflictError("version conflict");
        }
    }

    void throwIfEmailTaken(const std::string& email, const std::optional<std::string>& exceptUserId) const {
        const bool taken = std::ranges::any_of(stubbedUsers, [&](const User& user) {
            return user.email == email && (!exceptUserId || user.id != *exceptUserId);
        });

        if (taken) {
            throw shared::ConflictError("email taken");
        }
    }
};

} // namespace tripsplit::users
