# Health check: confirms the service is up.
GET {{host}}/health
HTTP 200
[Asserts]
jsonpath "$.status" == "ok"
jsonpath "$.service" == "tripsplit"
