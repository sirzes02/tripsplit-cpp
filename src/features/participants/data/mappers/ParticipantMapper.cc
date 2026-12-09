#include "features/participants/data/mappers/ParticipantMapper.h"

#include <optional>
#include <string>

#include "Participants.h"
#include "features/participants/domain/models/Participant.h"
#include "shared/db/StoredValues.h"
#include "shared/time/DateFormat.h"

namespace tripsplit::participants {

namespace {

constexpr auto kTable = "participants";

} // namespace

Participant ParticipantMapper::toDomain(const drogon_model::sqlite3::Participants& model) {
    // getEmail() is null for a NULL column; getValueOfEmail() would turn it into ""
    const auto& email = model.getEmail();

    return Participant{.id = model.getValueOfId(),
                       .tripId = model.getValueOfTripId(),
                       .name = model.getValueOfName(),
                       .email = email ? std::optional<std::string>(*email) : std::nullopt,
                       .createdAt = shared::parseStoredTimestamp(model.getValueOfCreatedAt(), kTable),
                       .updatedAt = shared::parseStoredTimestamp(model.getValueOfUpdatedAt(), kTable),
                       .version = model.getValueOfVersion()};
}

drogon_model::sqlite3::Participants ParticipantMapper::toModel(const Participant& participant) {
    drogon_model::sqlite3::Participants model;
    model.setId(participant.id);
    model.setTripId(participant.tripId);
    model.setName(participant.name);

    if (participant.email) {
        model.setEmail(*participant.email);
    } else {
        model.setEmailToNull();
    }

    model.setCreatedAt(shared::formatTimestamp(participant.createdAt));
    model.setUpdatedAt(shared::formatTimestamp(participant.updatedAt));
    model.setVersion(participant.version);

    return model;
}

} // namespace tripsplit::participants
