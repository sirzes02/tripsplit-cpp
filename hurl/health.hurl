# Liveness: the process is up. Never touches the database.
# Also reports which version and commit are running.
GET {{host}}/health
HTTP 200
[Asserts]
jsonpath "$.status" == "ok"
jsonpath "$.service" == "tripsplit"
jsonpath "$.version" matches /^\d+\.\d+\.\d+$/
jsonpath "$.commit" isString

# Readiness: 200 when every dependency is available, 503 { "status": "not_ready" } otherwise.
GET {{host}}/health/ready
HTTP 200
[Asserts]
jsonpath "$.status" == "ready"
jsonpath "$.checks.database" == "ok"
