# Expenses API: errors. Shape: { "error": { "code": "...", "message": "..." } }
#   400 validation_error · 404 not_found · 412 version_conflict

POST {{host}}/api/v1/trips
Content-Type: application/json
{ "name": "Expense errors trip", "destination": "Cartagena", "startDate": "2027-01-10", "endDate": "2027-01-15" }
HTTP 201
[Captures]
trip_id: jsonpath "$.id"

POST {{host}}/api/v1/trips/{{trip_id}}/participants
Content-Type: application/json
{ "name": "Ana" }
HTTP 201
[Captures]
ana_id: jsonpath "$.id"

# A second trip, to show that its participants cannot be used here
POST {{host}}/api/v1/trips
Content-Type: application/json
{ "name": "Another trip", "destination": "Medellín", "startDate": "2027-02-10", "endDate": "2027-02-15" }
HTTP 201
[Captures]
other_trip_id: jsonpath "$.id"

POST {{host}}/api/v1/trips/{{other_trip_id}}/participants
Content-Type: application/json
{ "name": "Stranger" }
HTTP 201
[Captures]
stranger_id: jsonpath "$.id"

# --- 400: amountCents is not an integer (money is never a decimal) --------
POST {{host}}/api/v1/trips/{{trip_id}}/expenses
Content-Type: application/json
{
    "description": "Dinner", "amountCents": 10.5, "currencyCode": "COP", "paidByParticipantId": "{{ana_id}}",
    "occurredAt": "2027-01-11T20:00:00Z", "shares": [{ "participantId": "{{ana_id}}", "shareBasisPoints": 10000 }]
}
HTTP 400
[Asserts]
jsonpath "$.error.code" == "validation_error"
jsonpath "$.error.message" == "amountCents must be an integer"

# --- 400: amountCents out of range ----------------------------------------
POST {{host}}/api/v1/trips/{{trip_id}}/expenses
Content-Type: application/json
{
    "description": "Dinner", "amountCents": 0, "currencyCode": "COP", "paidByParticipantId": "{{ana_id}}",
    "occurredAt": "2027-01-11T20:00:00Z", "shares": [{ "participantId": "{{ana_id}}", "shareBasisPoints": 10000 }]
}
HTTP 400
[Asserts]
jsonpath "$.error.message" == "amountCents must be between 1 and 1000000000000"

# --- 400: invalid currency code -------------------------------------------
POST {{host}}/api/v1/trips/{{trip_id}}/expenses
Content-Type: application/json
{
    "description": "Dinner", "amountCents": 1000, "currencyCode": "PESOS", "paidByParticipantId": "{{ana_id}}",
    "occurredAt": "2027-01-11T20:00:00Z", "shares": [{ "participantId": "{{ana_id}}", "shareBasisPoints": 10000 }]
}
HTTP 400
[Asserts]
jsonpath "$.error.message" == "currencyCode must be a 3-letter ISO 4217 code, such as COP or USD"

# --- 400: occurredAt is not a timestamp -----------------------------------
POST {{host}}/api/v1/trips/{{trip_id}}/expenses
Content-Type: application/json
{
    "description": "Dinner", "amountCents": 1000, "currencyCode": "COP", "paidByParticipantId": "{{ana_id}}",
    "occurredAt": "2027-01-11", "shares": [{ "participantId": "{{ana_id}}", "shareBasisPoints": 10000 }]
}
HTTP 400
[Asserts]
jsonpath "$.error.message" == "occurredAt must be a timestamp (YYYY-MM-DDTHH:MM:SSZ)"

# --- 400: shares missing or empty -----------------------------------------
POST {{host}}/api/v1/trips/{{trip_id}}/expenses
Content-Type: application/json
{
    "description": "Dinner", "amountCents": 1000, "currencyCode": "COP", "paidByParticipantId": "{{ana_id}}",
    "occurredAt": "2027-01-11T20:00:00Z"
}
HTTP 400
[Asserts]
jsonpath "$.error.message" == "shares must be an array"

POST {{host}}/api/v1/trips/{{trip_id}}/expenses
Content-Type: application/json
{
    "description": "Dinner", "amountCents": 1000, "currencyCode": "COP", "paidByParticipantId": "{{ana_id}}",
    "occurredAt": "2027-01-11T20:00:00Z", "shares": []
}
HTTP 400
[Asserts]
jsonpath "$.error.message" == "shares must have at least one participant"

