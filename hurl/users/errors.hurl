# Users API: errors. Shape: { "error": { "code": "...", "message": "..." } }
#   400 validation_error · 404 not_found · 409 conflict · 412 version_conflict

# --- 400: blank name ------------------------------------------------------
POST {{host}}/api/v1/users
Content-Type: application/json
{ "name": "   ", "email": "ana@example.com" }
HTTP 400
[Asserts]
jsonpath "$.error.message" == "name is required"

# --- 400: email with the wrong type ---------------------------------------
POST {{host}}/api/v1/users
Content-Type: application/json
{ "name": "Ana", "email": 42 }
HTTP 400
[Asserts]
jsonpath "$.error.message" == "email must be a string"

# --- 400: invalid email ---------------------------------------------------
POST {{host}}/api/v1/users
Content-Type: application/json
{ "name": "Ana", "email": "ana@example" }
HTTP 400
[Asserts]
jsonpath "$.error.message" == "email must be a valid email address"

# --- 404: unknown user ----------------------------------------------------
GET {{host}}/api/v1/users/does-not-exist
HTTP 404
[Asserts]
jsonpath "$.error.code" == "not_found"

# --- 409: email already used (compared ignoring case) ---------------------
POST {{host}}/api/v1/users
Content-Type: application/json
{ "name": "Ana", "email": "dup-{{newUuid}}@example.com" }
HTTP 201
[Captures]
user_id: jsonpath "$.id"
email: jsonpath "$.email"

POST {{host}}/api/v1/users
Content-Type: application/json
{ "name": "Other Ana", "email": "{{email}}" }
HTTP 409
[Asserts]
jsonpath "$.error.code" == "conflict"
jsonpath "$.error.message" == "email is already used by another user"

# --- 412: stale If-Match --------------------------------------------------
PUT {{host}}/api/v1/users/{{user_id}}
Content-Type: application/json
If-Match: "7"
{ "name": "Ana", "email": "{{email}}" }
HTTP 412
[Asserts]
jsonpath "$.error.code" == "version_conflict"

# Clean up
DELETE {{host}}/api/v1/users/{{user_id}}
HTTP 204
