# Users API: cursor pagination of GET /api/v1/users.
#   ?limit=N      users per page, 1 to 100 (default 20)
#   ?cursor=...   the "nextCursor" of the previous page; omit it for the first page
# Response: { "users": [...newest first...], "nextCursor": "..." } with nextCursor null on the last page.
# The database may already have users, so this file creates three (unique emails) and only checks what pagination
# guarantees.

POST {{host}}/api/v1/users
Content-Type: application/json
{ "name": "Page user 1", "email": "page-1-{{newUuid}}@example.com" }
HTTP 201
[Captures]
user_1: jsonpath "$.id"

POST {{host}}/api/v1/users
Content-Type: application/json
{ "name": "Page user 2", "email": "page-2-{{newUuid}}@example.com" }
HTTP 201
[Captures]
user_2: jsonpath "$.id"

POST {{host}}/api/v1/users
Content-Type: application/json
{ "name": "Page user 3", "email": "page-3-{{newUuid}}@example.com" }
HTTP 201
[Captures]
user_3: jsonpath "$.id"

# --- First page -----------------------------------------------------------
GET {{host}}/api/v1/users
[Query]
limit: 2
HTTP 200
[Captures]
first_id: jsonpath "$.users[0].id"
second_id: jsonpath "$.users[1].id"
next_cursor: jsonpath "$.nextCursor"
[Asserts]
jsonpath "$.users" count == 2
jsonpath "$.nextCursor" isString

# --- Next page: continues after the first one, without repeating users ---
GET {{host}}/api/v1/users
[Query]
limit: 2
cursor: {{next_cursor}}
HTTP 200
[Asserts]
jsonpath "$.users" count >= 1
jsonpath "$.users[*].id" not contains "{{first_id}}"
jsonpath "$.users[*].id" not contains "{{second_id}}"

# --- Errors ---------------------------------------------------------------
GET {{host}}/api/v1/users
[Query]
limit: 101
HTTP 400
[Asserts]
jsonpath "$.error.code" == "validation_error"
jsonpath "$.error.message" == "limit must be between 1 and 100"

GET {{host}}/api/v1/users
[Query]
cursor: not-a-cursor
HTTP 400
[Asserts]
jsonpath "$.error.message" == "cursor is invalid: use the nextCursor of a previous response"

# --- Clean up -------------------------------------------------------------
DELETE {{host}}/api/v1/users/{{user_1}}
HTTP 204

DELETE {{host}}/api/v1/users/{{user_2}}
HTTP 204

DELETE {{host}}/api/v1/users/{{user_3}}
HTTP 204
