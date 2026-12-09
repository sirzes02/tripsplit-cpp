# Participants API: cursor pagination of GET /api/v1/trips/{tripId}/participants.
#   ?limit=N      participants per page, 1 to 100 (default 20)
#   ?cursor=...   the "nextCursor" of the previous page; omit it for the first page
# Response: { "participants": [...newest first...], "nextCursor": "..." } with nextCursor null on the last page.
# The list only has the participants of that trip, so this file creates its own trip with three of them.

POST {{host}}/api/v1/trips
Content-Type: application/json
{ "name": "Pagination trip", "destination": "Cartagena", "startDate": "2027-01-10", "endDate": "2027-01-15" }
HTTP 201
[Captures]
trip_id: jsonpath "$.id"

POST {{host}}/api/v1/trips/{{trip_id}}/participants
Content-Type: application/json
{ "name": "Page participant 1" }
HTTP 201

POST {{host}}/api/v1/trips/{{trip_id}}/participants
Content-Type: application/json
{ "name": "Page participant 2" }
HTTP 201

POST {{host}}/api/v1/trips/{{trip_id}}/participants
Content-Type: application/json
{ "name": "Page participant 3" }
HTTP 201

# --- First page -----------------------------------------------------------
GET {{host}}/api/v1/trips/{{trip_id}}/participants
[Query]
limit: 2
HTTP 200
[Captures]
first_id: jsonpath "$.participants[0].id"
second_id: jsonpath "$.participants[1].id"
next_cursor: jsonpath "$.nextCursor"
[Asserts]
jsonpath "$.participants" count == 2
jsonpath "$.nextCursor" isString

# --- Next page: the last participant, without repeating any ---------------
GET {{host}}/api/v1/trips/{{trip_id}}/participants
[Query]
limit: 2
cursor: {{next_cursor}}
HTTP 200
[Asserts]
jsonpath "$.participants" count == 1
jsonpath "$.participants[*].id" not contains "{{first_id}}"
jsonpath "$.participants[*].id" not contains "{{second_id}}"
jsonpath "$.nextCursor" == null

# --- Errors ---------------------------------------------------------------
GET {{host}}/api/v1/trips/{{trip_id}}/participants
[Query]
limit: 101
HTTP 400
[Asserts]
jsonpath "$.error.code" == "validation_error"
jsonpath "$.error.message" == "limit must be between 1 and 100"

GET {{host}}/api/v1/trips/{{trip_id}}/participants
[Query]
cursor: not-a-cursor
HTTP 400
[Asserts]
jsonpath "$.error.message" == "cursor is invalid: use the nextCursor of a previous response"

# --- Clean up: deleting the trip deletes its participants -----------------
DELETE {{host}}/api/v1/trips/{{trip_id}}
HTTP 204
