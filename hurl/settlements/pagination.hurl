# Settlements API: cursor pagination of GET /api/v1/trips/{tripId}/settlements.
#   ?limit=N      settlements per page, 1 to 100 (default 20)
#   ?cursor=...   the "nextCursor" of the previous page; omit it for the first page
# Response: { "settlements": [...newest first...], "nextCursor": "..." } with nextCursor null on the last page.
# Ordered by when the server stored them (createdAt), not by paidAt.

POST {{host}}/api/v1/trips
Content-Type: application/json
{ "name": "Settlement pagination trip", "destination": "Cartagena", "startDate": "2027-01-10", "endDate": "2027-01-15" }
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

POST {{host}}/api/v1/trips/{{trip_id}}/settlements
Content-Type: application/json
{
    "fromParticipantId": "{{luis_id}}", "toParticipantId": "{{ana_id}}", "amountCents": 1000, "currencyCode": "COP",
    "paidAt": "2027-01-11T10:00:00Z"
}
HTTP 201

POST {{host}}/api/v1/trips/{{trip_id}}/settlements
Content-Type: application/json
{
    "fromParticipantId": "{{luis_id}}", "toParticipantId": "{{ana_id}}", "amountCents": 2000, "currencyCode": "COP",
    "paidAt": "2027-01-11T11:00:00Z"
}
HTTP 201

POST {{host}}/api/v1/trips/{{trip_id}}/settlements
Content-Type: application/json
{
    "fromParticipantId": "{{ana_id}}", "toParticipantId": "{{luis_id}}", "amountCents": 3000, "currencyCode": "COP",
    "paidAt": "2027-01-11T12:00:00Z"
}
HTTP 201

# --- First page -----------------------------------------------------------
GET {{host}}/api/v1/trips/{{trip_id}}/settlements
[Query]
limit: 2
HTTP 200
[Captures]
first_id: jsonpath "$.settlements[0].id"
second_id: jsonpath "$.settlements[1].id"
next_cursor: jsonpath "$.nextCursor"
[Asserts]
jsonpath "$.settlements" count == 2
jsonpath "$.nextCursor" isString

# --- Next page: the last settlement, without repeating any ----------------
GET {{host}}/api/v1/trips/{{trip_id}}/settlements
[Query]
limit: 2
cursor: {{next_cursor}}
HTTP 200
[Asserts]
jsonpath "$.settlements" count == 1
jsonpath "$.settlements[*].id" not contains "{{first_id}}"
jsonpath "$.settlements[*].id" not contains "{{second_id}}"
jsonpath "$.nextCursor" == null

# --- Errors ---------------------------------------------------------------
GET {{host}}/api/v1/trips/{{trip_id}}/settlements
[Query]
limit: 0
HTTP 400
[Asserts]
jsonpath "$.error.message" == "limit must be between 1 and 100"

GET {{host}}/api/v1/trips/{{trip_id}}/settlements
[Query]
cursor: not-a-cursor
HTTP 400
[Asserts]
jsonpath "$.error.message" == "cursor is invalid: use the nextCursor of a previous response"

# --- Clean up -------------------------------------------------------------
DELETE {{host}}/api/v1/trips/{{trip_id}}
HTTP 204
