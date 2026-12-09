# Expenses API: cursor pagination of GET /api/v1/trips/{tripId}/expenses.
#   ?limit=N      expenses per page, 1 to 100 (default 20)
#   ?cursor=...   the "nextCursor" of the previous page; omit it for the first page
# Response: { "expenses": [...newest first...], "nextCursor": "..." } with nextCursor null on the last page.
# Ordered by when the server stored them (createdAt), not by occurredAt.

POST {{host}}/api/v1/trips
Content-Type: application/json
{ "name": "Expense pagination trip", "destination": "Cartagena", "startDate": "2027-01-10", "endDate": "2027-01-15" }
HTTP 201
[Captures]
trip_id: jsonpath "$.id"

POST {{host}}/api/v1/trips/{{trip_id}}/participants
Content-Type: application/json
{ "name": "Ana" }
HTTP 201
[Captures]
ana_id: jsonpath "$.id"

POST {{host}}/api/v1/trips/{{trip_id}}/expenses
Content-Type: application/json
{
    "description": "Page expense 1", "amountCents": 1000, "currencyCode": "COP", "paidByParticipantId": "{{ana_id}}",
    "occurredAt": "2027-01-11T10:00:00Z", "shares": [{ "participantId": "{{ana_id}}", "shareBasisPoints": 10000 }]
}
HTTP 201

POST {{host}}/api/v1/trips/{{trip_id}}/expenses
Content-Type: application/json
{
    "description": "Page expense 2", "amountCents": 2000, "currencyCode": "COP", "paidByParticipantId": "{{ana_id}}",
    "occurredAt": "2027-01-11T11:00:00Z", "shares": [{ "participantId": "{{ana_id}}", "shareBasisPoints": 10000 }]
}
HTTP 201

POST {{host}}/api/v1/trips/{{trip_id}}/expenses
Content-Type: application/json
{
    "description": "Page expense 3", "amountCents": 3000, "currencyCode": "COP", "paidByParticipantId": "{{ana_id}}",
    "occurredAt": "2027-01-11T12:00:00Z", "shares": [{ "participantId": "{{ana_id}}", "shareBasisPoints": 10000 }]
}
HTTP 201

# --- First page -----------------------------------------------------------
GET {{host}}/api/v1/trips/{{trip_id}}/expenses
[Query]
limit: 2
HTTP 200
[Captures]
first_id: jsonpath "$.expenses[0].id"
second_id: jsonpath "$.expenses[1].id"
next_cursor: jsonpath "$.nextCursor"
[Asserts]
jsonpath "$.expenses" count == 2
jsonpath "$.expenses[0].shares" count == 1
jsonpath "$.nextCursor" isString

# --- Next page: the last expense, without repeating any -------------------
GET {{host}}/api/v1/trips/{{trip_id}}/expenses
[Query]
limit: 2
cursor: {{next_cursor}}
HTTP 200
[Asserts]
jsonpath "$.expenses" count == 1
jsonpath "$.expenses[*].id" not contains "{{first_id}}"
jsonpath "$.expenses[*].id" not contains "{{second_id}}"
jsonpath "$.nextCursor" == null

# --- Errors ---------------------------------------------------------------
GET {{host}}/api/v1/trips/{{trip_id}}/expenses
[Query]
limit: 0
HTTP 400
[Asserts]
jsonpath "$.error.message" == "limit must be between 1 and 100"

GET {{host}}/api/v1/trips/{{trip_id}}/expenses
[Query]
cursor: not-a-cursor
HTTP 400
[Asserts]
jsonpath "$.error.message" == "cursor is invalid: use the nextCursor of a previous response"

# --- Clean up -------------------------------------------------------------
DELETE {{host}}/api/v1/trips/{{trip_id}}
HTTP 204
