// SPDX-License-Identifier: Apache-2.0
// Copyright Pionix GmbH and Contributors to EVerest
// Copyright 2025-2026 NXP

#include "SigboardNXP.hpp"
#include <fmt/core.h>
#include "powermeter/powermeterImpl.hpp"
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

    // BPT direction tracking via ISO 15118-20 protocol layer.
    //
    // Subscribes to the iso15118_extensions.charging_needs event published
    // by Evse15118D20 when the EV's BPT_Scheduled_AC_CLReqControlMode is
    // processed. The EV's EVTargetEnergyRequest is signed by ISO 15118-20
    // spec: positive means EV intends to charge, negative means EV intends
    // to discharge into the grid. Maps directly to the sigboard's
    // reverse_meter atomic.
    //
    // A 100 Wh deadband prevents flapping near zero target. Realistically
    // the EV's session-level target is far from zero, but the deadband
    // provides safety against transition states between sessions.
    //
    // Note: this signal only fires for ISO 15118-20 sessions where the EV
    // provides V2X charging parameters (typically BPT scheduled/dynamic
    // mode). For ISO 15118-2 EIM AC or basic IEC 61851-1 sessions, no
    // charging_needs event fires; reverse_meter stays at the boot default
    // (force_discharge_meter), which is correct for charge-only sessions.
    if (!r_iso15118_extensions.empty()) {
        auto* pm = dynamic_cast<powermeter::powermeterImpl*>(p_powermeter.get());
        if (pm == nullptr) {
            EVLOG_warning << "SigboardNXP: powermeter impl downcast failed; "
                          << "BPT auto-direction tracking disabled.";
        } else {
            r_iso15118_extensions[0]->subscribe_charging_needs(
                [pm](types::iso15118::ChargingNeeds needs) {
                    if (!needs.v2x_charging_parameters.has_value()) {
                        return;
                    }
                    const auto& v2x = needs.v2x_charging_parameters.value();
                    if (!v2x.ev_target_energy_request.has_value()) {
                        return;
                    }
                    const double e = v2x.ev_target_energy_request.value();
                    if (e < 0.0) {
                        pm->apply_protocol_direction(true);
                    } else if (e > 0.0) {
                         pm->apply_protocol_direction(false);
                    }
                });
            EVLOG_info << "SigboardNXP: BPT auto-direction tracking active "
                       << "(driven by iso15118_extensions.charging_needs."
                       << "v2x_charging_parameters.ev_target_energy_request).";
        }
    } else {
        EVLOG_info << "SigboardNXP: no iso15118_extensions connected; "
                   << "reverse_meter follows force_discharge_meter only.";
    }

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
