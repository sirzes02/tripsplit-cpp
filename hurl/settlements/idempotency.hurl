# Idempotency-Key on POST /api/v1/trips/{tripId}/settlements (docs/adr/0009-idempotency-keys.md): a retry with the
# same key gets the settlement created the first time. Settlements have no unique field, so without the key a retry
# would record the same payment twice.

# A unique key for this run: the server echoes X-Request-Id, so it is captured from there
GET {{host}}/health
X-Request-Id: {{newUuid}}
HTTP 200
[Captures]
key: header "X-Request-Id"

POST {{host}}/api/v1/trips
Content-Type: application/json
{ "name": "Settlement idempotency trip", "destination": "Cartagena", "startDate": "2027-01-10", "endDate": "2027-01-15" }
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

# --- First request: creates the settlement --------------------------------
POST {{host}}/api/v1/trips/{{trip_id}}/settlements
Content-Type: application/json
Idempotency-Key: {{key}}
{
    "fromParticipantId": "{{luis_id}}", "toParticipantId": "{{ana_id}}", "amountCents": 450000, "currencyCode": "COP",
    "paidAt": "2027-01-10T15:00:00Z"
}
HTTP 201
[Captures]
settlement_id: jsonpath "$.id"
[Asserts]
header "Idempotent-Replayed" not exists

# --- Retry with the same key and body: same response, no second settlement
POST {{host}}/api/v1/trips/{{trip_id}}/settlements
Content-Type: application/json
Idempotency-Key: {{key}}
{
    "fromParticipantId": "{{luis_id}}", "toParticipantId": "{{ana_id}}", "amountCents": 450000, "currencyCode": "COP",
    "paidAt": "2027-01-10T15:00:00Z"
}
HTTP 201
[Asserts]
jsonpath "$.id" == "{{settlement_id}}"
header "ETag" == "\"1\""
header "Idempotent-Replayed" == "true"

GET {{host}}/api/v1/trips/{{trip_id}}/settlements
HTTP 200
[Asserts]
jsonpath "$.settlements" count == 1

# --- Same key with a different body: 422 ----------------------------------
POST {{host}}/api/v1/trips/{{trip_id}}/settlements
Content-Type: application/json
Idempotency-Key: {{key}}
{
    "fromParticipantId": "{{luis_id}}", "toParticipantId": "{{ana_id}}", "amountCents": 999, "currencyCode": "COP",
    "paidAt": "2027-01-10T15:00:00Z"
}
HTTP 422
[Asserts]
jsonpath "$.error.code" == "idempotency_key_reused"

# --- Clean up -------------------------------------------------------------
DELETE {{host}}/api/v1/trips/{{trip_id}}
HTTP 204
