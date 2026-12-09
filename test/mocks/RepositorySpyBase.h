#pragma once

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "shared/errors/NotFoundError.h"
#include "shared/errors/VersionConflictError.h"
#include "shared/pagination/Cursor.h"
#include "shared/pagination/Page.h"

namespace tripsplit::testsupport {

// What every *RepositorySpy of a CRUD resource shares: stubbed rows, error injection, call records, and the same
// contracts as the Sqlite*Repository classes (an unknown trip is NotFoundError, a stale expectedVersion is
// VersionConflictError, a row of another trip is not found).
//
// A feature spy derives from its repository interface and from this class, implements each method of the interface
// with the matching record* call, and says only how to build a new entity (makeEntity) and how to apply changes to a
// stored one (applyChanges). Unique values and other feature rules go in checkWrite.
//
// It serves resources nested under a trip (pass the tripId of the URL) and top-level ones such as trips (pass
// std::nullopt: no trip is checked, and rows are matched by id alone).
template <typename Entity, typename NewEntity> class RepositorySpyBase {
public:
    explicit RepositorySpyBase(std::string newEntityId) : stubbedId(std::move(newEntityId)) {}
    virtual ~RepositorySpyBase() = default;

    // Stubbed Data
    std::string stubbedId;                          // the id create gives the new entity
    std::chrono::sys_seconds stubbedCreatedAt;      // createdAt and updatedAt of the new entity
    std::set<std::string> stubbedTripIds{"trip-1"}; // the trips that exist (nested resources only)
    std::vector<Entity> stubbedItems;               // the stored rows findById, update and remove work on
    shared::Page<Entity> stubbedPage;               // what findPage returns

    // Error Injection: thrown by every method once its call is recorded
    std::optional<std::runtime_error> errorToThrow;

    // Call Counts
    int createCallCount = 0;
    std::optional<std::string> lastCreateTripId;
    std::optional<NewEntity> lastCreated;
    int tripExistsCallCount = 0;
    int findPageCallCount = 0;
    std::optional<std::string> lastPageTripId;
    std::optional<std::size_t> lastPageLimit;
    std::optional<shared::Cursor> lastPageAfter;
    int findByIdCallCount = 0;
    std::optional<std::string> lastFoundId;
    int updateCallCount = 0;
    std::optional<std::string> lastUpdatedId;
    std::optional<NewEntity> lastUpdateChanges;
    std::optional<std::int64_t> lastUpdateExpectedVersion;
    int removeCallCount = 0;
    std::optional<std::string> lastRemovedId;
    std::optional<std::int64_t> lastRemoveExpectedVersion;

protected:
    // The trip in the URL, or std::nullopt for a resource that does not belong to a trip
    using TripId = std::optional<std::string>;

    // The entity create returns: stubbedId, stubbedCreatedAt as createdAt and updatedAt, version 1
    [[nodiscard]] virtual Entity makeEntity(const TripId& tripId, NewEntity newEntity) const = 0;
    // Replaces the fields of a stored entity, as the real update does; the version is bumped by recordUpdate
    virtual void applyChanges(Entity& entity, NewEntity changes) const = 0;
    // Rules of the feature checked before a create or update is written, such as a unique email. exceptId is the
    // entity being updated, std::nullopt on create.
    virtual void checkWrite(const TripId& /*tripId*/, const NewEntity& /*entity*/,
                            const std::optional<std::string>& /*exceptId*/) const {}

    Entity recordCreate(const TripId& tripId, NewEntity newEntity) {
        ++createCallCount;
        lastCreateTripId = tripId;
        lastCreated = newEntity;

        throwIfInjected();
        throwIfUnknownTrip(tripId);
        checkWrite(tripId, newEntity, std::nullopt);

        return makeEntity(tripId, std::move(newEntity));
    }

    bool recordTripExists(const std::string& tripId) {
        ++tripExistsCallCount;
        throwIfInjected();

        return stubbedTripIds.contains(tripId);
    }

    shared::Page<Entity> recordFindPage(TripId tripId, std::size_t limit, std::optional<shared::Cursor> after) {
        ++findPageCallCount;
        lastPageTripId = std::move(tripId);
        lastPageLimit = limit;
        lastPageAfter = std::move(after);
        throwIfInjected();

        return stubbedPage;
    }

    std::optional<Entity> recordFindById(const TripId& tripId, const std::string& id) {
        ++findByIdCallCount;
        lastFoundId = id;
        throwIfInjected();

        const auto match = find(tripId, id);

        if (match == stubbedItems.end()) {
            return std::nullopt;
        }

        return *match;
    }

    std::optional<Entity> recordUpdate(const TripId& tripId, const std::string& id, NewEntity changes,
                                       std::optional<std::int64_t> expectedVersion) {
        ++updateCallCount;
        lastUpdatedId = id;
        lastUpdateChanges = changes;
        lastUpdateExpectedVersion = expectedVersion;
        throwIfInjected();

        const auto match = find(tripId, id);

        if (match == stubbedItems.end()) {
            return std::nullopt;
        }

        throwIfVersionDiffers(*match, expectedVersion);
        checkWrite(tripId, changes, id);
        applyChanges(*match, std::move(changes));
        ++match->version;

        return *match;
    }

    bool recordRemove(const TripId& tripId, const std::string& id, std::optional<std::int64_t> expectedVersion) {
        ++removeCallCount;
        lastRemovedId = id;
        lastRemoveExpectedVersion = expectedVersion;
        throwIfInjected();

        const auto match = find(tripId, id);

        if (match == stubbedItems.end()) {
            return false;
        }

        throwIfVersionDiffers(*match, expectedVersion);
        stubbedItems.erase(match);

        return true;
    }

private:
    void throwIfInjected() const {
        if (errorToThrow) {
            throw std::runtime_error(errorToThrow->what());
        }
    }

    void throwIfUnknownTrip(const TripId& tripId) const {
        if (tripId && !stubbedTripIds.contains(*tripId)) {
            throw shared::NotFoundError("trip not found");
        }
    }

    static void throwIfVersionDiffers(const Entity& entity, std::optional<std::int64_t> expectedVersion) {
        if (expectedVersion && entity.version != *expectedVersion) {
            throw shared::VersionConflictError("version conflict");
        }
    }

    // A stored row with this id; for a nested resource, only within the trip
    std::vector<Entity>::iterator find(const TripId& tripId, const std::string& id) {
        return std::ranges::find_if(stubbedItems, [&](const Entity& entity) {
            if constexpr (requires { entity.tripId; }) {
                if (tripId && entity.tripId != *tripId) {
                    return false;
                }
            }

            return entity.id == id;
        });
    }
};

} // namespace tripsplit::testsupport