# --- 400: shares that do not add up to 100 % ------------------------------
POST {{host}}/api/v1/trips/{{trip_id}}/expenses
Content-Type: application/json
{
    "description": "Dinner", "amountCents": 1000, "currencyCode": "COP", "paidByParticipantId": "{{ana_id}}",
    "occurredAt": "2027-01-11T20:00:00Z", "shares": [{ "participantId": "{{ana_id}}", "shareBasisPoints": 9000 }]
}
HTTP 400
[Asserts]
jsonpath "$.error.message" == "shareBasisPoints must add up to 10000 (100 %)"

# --- 400: the same participant twice --------------------------------------
POST {{host}}/api/v1/trips/{{trip_id}}/expenses
Content-Type: application/json
{
    "description": "Dinner", "amountCents": 1000, "currencyCode": "COP", "paidByParticipantId": "{{ana_id}}",
    "occurredAt": "2027-01-11T20:00:00Z",
    "shares": [
        { "participantId": "{{ana_id}}", "shareBasisPoints": 5000 },
        { "participantId": "{{ana_id}}", "shareBasisPoints": 5000 }
    ]
}
HTTP 400
[Asserts]
jsonpath "$.error.message" == "shares must not repeat a participant"

# --- 400: a participant of another trip -----------------------------------
POST {{host}}/api/v1/trips/{{trip_id}}/expenses
Content-Type: application/json
{
    "description": "Dinner", "amountCents": 1000, "currencyCode": "COP", "paidByParticipantId": "{{ana_id}}",
    "occurredAt": "2027-01-11T20:00:00Z",
    "shares": [
        { "participantId": "{{ana_id}}", "shareBasisPoints": 5000 },
        { "participantId": "{{stranger_id}}", "shareBasisPoints": 5000 }
    ]
}
HTTP 400
[Asserts]
jsonpath "$.error.message" == "paidByParticipantId and every participantId of shares must be participants of the trip"

# --- 404: unknown trip ----------------------------------------------------
POST {{host}}/api/v1/trips/does-not-exist/expenses
Content-Type: application/json
{
    "description": "Dinner", "amountCents": 1000, "currencyCode": "COP", "paidByParticipantId": "{{ana_id}}",
    "occurredAt": "2027-01-11T20:00:00Z", "shares": [{ "participantId": "{{ana_id}}", "shareBasisPoints": 10000 }]
}
HTTP 404
[Asserts]
jsonpath "$.error.code" == "not_found"
jsonpath "$.error.message" == "trip not found"

GET {{host}}/api/v1/trips/does-not-exist/expenses
HTTP 404
[Asserts]
jsonpath "$.error.message" == "trip not found"

# --- 404: unknown expense, or an expense of another trip ------------------
GET {{host}}/api/v1/trips/{{trip_id}}/expenses/does-not-exist
HTTP 404
[Asserts]
jsonpath "$.error.code" == "not_found"
jsonpath "$.error.message" == "expense not found"

POST {{host}}/api/v1/trips/{{trip_id}}/expenses
Content-Type: application/json
{
    "description": "Dinner", "amountCents": 1000, "currencyCode": "COP", "paidByParticipantId": "{{ana_id}}",
    "occurredAt": "2027-01-11T20:00:00Z", "shares": [{ "participantId": "{{ana_id}}", "shareBasisPoints": 10000 }]
}
HTTP 201
[Captures]
expense_id: jsonpath "$.id"

GET {{host}}/api/v1/trips/{{other_trip_id}}/expenses/{{expense_id}}
HTTP 404
[Asserts]
jsonpath "$.error.message" == "expense not found"

# --- 412: stale If-Match --------------------------------------------------
PUT {{host}}/api/v1/trips/{{trip_id}}/expenses/{{expense_id}}
Content-Type: application/json
If-Match: "7"
{
    "description": "Dinner", "amountCents": 2000, "currencyCode": "COP", "paidByParticipantId": "{{ana_id}}",
    "occurredAt": "2027-01-11T20:00:00Z", "shares": [{ "participantId": "{{ana_id}}", "shareBasisPoints": 10000 }]
}
HTTP 412
[Asserts]
jsonpath "$.error.code" == "version_conflict"
jsonpath "$.error.message" == "expense was changed by someone else: get it again and retry"

DELETE {{host}}/api/v1/trips/{{trip_id}}/expenses/{{expense_id}}
If-Match: "7"
HTTP 412

# Clean up: deleting the trips deletes their participants and expenses
DELETE {{host}}/api/v1/trips/{{trip_id}}
HTTP 204

DELETE {{host}}/api/v1/trips/{{other_trip_id}}
HTTP 204
