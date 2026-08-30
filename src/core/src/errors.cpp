// =============================================================================
// EVAC-SIM: Error Handling Implementation
// =============================================================================

#include "core/errors.hpp"

namespace evacsim {
namespace errors {

void handle_error_and_throw(const ErrorContext& ctx) {
    throw EvacsimError(ctx);
}

}  // namespace errors
}  // namespace evacsim
