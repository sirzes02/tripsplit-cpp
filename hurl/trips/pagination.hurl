# Trips API: cursor pagination of GET /api/v1/trips.
#   ?limit=N      trips per page, 1 to 100 (default 20)
#   ?cursor=...   the "nextCursor" of the previous page; omit it for the first page
# Response: { "trips": [...newest first...], "nextCursor": "..." } with nextCursor null on the last page.
# The database may already have trips, so this file creates three and only checks what pagination guarantees.

POST {{host}}/api/v1/trips
Content-Type: application/json
{ "name": "Page trip 1", "destination": "Bogotá", "startDate": "2027-01-10", "endDate": "2027-01-12" }
HTTP 201
[Captures]
trip_1: jsonpath "$.id"

POST {{host}}/api/v1/trips
Content-Type: application/json
{ "name": "Page trip 2", "destination": "Medellín", "startDate": "2027-01-10", "endDate": "2027-01-12" }
HTTP 201
[Captures]
trip_2: jsonpath "$.id"

POST {{host}}/api/v1/trips
Content-Type: application/json
{ "name": "Page trip 3", "destination": "Cali", "startDate": "2027-01-10", "endDate": "2027-01-12" }
HTTP 201
[Captures]
trip_3: jsonpath "$.id"

# --- First page -----------------------------------------------------------
GET {{host}}/api/v1/trips
[Query]
limit: 2
HTTP 200
[Captures]
first_id: jsonpath "$.trips[0].id"
second_id: jsonpath "$.trips[1].id"
next_cursor: jsonpath "$.nextCursor"
[Asserts]
jsonpath "$.trips" count == 2
jsonpath "$.nextCursor" isString

# --- Next page: continues after the first one, without repeating trips ---
GET {{host}}/api/v1/trips
[Query]
limit: 2
cursor: {{next_cursor}}
HTTP 200
[Asserts]
jsonpath "$.trips" count >= 1
jsonpath "$.trips[*].id" not contains "{{first_id}}"
jsonpath "$.trips[*].id" not contains "{{second_id}}"

# --- Errors ---------------------------------------------------------------
GET {{host}}/api/v1/trips
[Query]
limit: 0
HTTP 400
[Asserts]
jsonpath "$.error.code" == "validation_error"
jsonpath "$.error.message" == "limit must be between 1 and 100"

GET {{host}}/api/v1/trips
[Query]
limit: abc
HTTP 400
[Asserts]
jsonpath "$.error.message" == "limit must be an integer"

GET {{host}}/api/v1/trips
[Query]
cursor: not-a-cursor
HTTP 400
[Asserts]
jsonpath "$.error.message" == "cursor is invalid: use the nextCursor of a previous response"

# --- Clean up -------------------------------------------------------------
DELETE {{host}}/api/v1/trips/{{trip_1}}
HTTP 204

DELETE {{host}}/api/v1/trips/{{trip_2}}
HTTP 204

DELETE {{host}}/api/v1/trips/{{trip_3}}
HTTP 204
