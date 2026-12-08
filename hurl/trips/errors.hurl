# Trips API: errors.
# Every error has the shape: { "error": { "code": "...", "message": "..." } }
#   400 validation_error · 404 not_found · 500 internal_error

# --- 400: the body is not valid JSON --------------------------------------
POST {{host}}/api/v1/trips
Content-Type: application/json
`{this is not json`
HTTP 400
[Asserts]
jsonpath "$.error.code" == "validation_error"
jsonpath "$.error.message" == "body must be valid JSON"

# --- 400: the body is JSON but not an object ------------------------------
POST {{host}}/api/v1/trips
Content-Type: application/json
[]
HTTP 400
[Asserts]
jsonpath "$.error.message" == "Body must be a JSON object"

# --- 400: a field has the wrong type --------------------------------------
POST {{host}}/api/v1/trips
Content-Type: application/json
{ "name": 42, "destination": "Cartagena", "startDate": "2027-01-10", "endDate": "2027-01-15" }
HTTP 400
[Asserts]
jsonpath "$.error.message" == "name must be a string"

# --- 400: invalid date format ---------------------------------------------
POST {{host}}/api/v1/trips
Content-Type: application/json
{ "name": "Beach trip", "destination": "Cartagena", "startDate": "10/01/2027", "endDate": "2027-01-15" }
HTTP 400
[Asserts]
jsonpath "$.error.message" == "startDate must be a date (YYYY-MM-DD)"

# --- 400: blank name ------------------------------------------------------
POST {{host}}/api/v1/trips
Content-Type: application/json
{ "name": "   ", "destination": "Cartagena", "startDate": "2027-01-10", "endDate": "2027-01-15" }
HTTP 400
[Asserts]
jsonpath "$.error.message" == "name is required"

# --- 400: endDate before startDate ----------------------------------------
POST {{host}}/api/v1/trips
Content-Type: application/json
{ "name": "Beach trip", "destination": "Cartagena", "startDate": "2027-01-15", "endDate": "2027-01-10" }
HTTP 400
[Asserts]
jsonpath "$.error.message" == "endDate must be on or after startDate"

# --- 404: the trip does not exist -----------------------------------------
GET {{host}}/api/v1/trips/does-not-exist
HTTP 404
[Asserts]
jsonpath "$.error.code" == "not_found"
jsonpath "$.error.message" == "trip not found"

PUT {{host}}/api/v1/trips/does-not-exist
Content-Type: application/json
{ "name": "Beach trip", "destination": "Cartagena", "startDate": "2027-01-10", "endDate": "2027-01-15" }
HTTP 404

DELETE {{host}}/api/v1/trips/does-not-exist
HTTP 404
