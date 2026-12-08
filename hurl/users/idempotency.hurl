# Idempotency-Key on POST /api/v1/users (docs/adr/0009-idempotency-keys.md): a retry with the same key gets the user
# created the first time instead of a 409 for the email it just registered.

# A unique key and email for this run: the server echoes X-Request-Id, so it is captured from there
GET {{host}}/health
X-Request-Id: {{newUuid}}
HTTP 200
[Captures]
key: header "X-Request-Id"

# --- First request: creates the user ----------------------------------------
POST {{host}}/api/v1/users
Content-Type: application/json
Idempotency-Key: {{key}}
{ "name": "Retry user", "email": "retry-{{key}}@example.com" }
HTTP 201
[Captures]
user_id: jsonpath "$.id"
[Asserts]
header "Idempotent-Replayed" not exists

# --- Retry with the same key and body: same response, no 409 ----------------
POST {{host}}/api/v1/users
Content-Type: application/json
Idempotency-Key: {{key}}
{ "name": "Retry user", "email": "retry-{{key}}@example.com" }
HTTP 201
[Asserts]
jsonpath "$.id" == "{{user_id}}"
header "ETag" == "\"1\""
header "Idempotent-Replayed" == "true"

# --- The same email without the key is a new request: 409 -------------------
POST {{host}}/api/v1/users
Content-Type: application/json
{ "name": "Retry user", "email": "retry-{{key}}@example.com" }
HTTP 409
[Asserts]
jsonpath "$.error.code" == "conflict"

# --- Same key with a different body: 422 ------------------------------------
POST {{host}}/api/v1/users
Content-Type: application/json
Idempotency-Key: {{key}}
{ "name": "Another user", "email": "retry-{{key}}@example.com" }
HTTP 422
[Asserts]
jsonpath "$.error.code" == "idempotency_key_reused"

# --- Clean up ---------------------------------------------------------------
DELETE {{host}}/api/v1/users/{{user_id}}
HTTP 204
