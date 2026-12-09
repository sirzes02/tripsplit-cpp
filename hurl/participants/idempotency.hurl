# Idempotency-Key on POST /api/v1/trips/{tripId}/participants (docs/adr/0009-idempotency-keys.md): a retry with the
# same key gets the participant created the first time instead of a 409 for the email it just added.

# A unique key for this run: the server echoes X-Request-Id, so it is captured from there
GET {{host}}/health
X-Request-Id: {{newUuid}}
HTTP 200
[Captures]
key: header "X-Request-Id"

POST {{host}}/api/v1/trips
Content-Type: application/json
{ "name": "Idempotency trip", "destination": "Cartagena", "startDate": "2027-01-10", "endDate": "2027-01-15" }
HTTP 201
[Captures]
trip_id: jsonpath "$.id"

# --- First request: creates the participant ---------------------------------
POST {{host}}/api/v1/trips/{{trip_id}}/participants
Content-Type: application/json
Idempotency-Key: {{key}}
{ "name": "Retry participant", "email": "retry@example.com" }
HTTP 201
[Captures]
participant_id: jsonpath "$.id"
[Asserts]
header "Idempotent-Replayed" not exists

# --- Retry with the same key and body: same response, no 409 ----------------
POST {{host}}/api/v1/trips/{{trip_id}}/participants
Content-Type: application/json
Idempotency-Key: {{key}}
{ "name": "Retry participant", "email": "retry@example.com" }
HTTP 201
[Asserts]
jsonpath "$.id" == "{{participant_id}}"
header "ETag" == "\"1\""
header "Idempotent-Replayed" == "true"

# --- Without the key, the same body is a new request: 409 -------------------
POST {{host}}/api/v1/trips/{{trip_id}}/participants
Content-Type: application/json
{ "name": "Retry participant", "email": "retry@example.com" }
HTTP 409
[Asserts]
jsonpath "$.error.code" == "conflict"

# --- Same key with a different body: 422 ------------------------------------
POST {{host}}/api/v1/trips/{{trip_id}}/participants
Content-Type: application/json
Idempotency-Key: {{key}}
{ "name": "Another participant", "email": "retry@example.com" }
HTTP 422
[Asserts]
jsonpath "$.error.code" == "idempotency_key_reused"

# --- Clean up ---------------------------------------------------------------
DELETE {{host}}/api/v1/trips/{{trip_id}}
HTTP 204
