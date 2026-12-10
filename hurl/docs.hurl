# The OpenAPI document the server generates from the code (docs/adr/0014)
GET {{host}}/openapi.json
HTTP 200
[Asserts]
header "Content-Type" contains "application/json"
jsonpath "$.openapi" == "3.1.0"
jsonpath "$.info.title" == "TripSplit API"
jsonpath "$.paths['/api/v1/trips'].post.operationId" == "createTrip"
jsonpath "$.components.schemas.Trip.required" includes "name"

# The page to browse it
GET {{host}}/docs
HTTP 200
[Asserts]
header "Content-Type" contains "text/html"
body contains "data-url=\"/openapi.json\""
