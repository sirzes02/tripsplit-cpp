#pragma once

#include <memory>
#include <string>
#include <utility>
#include <vector>

#include <drogon/HttpAppFramework.h>

#include "api/openapi/Operation.h"

namespace tripsplit::app {

// The one place controllers are registered: each one is registered with Drogon and its documentation() goes into the
// OpenAPI document in the same step, so a controller cannot be served without being documented (docs/adr/0014).
//   ApiControllers controllers;
//   controllers.add<trips::TripsController>(dependencies.tripUseCases(), dependencies.idempotentRequests());
//   ...
//   const auto problems = controllers.addDocs();
class ApiControllers {
public:
    template <api::openapi::DocumentedController Controller, typename... Args> void add(Args&&... args) {
        drogon::app().registerController(std::make_shared<Controller>(std::forward<Args>(args)...));
        tags_.push_back(Controller::documentation());
    }

    // Registers docs::DocsController with the document of every controller added before it, then checks the document
    // against the routes Drogon registered. Returns what is wrong, one message each; the server must not start
    // unless it is empty. Call it last.
    [[nodiscard]] std::vector<std::string> addDocs();

private:
    std::vector<api::openapi::Tag> tags_;
};

} // namespace tripsplit::app
