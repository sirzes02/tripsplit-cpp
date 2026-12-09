# Settlements API: full flow. Settlements live under their trip: /api/v1/trips/{tripId}/settlements.
# This file creates its own trip with two participants and deletes it at the end, which also deletes its settlements.
#
# A settlement is a payment from one participant to another that settles (part of) a debt: "Luis paid Ana 50.00 COP".
# Money is an integer number of cents (amountCents), never a decimal.

POST {{host}}/api/v1/trips
Content-Type: application/json
{ "name": "Settlements trip", "destination": "Cartagena", "startDate": "2027-01-10", "endDate": "2027-01-15" }
HTTP 201
[Captures]
trip_id: jsonpath "$.id"

POST {{host}}/api/v1/trips/{{trip_id}}/participants
Content-Type: application/json
{ "name": "Ana" }
HTTP 201
[Captures]
ana_id: jsonpath "$.id"

POST {{host}}/api/v1/trips/{{trip_id}}/participants
Content-Type: application/json
{ "name": "Luis" }
HTTP 201
[Captures]
luis_id: jsonpath "$.id"

# --- Create a settlement --------------------------------------------------
# Returns 201; the server assigns id, createdAt, updatedAt and version. currencyCode is stored in uppercase, paidAt is
# when it was paid and note is optional (trimmed, at most 200 characters; a blank note is stored as null).
# Both participants must be participants of the trip, and different.
POST {{host}}/api/v1/trips/{{trip_id}}/settlements
Content-Type: application/json
{
    "fromParticipantId": "{{luis_id}}",
    "toParticipantId": "{{ana_id}}",
    "amountCents": 5000,
    "currencyCode": "cop",
    "paidAt": "2027-01-12T18:00:00Z",
    "note": "  Dinner  "
}
HTTP 201
[Captures]
settlement_id: jsonpath "$.id"
created_at: jsonpath "$.createdAt"
[Asserts]
jsonpath "$.id" isString
jsonpath "$.tripId" == "{{trip_id}}"
jsonpath "$.fromParticipantId" == "{{luis_id}}"
jsonpath "$.toParticipantId" == "{{ana_id}}"
jsonpath "$.amountCents" == 5000
jsonpath "$.currencyCode" == "COP"
jsonpath "$.paidAt" == "2027-01-12T18:00:00Z"
jsonpath "$.note" == "Dinner"
jsonpath "$.createdAt" isIsoDate
jsonpath "$.updatedAt" == "{{created_at}}"
jsonpath "$.version" == 1
header "ETag" == "\"1\""

# --- List the settlements of the trip -------------------------------------
# Paginated, newest first: { "settlements": [...], "nextCursor": ... }
GET {{host}}/api/v1/trips/{{trip_id}}/settlements
HTTP 200
[Asserts]
jsonpath "$.settlements" count == 1
jsonpath "$.settlements[0].id" == "{{settlement_id}}"
jsonpath "$.nextCursor" == null

# --- Get a settlement by id -----------------------------------------------
GET {{host}}/api/v1/trips/{{trip_id}}/settlements/{{settlement_id}}
HTTP 200
[Asserts]
jsonpath "$.id" == "{{settlement_id}}"
jsonpath "$.note" == "Dinner"
header "ETag" == "\"1\""

# --- Update a settlement --------------------------------------------------
# PUT replaces the whole settlement: leaving note out removes it. If-Match works as in trips.
PUT {{host}}/api/v1/trips/{{trip_id}}/settlements/{{settlement_id}}
Content-Type: application/json
If-Match: "1"
{
    "fromParticipantId": "{{luis_id}}",
    "toParticipantId": "{{ana_id}}",
    "amountCents": 3000,
    "currencyCode": "USD",
    "paidAt": "2027-01-12T19:00:00Z"
}
HTTP 200
[Asserts]
jsonpath "$.amountCents" == 3000
jsonpath "$.currencyCode" == "USD"
jsonpath "$.paidAt" == "2027-01-12T19:00:00Z"
jsonpath "$.note" == null
jsonpath "$.createdAt" == "{{created_at}}"
jsonpath "$.version" == 2
header "ETag" == "\"2\""

# --- A participant named by a settlement cannot be removed ----------------
# Change or delete the settlement first.
DELETE {{host}}/api/v1/trips/{{trip_id}}/participants/{{ana_id}}
HTTP 409
[Asserts]
jsonpath "$.error.code" == "conflict"
jsonpath "$.error.message" == "participant is used by expenses or settlements of the trip: change or delete them first"

# --- Delete a settlement --------------------------------------------------
DELETE {{host}}/api/v1/trips/{{trip_id}}/settlements/{{settlement_id}}
If-Match: "2"
HTTP 204

GET {{host}}/api/v1/trips/{{trip_id}}/settlements/{{settlement_id}}
HTTP 404

# Without settlements, the participant can be removed
DELETE {{host}}/api/v1/trips/{{trip_id}}/participants/{{ana_id}}
HTTP 204

# --- Deleting the trip deletes its settlements ----------------------------
POST {{host}}/api/v1/trips/{{trip_id}}/participants
Content-Type: application/json
{ "name": "Marta" }
HTTP 201
[Captures]
marta_id: jsonpath "$.id"

POST {{host}}/api/v1/trips/{{trip_id}}/settlements
Content-Type: application/json
{
    "fromParticipantId": "{{luis_id}}", "toParticipantId": "{{marta_id}}", "amountCents": 2000, "currencyCode": "COP",
    "paidAt": "2027-01-13T10:00:00Z"
}
HTTP 201
[Captures]
last_settlement_id: jsonpath "$.id"
[Asserts]
jsonpath "$.note" == null

DELETE {{host}}/api/v1/trips/{{trip_id}}
HTTP 204

GET {{host}}/api/v1/trips/{{trip_id}}/settlements/{{last_settlement_id}}
HTTP 404
