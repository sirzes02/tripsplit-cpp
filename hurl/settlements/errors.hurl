# Settlements API: errors. Shape: { "error": { "code": "...", "message": "..." } }
#   400 validation_error · 404 not_found · 412 version_conflict

POST {{host}}/api/v1/trips
Content-Type: application/json
{ "name": "Settlement errors trip", "destination": "Cartagena", "startDate": "2027-01-10", "endDate": "2027-01-15" }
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

# A second trip, to show that its participants cannot be used here
POST {{host}}/api/v1/trips
Content-Type: application/json
{ "name": "Another trip", "destination": "Medellín", "startDate": "2027-02-10", "endDate": "2027-02-15" }
HTTP 201
[Captures]
other_trip_id: jsonpath "$.id"

POST {{host}}/api/v1/trips/{{other_trip_id}}/participants
Content-Type: application/json
{ "name": "Stranger" }
HTTP 201
[Captures]
stranger_id: jsonpath "$.id"

# --- 400: a required field is missing -------------------------------------
POST {{host}}/api/v1/trips/{{trip_id}}/settlements
Content-Type: application/json
{ "toParticipantId": "{{ana_id}}", "amountCents": 1000, "currencyCode": "COP", "paidAt": "2027-01-11T20:00:00Z" }
HTTP 400
[Asserts]
jsonpath "$.error.code" == "validation_error"
jsonpath "$.error.message" == "fromParticipantId must be a string"

# --- 400: a blank participant id ------------------------------------------
POST {{host}}/api/v1/trips/{{trip_id}}/settlements
Content-Type: application/json
{
    "fromParticipantId": "  ", "toParticipantId": "{{ana_id}}", "amountCents": 1000, "currencyCode": "COP",
    "paidAt": "2027-01-11T20:00:00Z"
}
HTTP 400
[Asserts]
jsonpath "$.error.message" == "fromParticipantId is required"

# --- 400: the same participant on both sides ------------------------------
POST {{host}}/api/v1/trips/{{trip_id}}/settlements
Content-Type: application/json
{
    "fromParticipantId": "{{ana_id}}", "toParticipantId": "{{ana_id}}", "amountCents": 1000, "currencyCode": "COP",
    "paidAt": "2027-01-11T20:00:00Z"
}
HTTP 400
[Asserts]
jsonpath "$.error.message" == "fromParticipantId and toParticipantId must be different participants"

# --- 400: amountCents is not an integer (money is never a decimal) --------
POST {{host}}/api/v1/trips/{{trip_id}}/settlements
Content-Type: application/json
{
    "fromParticipantId": "{{luis_id}}", "toParticipantId": "{{ana_id}}", "amountCents": 10.5, "currencyCode": "COP",
    "paidAt": "2027-01-11T20:00:00Z"
}
HTTP 400
[Asserts]
jsonpath "$.error.message" == "amountCents must be an integer"

# --- 400: amountCents out of range ----------------------------------------
POST {{host}}/api/v1/trips/{{trip_id}}/settlements
Content-Type: application/json
{
    "fromParticipantId": "{{luis_id}}", "toParticipantId": "{{ana_id}}", "amountCents": 0, "currencyCode": "COP",
    "paidAt": "2027-01-11T20:00:00Z"
}
HTTP 400
[Asserts]
jsonpath "$.error.message" == "amountCents must be between 1 and 1000000000000"

# --- 400: invalid currency code -------------------------------------------
POST {{host}}/api/v1/trips/{{trip_id}}/settlements
Content-Type: application/json
{
    "fromParticipantId": "{{luis_id}}", "toParticipantId": "{{ana_id}}", "amountCents": 1000, "currencyCode": "PESOS",
    "paidAt": "2027-01-11T20:00:00Z"
}
HTTP 400
[Asserts]
jsonpath "$.error.message" == "currencyCode must be a 3-letter ISO 4217 code, such as COP or USD"

