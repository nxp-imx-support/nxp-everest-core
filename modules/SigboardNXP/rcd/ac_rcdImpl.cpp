// SPDX-License-Identifier: Apache-2.0
// Copyright Pionix GmbH and Contributors to EVerest
// Copyright 2025 NXP

#include "ac_rcdImpl.hpp"

namespace module {
namespace rcd {

void ac_rcdImpl::init() {
}

void ac_rcdImpl::ready() {
}

void ac_rcdImpl::handle_self_test() {
    // EVSE-SIG-BRD2X does not support handle_self_test
}

bool ac_rcdImpl::handle_reset() {
    // EVSE-SIG-BRD2X does not support handle_reset
    return true;
}

} // namespace rcd
} // namespace module
