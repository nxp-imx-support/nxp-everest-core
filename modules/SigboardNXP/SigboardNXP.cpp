// SPDX-License-Identifier: Apache-2.0
// Copyright Pionix GmbH and Contributors to EVerest
// Copyright 2025 NXP
#include "SigboardNXP.hpp"
#include <fmt/core.h>
#include <utils/date.hpp>

namespace module {

void SigboardNXP::init() {

    // initialize serial driver
    if (!serial.openDevice(config.serial_port.c_str(), config.baud_rate)) {
        EVLOG_error << "Could not open serial port " << config.serial_port << " with baud rate " << config.baud_rate;
        return;
    }

    serial.debugMode(config.debug);
    serial.checkMeterConfig(config.meter_present);

    invoke_init(*p_powermeter);
    invoke_init(*p_board_support);
    invoke_init(*p_rcd);
}

void SigboardNXP::ready() {
    serial.run();

    invoke_ready(*p_powermeter);
    invoke_ready(*p_board_support);
    invoke_ready(*p_rcd);

    serial.signalErrorFlags.connect([this](ErrorFlags e) { error_handling(e); });
    
    if (not serial.is_open()) {
        auto err = p_board_support->error_factory->create_error("evse_board_support/CommunicationFault", "",
                                                                "Could not open serial port.");
        p_board_support->raise_error(err);
    }
}

void SigboardNXP::clear_errors_on_unplug() {
    // EVSE-SIG-BRD2X does not provide error data
}

void SigboardNXP::error_handling(ErrorFlags e) {
    // EVSE-SIG-BRD2X does not provide error data
    last_error_flags = e;
}

} // namespace module
