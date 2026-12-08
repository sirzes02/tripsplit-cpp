# Trips API: full flow.
# All bodies are JSON; dates use the YYYY-MM-DD format.
# This file creates its own trip and deletes it at the end.

# --- Create a trip --------------------------------------------------------
# Returns 201 with the created trip; the server assigns id and createdAt.
# name and destination are trimmed and must have 1 to 64 characters.
POST {{host}}/api/v1/trips
Content-Type: application/json
{
    "name": "  Beach trip  ",
    "destination": "Cartagena",
    "startDate": "2027-01-10",
    "endDate": "2027-01-15"
}
HTTP 201
[Captures]
trip_id: jsonpath "$.id"
[Asserts]
jsonpath "$.id" isString
jsonpath "$.name" == "Beach trip"
jsonpath "$.destination" == "Cartagena"
jsonpath "$.startDate" == "2027-01-10"
jsonpath "$.endDate" == "2027-01-15"
jsonpath "$.createdAt" isIsoDate

# --- List trips -----------------------------------------------------------
# Paginated, newest first: { "trips": [...], "nextCursor": ... }. See pagination.hurl.
GET {{host}}/api/v1/trips
HTTP 200
[Asserts]
jsonpath "$.trips" isCollection
jsonpath "$.trips[*].id" contains "{{trip_id}}"

# --- Get a trip by id -----------------------------------------------------
GET {{host}}/api/v1/trips/{{trip_id}}
HTTP 200
[Asserts]
jsonpath "$.id" == "{{trip_id}}"
jsonpath "$.name" == "Beach trip"

# --- Update a trip --------------------------------------------------------
# PUT replaces the trip: all four fields are required.
PUT {{host}}/api/v1/trips/{{trip_id}}
Content-Type: application/json
{
    "name": "Beach trip (extended)",
    "destination": "Santa Marta",
    "startDate": "2027-01-10",
    "endDate": "2027-01-20"
}
HTTP 200
[Asserts]
jsonpath "$.id" == "{{trip_id}}"
jsonpath "$.destination" == "Santa Marta"
jsonpath "$.endDate" == "2027-01-20"

# --- Delete a trip --------------------------------------------------------
# Returns 204 with no body.
DELETE {{host}}/api/v1/trips/{{trip_id}}
HTTP 204

# Once deleted, the trip no longer exists.
GET {{host}}/api/v1/trips/{{trip_id}}
HTTP 404
