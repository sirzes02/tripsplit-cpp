# Participants API: errors. Shape: { "error": { "code": "...", "message": "..." } }
#   400 validation_error · 404 not_found · 409 conflict · 412 version_conflict

POST {{host}}/api/v1/trips
Content-Type: application/json
{ "name": "Errors trip", "destination": "Cartagena", "startDate": "2027-01-10", "endDate": "2027-01-15" }
HTTP 201
[Captures]
trip_id: jsonpath "$.id"

# --- 400: blank name ------------------------------------------------------
POST {{host}}/api/v1/trips/{{trip_id}}/participants
Content-Type: application/json
{ "name": "   ", "email": "ana@example.com" }
HTTP 400
[Asserts]
jsonpath "$.error.message" == "name is required"

# --- 400: email with the wrong type ---------------------------------------
POST {{host}}/api/v1/trips/{{trip_id}}/participants
Content-Type: application/json
{ "name": "Ana", "email": 42 }
HTTP 400
[Asserts]
jsonpath "$.error.message" == "email must be a string"

# --- 400: invalid email ---------------------------------------------------
POST {{host}}/api/v1/trips/{{trip_id}}/participants
Content-Type: application/json
{ "name": "Ana", "email": "ana@example" }
HTTP 400
[Asserts]
jsonpath "$.error.message" == "email must be a valid email address"

# --- 404: unknown trip ----------------------------------------------------
POST {{host}}/api/v1/trips/does-not-exist/participants
Content-Type: application/json
{ "name": "Ana" }
HTTP 404
[Asserts]
jsonpath "$.error.code" == "not_found"
jsonpath "$.error.message" == "trip not found"

GET {{host}}/api/v1/trips/does-not-exist/participants
HTTP 404
[Asserts]
jsonpath "$.error.message" == "trip not found"

# --- 404: unknown participant ---------------------------------------------
GET {{host}}/api/v1/trips/{{trip_id}}/participants/does-not-exist
HTTP 404
[Asserts]
jsonpath "$.error.code" == "not_found"
jsonpath "$.error.message" == "participant not found"

# --- 409: email already used in the trip (compared ignoring case) ---------
POST {{host}}/api/v1/trips/{{trip_id}}/participants
Content-Type: application/json
{ "name": "Ana", "email": "ana@example.com" }
HTTP 201
[Captures]
participant_id: jsonpath "$.id"

POST {{host}}/api/v1/trips/{{trip_id}}/participants
Content-Type: application/json
{ "name": "Other Ana", "email": "ANA@example.com" }
HTTP 409
[Asserts]
jsonpath "$.error.code" == "conflict"
jsonpath "$.error.message" == "email is already used by another participant of this trip"

# --- 412: stale If-Match --------------------------------------------------
PUT {{host}}/api/v1/trips/{{trip_id}}/participants/{{participant_id}}
Content-Type: application/json
If-Match: "7"
{ "name": "Ana", "email": "ana@example.com" }
HTTP 412
[Asserts]
jsonpath "$.error.code" == "version_conflict"

# Clean up: deleting the trip deletes its participants
DELETE {{host}}/api/v1/trips/{{trip_id}}
HTTP 204
