# Idempotency-Key: makes POST safe to retry (for example, when the app loses the connection before the response).
# Send a new unique key (a UUID) for each trip the user creates, and the same key when retrying that creation.
# The server remembers each key for 24 hours.

# A unique key for this run: the server echoes X-Request-Id, so it is captured from there
GET {{host}}/health
X-Request-Id: {{newUuid}}
HTTP 200
[Captures]
key: header "X-Request-Id"

# --- First request: creates the trip ---------------------------------------
POST {{host}}/api/v1/trips
Content-Type: application/json
Idempotency-Key: {{key}}
{ "name": "Retry trip", "destination": "Cartagena", "startDate": "2027-01-10", "endDate": "2027-01-15" }
HTTP 201
[Captures]
trip_id: jsonpath "$.id"
[Asserts]
header "Idempotent-Replayed" not exists

# --- Retry with the same key and body: same response, no new trip ---------
POST {{host}}/api/v1/trips
Content-Type: application/json
Idempotency-Key: {{key}}
{ "name": "Retry trip", "destination": "Cartagena", "startDate": "2027-01-10", "endDate": "2027-01-15" }
HTTP 201
[Asserts]
jsonpath "$.id" == "{{trip_id}}"
header "ETag" == "\"1\""
header "Idempotent-Replayed" == "true"

# --- Same key with a different body: 422 -----------------------------------
POST {{host}}/api/v1/trips
Content-Type: application/json
Idempotency-Key: {{key}}
{ "name": "Another trip", "destination": "Cartagena", "startDate": "2027-01-10", "endDate": "2027-01-15" }
HTTP 422
[Asserts]
jsonpath "$.error.code" == "idempotency_key_reused"

# --- Invalid key: 400 -------------------------------------------------------
POST {{host}}/api/v1/trips
Content-Type: application/json
Idempotency-Key: not a valid key
{ "name": "Retry trip", "destination": "Cartagena", "startDate": "2027-01-10", "endDate": "2027-01-15" }
HTTP 400
[Asserts]
jsonpath "$.error.code" == "validation_error"

# --- Clean up ---------------------------------------------------------------
DELETE {{host}}/api/v1/trips/{{trip_id}}
HTTP 204
