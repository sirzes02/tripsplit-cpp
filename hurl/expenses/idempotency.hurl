# Idempotency-Key on POST /api/v1/trips/{tripId}/expenses (docs/adr/0009-idempotency-keys.md): a retry with the same
# key gets the expense created the first time. Expenses have no unique field, so without the key a retry would
# silently add the same expense twice.

# A unique key for this run: the server echoes X-Request-Id, so it is captured from there
GET {{host}}/health
X-Request-Id: {{newUuid}}
HTTP 200
[Captures]
key: header "X-Request-Id"

POST {{host}}/api/v1/trips
Content-Type: application/json
{ "name": "Expense idempotency trip", "destination": "Cartagena", "startDate": "2027-01-10", "endDate": "2027-01-15" }
HTTP 201
[Captures]
trip_id: jsonpath "$.id"

POST {{host}}/api/v1/trips/{{trip_id}}/participants
Content-Type: application/json
{ "name": "Ana" }
HTTP 201
[Captures]
ana_id: jsonpath "$.id"

# --- First request: creates the expense -------------------------------------
POST {{host}}/api/v1/trips/{{trip_id}}/expenses
Content-Type: application/json
Idempotency-Key: {{key}}
{
    "description": "Hotel", "amountCents": 450000, "currencyCode": "COP", "paidByParticipantId": "{{ana_id}}",
    "occurredAt": "2027-01-10T15:00:00Z", "shares": [{ "participantId": "{{ana_id}}", "shareBasisPoints": 10000 }]
}
HTTP 201
[Captures]
expense_id: jsonpath "$.id"
[Asserts]
header "Idempotent-Replayed" not exists

# --- Retry with the same key and body: same response, no second expense -----
POST {{host}}/api/v1/trips/{{trip_id}}/expenses
Content-Type: application/json
Idempotency-Key: {{key}}
{
    "description": "Hotel", "amountCents": 450000, "currencyCode": "COP", "paidByParticipantId": "{{ana_id}}",
    "occurredAt": "2027-01-10T15:00:00Z", "shares": [{ "participantId": "{{ana_id}}", "shareBasisPoints": 10000 }]
}
HTTP 201
[Asserts]
jsonpath "$.id" == "{{expense_id}}"
header "ETag" == "\"1\""
header "Idempotent-Replayed" == "true"

GET {{host}}/api/v1/trips/{{trip_id}}/expenses
HTTP 200
[Asserts]
jsonpath "$.expenses" count == 1

# --- Same key with a different body: 422 ------------------------------------
POST {{host}}/api/v1/trips/{{trip_id}}/expenses
Content-Type: application/json
Idempotency-Key: {{key}}
{
    "description": "Hotel", "amountCents": 999, "currencyCode": "COP", "paidByParticipantId": "{{ana_id}}",
    "occurredAt": "2027-01-10T15:00:00Z", "shares": [{ "participantId": "{{ana_id}}", "shareBasisPoints": 10000 }]
}
HTTP 422
[Asserts]
jsonpath "$.error.code" == "idempotency_key_reused"

# --- Clean up ---------------------------------------------------------------
DELETE {{host}}/api/v1/trips/{{trip_id}}
HTTP 204
