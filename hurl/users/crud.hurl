# Users API: full flow. This file creates its own user and deletes it at the end.

# --- Create a user --------------------------------------------------------
# Returns 201; the server assigns id, createdAt, updatedAt and version.
# name is trimmed (1 to 64 characters); email is trimmed, stored in lowercase and must be unique (409 otherwise).
POST {{host}}/api/v1/users
Content-Type: application/json
{
    "name": "  Ana  ",
    "email": "  ANA-{{newUuid}}@Example.com "
}
HTTP 201
[Captures]
user_id: jsonpath "$.id"
email: jsonpath "$.email"
created_at: jsonpath "$.createdAt"
[Asserts]
jsonpath "$.id" isString
jsonpath "$.name" == "Ana"
jsonpath "$.email" startsWith "ana-"
jsonpath "$.email" endsWith "@example.com"
jsonpath "$.createdAt" isIsoDate
jsonpath "$.updatedAt" == "{{created_at}}"
jsonpath "$.version" == 1
header "ETag" == "\"1\""

# --- List users -----------------------------------------------------------
# Paginated, newest first: { "users": [...], "nextCursor": ... }.
GET {{host}}/api/v1/users
HTTP 200
[Asserts]
jsonpath "$.users" isCollection
jsonpath "$.users[*].id" contains "{{user_id}}"

# --- Get a user by id -----------------------------------------------------
GET {{host}}/api/v1/users/{{user_id}}
HTTP 200
[Asserts]
jsonpath "$.id" == "{{user_id}}"
jsonpath "$.email" == "{{email}}"
header "ETag" == "\"1\""

# --- Update a user --------------------------------------------------------
# PUT replaces the user: name and email are required. If-Match works as in trips.
PUT {{host}}/api/v1/users/{{user_id}}
Content-Type: application/json
If-Match: "1"
{
    "name": "Ana Gómez",
    "email": "{{email}}"
}
HTTP 200
[Asserts]
jsonpath "$.name" == "Ana Gómez"
jsonpath "$.version" == 2
header "ETag" == "\"2\""

# --- Delete a user --------------------------------------------------------
DELETE {{host}}/api/v1/users/{{user_id}}
If-Match: "2"
HTTP 204

GET {{host}}/api/v1/users/{{user_id}}
HTTP 404
