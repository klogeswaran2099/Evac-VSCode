// =============================================================================
// EVAC-SIM: Core Error Handling Implementation
// =============================================================================

#include "core/errors.hpp"
#include <iostream>
#include <sstream>

namespace evacsim {
namespace errors {

// Global error handler (default: stderr)
static ErrorCollector g_error_collector;

IErrorHandler* get_global_handler() {
    return &g_error_collector;
}

void handle_error(const ErrorContext& ctx) {
    g_error_collector.handle(ctx);

    // Also print to stderr for visibility
    std::cerr << ctx.to_string() << std::endl;
}

void handle_error_and_throw(const ErrorContext& ctx) {
    handle_error(ctx);
    if (ctx.is_fatal() || ctx.is_error()) {
        throw EvacsimError(ctx);
    }
}

}  // namespace errors
}  // namespace evacsim
