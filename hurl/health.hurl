# Liveness: the process is up. Never touches the database.
# Also reports which version and commit are running.
GET {{host}}/health
HTTP 200
[Asserts]
jsonpath "$.status" == "ok"
jsonpath "$.service" == "tripsplit"
jsonpath "$.version" matches /^\d+\.\d+\.\d+$/
jsonpath "$.commit" isString
header "X-Request-Id" exists

# Every response carries an X-Request-Id; a valid id sent by the client is echoed back.
GET {{host}}/health
X-Request-Id: hurl-health-check-1
HTTP 200
[Asserts]
header "X-Request-Id" == "hurl-health-check-1"

# An invalid id (spaces, too long, ...) is replaced by a generated one.
GET {{host}}/health
X-Request-Id: not a valid id
HTTP 200
[Asserts]
header "X-Request-Id" != "not a valid id"

# Readiness: 200 when every dependency is available, 503 { "status": "not_ready" } otherwise.
GET {{host}}/health/ready
HTTP 200
[Asserts]
jsonpath "$.status" == "ready"
jsonpath "$.checks.database" == "ok"