# --- 400: paidAt is not a timestamp ---------------------------------------
POST {{host}}/api/v1/trips/{{trip_id}}/settlements
Content-Type: application/json
{
    "fromParticipantId": "{{luis_id}}", "toParticipantId": "{{ana_id}}", "amountCents": 1000, "currencyCode": "COP",
    "paidAt": "2027-01-11"
}
HTTP 400
[Asserts]
jsonpath "$.error.message" == "paidAt must be a timestamp (YYYY-MM-DDTHH:MM:SSZ)"

# --- 400: note too long ---------------------------------------------------
POST {{host}}/api/v1/trips/{{trip_id}}/settlements
Content-Type: application/json
{
    "fromParticipantId": "{{luis_id}}", "toParticipantId": "{{ana_id}}", "amountCents": 1000, "currencyCode": "COP",
    "paidAt": "2027-01-11T20:00:00Z",
    "note": "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"
}
HTTP 400
[Asserts]
jsonpath "$.error.message" == "note must be at most 200 characters"

# --- 400: a participant of another trip -----------------------------------
POST {{host}}/api/v1/trips/{{trip_id}}/settlements
Content-Type: application/json
{
    "fromParticipantId": "{{stranger_id}}", "toParticipantId": "{{ana_id}}", "amountCents": 1000,
    "currencyCode": "COP", "paidAt": "2027-01-11T20:00:00Z"
}
HTTP 400
[Asserts]
jsonpath "$.error.message" == "fromParticipantId and toParticipantId must be participants of the trip"

# --- 404: unknown trip ----------------------------------------------------
POST {{host}}/api/v1/trips/does-not-exist/settlements
Content-Type: application/json
{
    "fromParticipantId": "{{luis_id}}", "toParticipantId": "{{ana_id}}", "amountCents": 1000, "currencyCode": "COP",
    "paidAt": "2027-01-11T20:00:00Z"
}
HTTP 404
[Asserts]
jsonpath "$.error.code" == "not_found"
jsonpath "$.error.message" == "trip not found"

GET {{host}}/api/v1/trips/does-not-exist/settlements
HTTP 404
[Asserts]
jsonpath "$.error.message" == "trip not found"

# --- 404: unknown settlement, or a settlement of another trip -------------
GET {{host}}/api/v1/trips/{{trip_id}}/settlements/does-not-exist
HTTP 404
[Asserts]
jsonpath "$.error.code" == "not_found"
jsonpath "$.error.message" == "settlement not found"

POST {{host}}/api/v1/trips/{{trip_id}}/settlements
Content-Type: application/json
{
    "fromParticipantId": "{{luis_id}}", "toParticipantId": "{{ana_id}}", "amountCents": 1000, "currencyCode": "COP",
    "paidAt": "2027-01-11T20:00:00Z"
}
HTTP 201
[Captures]
settlement_id: jsonpath "$.id"

GET {{host}}/api/v1/trips/{{other_trip_id}}/settlements/{{settlement_id}}
HTTP 404
[Asserts]
jsonpath "$.error.message" == "settlement not found"

# --- 412: stale If-Match --------------------------------------------------
PUT {{host}}/api/v1/trips/{{trip_id}}/settlements/{{settlement_id}}
Content-Type: application/json
If-Match: "7"
{
    "fromParticipantId": "{{luis_id}}", "toParticipantId": "{{ana_id}}", "amountCents": 2000, "currencyCode": "COP",
    "paidAt": "2027-01-11T20:00:00Z"
}
HTTP 412
[Asserts]
jsonpath "$.error.code" == "version_conflict"
jsonpath "$.error.message" == "settlement was changed by someone else: get it again and retry"

DELETE {{host}}/api/v1/trips/{{trip_id}}/settlements/{{settlement_id}}
If-Match: "7"
HTTP 412

# Clean up: deleting the trips deletes their participants and settlements
DELETE {{host}}/api/v1/trips/{{trip_id}}
HTTP 204

DELETE {{host}}/api/v1/trips/{{other_trip_id}}
HTTP 204
