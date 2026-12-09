# Expenses API: full flow. Expenses live under their trip: /api/v1/trips/{tripId}/expenses.
# This file creates its own trip with two participants and deletes it at the end, which also deletes its expenses.
#
# Money is an integer number of cents (amountCents), never a decimal. Each share says which part of the expense a
# participant owes in basis points (10000 = 100 %); the server computes amountOwedCents so the shares add up to
# amountCents exactly, giving the cents left over by rounding one each to the shares that lost the most.

POST {{host}}/api/v1/trips
Content-Type: application/json
{ "name": "Expenses trip", "destination": "Cartagena", "startDate": "2027-01-10", "endDate": "2027-01-15" }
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

# --- Create an expense ----------------------------------------------------
# Returns 201; the server assigns id, createdAt, updatedAt and version, and computes amountOwedCents.
# description is trimmed (1 to 100 characters), currencyCode is stored in uppercase and occurredAt is when it was paid.
# The payer and every participant of the shares must be participants of the trip.
POST {{host}}/api/v1/trips/{{trip_id}}/expenses
Content-Type: application/json
{
    "description": "  Dinner  ",
    "amountCents": 1001,
    "currencyCode": "cop",
    "paidByParticipantId": "{{ana_id}}",
    "occurredAt": "2027-01-11T20:00:00Z",
    "shares": [
        { "participantId": "{{ana_id}}", "shareBasisPoints": 5000 },
        { "participantId": "{{luis_id}}", "shareBasisPoints": 5000 }
    ]
}
HTTP 201
[Captures]
expense_id: jsonpath "$.id"
created_at: jsonpath "$.createdAt"
[Asserts]
jsonpath "$.id" isString
jsonpath "$.tripId" == "{{trip_id}}"
jsonpath "$.description" == "Dinner"
jsonpath "$.amountCents" == 1001
jsonpath "$.currencyCode" == "COP"
jsonpath "$.paidByParticipantId" == "{{ana_id}}"
jsonpath "$.occurredAt" == "2027-01-11T20:00:00Z"
jsonpath "$.shares" count == 2
jsonpath "$.shares[0].participantId" == "{{ana_id}}"
jsonpath "$.shares[0].shareBasisPoints" == 5000
jsonpath "$.shares[0].amountOwedCents" == 501
jsonpath "$.shares[1].participantId" == "{{luis_id}}"
jsonpath "$.shares[1].amountOwedCents" == 500
jsonpath "$.createdAt" isIsoDate
jsonpath "$.updatedAt" == "{{created_at}}"
jsonpath "$.version" == 1
header "ETag" == "\"1\""

# --- List the expenses of the trip ----------------------------------------
# Paginated, newest first: { "expenses": [...], "nextCursor": ... }. Each expense comes with its shares.
GET {{host}}/api/v1/trips/{{trip_id}}/expenses
HTTP 200
[Asserts]
jsonpath "$.expenses" count == 1
jsonpath "$.expenses[0].id" == "{{expense_id}}"
jsonpath "$.expenses[0].shares" count == 2
jsonpath "$.nextCursor" == null

# --- Get an expense by id -------------------------------------------------
GET {{host}}/api/v1/trips/{{trip_id}}/expenses/{{expense_id}}
HTTP 200
[Asserts]
jsonpath "$.id" == "{{expense_id}}"
jsonpath "$.shares[0].amountOwedCents" == 501
header "ETag" == "\"1\""

# --- Update an expense ----------------------------------------------------
# PUT replaces the expense and all its shares. If-Match works as in trips.
PUT {{host}}/api/v1/trips/{{trip_id}}/expenses/{{expense_id}}
Content-Type: application/json
If-Match: "1"
{
    "description": "Taxi",
    "amountCents": 100,
    "currencyCode": "USD",
    "paidByParticipantId": "{{luis_id}}",
    "occurredAt": "2027-01-12T08:30:00Z",
    "shares": [
        { "participantId": "{{ana_id}}", "shareBasisPoints": 3333 },
        { "participantId": "{{luis_id}}", "shareBasisPoints": 6667 }
    ]
}
HTTP 200
[Asserts]
jsonpath "$.description" == "Taxi"
jsonpath "$.amountCents" == 100
jsonpath "$.currencyCode" == "USD"
jsonpath "$.paidByParticipantId" == "{{luis_id}}"
jsonpath "$.shares" count == 2
jsonpath "$.shares[0].amountOwedCents" == 33
jsonpath "$.shares[1].amountOwedCents" == 67
jsonpath "$.version" == 2
header "ETag" == "\"2\""

# --- A participant named by an expense cannot be removed ------------------
# Change or delete the expense first.
DELETE {{host}}/api/v1/trips/{{trip_id}}/participants/{{luis_id}}
HTTP 409
[Asserts]
jsonpath "$.error.code" == "conflict"
jsonpath "$.error.message" == "participant is used by expenses or settlements of the trip: change or delete them first"

# --- Delete an expense ----------------------------------------------------
DELETE {{host}}/api/v1/trips/{{trip_id}}/expenses/{{expense_id}}
If-Match: "2"
HTTP 204

GET {{host}}/api/v1/trips/{{trip_id}}/expenses/{{expense_id}}
HTTP 404

# Without expenses, the participant can be removed
DELETE {{host}}/api/v1/trips/{{trip_id}}/participants/{{luis_id}}
HTTP 204

# --- Deleting the trip deletes its expenses -------------------------------
POST {{host}}/api/v1/trips/{{trip_id}}/expenses
Content-Type: application/json
{
    "description": "Museum",
    "amountCents": 5000,
    "currencyCode": "COP",
    "paidByParticipantId": "{{ana_id}}",
    "occurredAt": "2027-01-13T10:00:00Z",
    "shares": [{ "participantId": "{{ana_id}}", "shareBasisPoints": 10000 }]
}
HTTP 201
[Captures]
museum_id: jsonpath "$.id"

DELETE {{host}}/api/v1/trips/{{trip_id}}
HTTP 204

GET {{host}}/api/v1/trips/{{trip_id}}/expenses/{{museum_id}}
HTTP 404
