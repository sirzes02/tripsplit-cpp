#include "support/SchemaCheck.h"

#include <drogon/drogon_test.h>
#include <json/value.h>

#include "api/openapi/Schema.h"

namespace {

using tripsplit::api::openapi::Schema;
using tripsplit::testsupport::schemaProblems;

Json::Value balanceSchema() {
    return Schema::object("A balance")
        .property("settled", Schema::boolean("Whether nothing is owed"))
        .property("share", Schema::number("Fraction of the total"))
        .property("totals", Schema::map(Schema::integer("Cents"), "Totals by currency"))
        .json();
}

} // namespace

DROGON_TEST(SchemaCheckAcceptsBooleansNumbersAndMapValues) {
    Json::Value balance;
    balance["settled"] = true;
    balance["share"] = 0.25;
    balance["totals"]["COP"] = 120000;
    balance["totals"]["USD"] = 50;

    CHECK(schemaProblems(balanceSchema(), balance).empty());
}

DROGON_TEST(SchemaCheckRejectsWrongBooleansNumbersAndMapValues) {
    Json::Value balance;
    balance["settled"] = "yes";
    balance["share"] = true;
    balance["totals"]["COP"] = "120000";

    CHECK(schemaProblems(balanceSchema(), balance).size() == 3);
}
