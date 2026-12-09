# Participants API: full flow. Participants live under their trip: /api/v1/trips/{tripId}/participants.
# This file creates its own trip and deletes it at the end, which also deletes its participants.

POST {{host}}/api/v1/trips
Content-Type: application/json
{ "name": "Participants trip", "destination": "Cartagena", "startDate": "2027-01-10", "endDate": "2027-01-15" }
HTTP 201
[Captures]
trip_id: jsonpath "$.id"

# --- Create a participant -------------------------------------------------
# Returns 201; the server assigns id, createdAt, updatedAt and version.
# name is trimmed (1 to 64 characters). email is optional: trimmed, stored in lowercase and unique within the trip
# (409 otherwise). A missing, null or blank email is stored as null.
POST {{host}}/api/v1/trips/{{trip_id}}/participants
Content-Type: application/json
{
    "name": "  Ana  ",
    "email": "  ANA@Example.com "
}
HTTP 201
[Captures]
participant_id: jsonpath "$.id"
created_at: jsonpath "$.createdAt"
[Asserts]
jsonpath "$.id" isString
jsonpath "$.tripId" == "{{trip_id}}"
jsonpath "$.name" == "Ana"
jsonpath "$.email" == "ana@example.com"
jsonpath "$.createdAt" isIsoDate
jsonpath "$.updatedAt" == "{{created_at}}"
jsonpath "$.version" == 1
header "ETag" == "\"1\""

# Without email
POST {{host}}/api/v1/trips/{{trip_id}}/participants
Content-Type: application/json
{ "name": "Luis" }
HTTP 201
[Captures]
luis_id: jsonpath "$.id"
[Asserts]
jsonpath "$.email" == null

# --- List the participants of the trip ------------------------------------
# Paginated, newest first: { "participants": [...], "nextCursor": ... }.
GET {{host}}/api/v1/trips/{{trip_id}}/participants
HTTP 200
[Asserts]
jsonpath "$.participants" count == 2
jsonpath "$.participants[0].id" == "{{luis_id}}"
jsonpath "$.participants[1].id" == "{{participant_id}}"
jsonpath "$.nextCursor" == null

# --- Get a participant by id ----------------------------------------------
GET {{host}}/api/v1/trips/{{trip_id}}/participants/{{participant_id}}
HTTP 200
[Asserts]
jsonpath "$.id" == "{{participant_id}}"
jsonpath "$.email" == "ana@example.com"
header "ETag" == "\"1\""

# --- Update a participant -------------------------------------------------
# PUT replaces the participant: name is required, and leaving email out removes it. If-Match works as in trips.
PUT {{host}}/api/v1/trips/{{trip_id}}/participants/{{participant_id}}
Content-Type: application/json
If-Match: "1"
{
    "name": "Ana Gómez"
}
HTTP 200
[Asserts]
jsonpath "$.name" == "Ana Gómez"
jsonpath "$.email" == null
jsonpath "$.version" == 2
header "ETag" == "\"2\""

# --- Delete a participant -------------------------------------------------
DELETE {{host}}/api/v1/trips/{{trip_id}}/participants/{{participant_id}}
If-Match: "2"
HTTP 204

GET {{host}}/api/v1/trips/{{trip_id}}/participants/{{participant_id}}
HTTP 404

# --- Deleting the trip deletes its participants ---------------------------
DELETE {{host}}/api/v1/trips/{{trip_id}}
HTTP 204

GET {{host}}/api/v1/trips/{{trip_id}}/participants/{{luis_id}}
HTTP 404
