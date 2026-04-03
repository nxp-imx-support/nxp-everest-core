// SPDX-License-Identifier: Apache-2.0
// Copyright Pionix GmbH and Contributors to EVerest
// Copyright 2025 NXP

#include "evse_board_supportImpl.hpp"

namespace module {
namespace board_support {

static types::board_support_common::BspEvent cast_event_type(CpState cp_state) {
    types::board_support_common::BspEvent event;
    switch (cp_state) {
    case CpState_STATE_A:
        event.event = types::board_support_common::Event::A;
        break;
    case CpState_STATE_B:
        event.event = types::board_support_common::Event::B;
        break;
    case CpState_STATE_C:
        event.event = types::board_support_common::Event::C;
        break;
    case CpState_STATE_D:
        event.event = types::board_support_common::Event::D;
        break;
    case CpState_STATE_E:
        event.event = types::board_support_common::Event::E;
        break;
    case CpState_STATE_F:
        event.event = types::board_support_common::Event::F;
        break;
    }
    return event;
}

static types::board_support_common::BspEvent cast_event_type(bool relais_state) {
    types::board_support_common::BspEvent event;
    if (relais_state) {
        event.event = types::board_support_common::Event::PowerOn;
    } else {
        event.event = types::board_support_common::Event::PowerOff;
    }
    return event;
}

static types::board_support_common::ProximityPilot cast_pp_type(PpState pp_state) {
    types::board_support_common::ProximityPilot pp;
    switch (pp_state) {
    case PpState_STATE_13A:
        pp.ampacity = types::board_support_common::Ampacity::A_13;
        break;
    case PpState_STATE_20A:
        pp.ampacity = types::board_support_common::Ampacity::A_20;
        break;
    case PpState_STATE_32A:
        pp.ampacity = types::board_support_common::Ampacity::A_32;
        break;
    case PpState_STATE_70A:
        pp.ampacity = types::board_support_common::Ampacity::A_63_3ph_70_1ph;
        break;
    case PpState_STATE_FAULT:
        pp.ampacity = types::board_support_common::Ampacity::None;
        break;
    case PpState_STATE_NC:
        pp.ampacity = types::board_support_common::Ampacity::None;
        break;
    }
    return pp;
}


void evse_board_supportImpl::init() {

    std::lock_guard<std::mutex> lock(capsMutex);

    caps.min_current_A_import = 6;
    caps.max_current_A_import = 32;
    caps.min_phase_count_import = 1;
    caps.max_phase_count_import = 3;
    caps.supports_changing_phases_during_charging = false;
    caps.connector_type = types::evse_board_support::Connector_type::IEC62196Type2Cable;

    caps.min_current_A_export = 6;
    caps.max_current_A_export = 16;
    caps.min_phase_count_export = 1;
    caps.max_phase_count_export = 3;
    caps.supports_changing_phases_during_charging = false;

    caps.min_current_A_import =
        (mod->config.caps_min_current_A >= 0 ? mod->config.caps_min_current_A : caps.min_current_A_import);
    caps.max_current_A_import =
        (mod->config.caps_max_current_A >= 0 ? mod->config.caps_max_current_A : caps.max_current_A_import);
    caps.min_phase_count_import = caps.min_phase_count_import;
    caps.max_phase_count_import = caps.max_phase_count_import;

    caps.min_current_A_export =
        (mod->config.caps_min_current_A >= 0 ? mod->config.caps_min_current_A : caps.min_current_A_export);
    caps.max_current_A_export =
        (mod->config.caps_max_current_A >= 0 ? mod->config.caps_max_current_A : caps.max_current_A_export);
    caps.min_phase_count_export = caps.min_phase_count_export;
    caps.max_phase_count_export = caps.max_phase_count_export;

    caps.supports_changing_phases_during_charging = caps.supports_changing_phases_during_charging;

    mod->serial.signalCPState.connect([this](CpState cp_state) {
        if (cp_state not_eq last_cp_state) {
            auto event_cp_state = cast_event_type(cp_state);
            EVLOG_info << "CP state changed: "
                       << types::board_support_common::event_to_string(cast_event_type(last_cp_state).event) << " -> "
                       << types::board_support_common::event_to_string(event_cp_state.event);
            if (enabled) {
                publish_event(event_cp_state);
            }

            if (cp_state == CpState_STATE_A) {
                mod->clear_errors_on_unplug();
            }
            last_cp_state = cp_state;
        }
    });


    mod->serial.signalRelaisState.connect([this](bool relais_state) {
        if (last_relais_state not_eq relais_state) {
            EVLOG_info << "Relay state changed: "
                << last_relais_state << " -> "
                << relais_state;
            publish_event(cast_event_type(relais_state));
            last_relais_state = relais_state;
        }
    });

     mod->serial.signalPPState.connect([this](PpState pp_state) {
        last_pp = cast_pp_type(pp_state);
        publish_ac_pp_ampacity(last_pp);
    });

    // EVSE-SIG-BRD2X does not support the keep alive messaging protocol scheme
    // Therefore, there is no signal for this behaviour here

    caps_received = true;
 
}

void evse_board_supportImpl::ready() {
    wait_for_caps();
    publish_capabilities(caps);
    EVLOG_info << "Export Current "
    << caps.min_current_A_export << " -> "
    << caps.max_current_A_export;

    EVLOG_info << "Import Current "
    << caps.min_current_A_import << " -> "
    << caps.max_current_A_import;
}

void evse_board_supportImpl::wait_for_caps() {
    // Wait for caps to be received at least once
    int i;
    for (i = 0; i < 50; i++) {
        if (caps_received)
            break;
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    if (i == 50) {
        EVLOG_error << "Did not receive hardware capabilities from EVSE-SIG-BRD2X hardware, using defaults.";
    }
}

void evse_board_supportImpl::handle_pwm_on(double& value) {
    EVLOG_info << "PWM_ON: PWM Value is" << value;
    mod->serial.setPWM(value * 10);
}


// -----------------------------------------------------------//
// function_renamed to cp_state_X1
// void evse_board_supportImpl::handle_pwm_off() {
//     EVLOG_info << "PWM_OFF: PWM Value is" << 1000;
//     mod->serial.setPWM(1000);
// }

// function_renamed to cp_state_F
// void evse_board_supportImpl::handle_pwm_F() {
//     mod->serial.setPWM(0);
// }
void evse_board_supportImpl::handle_cp_state_X1()
{
    EVLOG_info << "PWM_OFF: PWM Value is" << 1000;
    mod->serial.setPWM(1000);
}

void evse_board_supportImpl::handle_cp_state_F()
{
    mod->serial.setPWM(0);
}

void evse_board_supportImpl::handle_cp_state_E()
{
    // from YetiDriver
    EVLOG_warning << "Command cp_state_E is not supported. Ignoring command.";
}

// ----------------------------------------------------------//

void evse_board_supportImpl::handle_allow_power_on(types::evse_board_support::PowerOnOff& value) {
    mod->serial.allowPowerOn(value.allow_power_on);
}

/*types::board_support_common::ProximityPilot evse_board_supportImpl::handle_ac_read_pp_ampacity() {
    // FIXME: read PP ampacity from EVSE-SIG-BRD2X, report back maximum current the meter can report for now (32A)
    // Yeti uses Type 2 connectors, while EVSE-SIG-BRD2X is designed to work with Type 1; 
    // Take care when advertising ampacity
    std::lock_guard<std::mutex> lock(capsMutex);
    return last_pp;
}*/

void evse_board_supportImpl::handle_ac_set_overcurrent_limit_A(double& value) {
    // EVSE-SIG-BRD2X does not support ac_set_overcurrent_limit_A
}

void evse_board_supportImpl::handle_ac_switch_three_phases_while_charging(bool& value) {
    // EVSE-SIG-BRD2X does not support ac_switch_three_phases_while_charging 
}

// Function has been removed
// void evse_board_supportImpl::handle_evse_replug(int& value) {
//     // EVSE-SIG-BRD2X does not support evse_replug 
// }

void evse_board_supportImpl::handle_enable(bool& value) {
    enabled = true;
    // Publish CP state once on enable
    publish_event(cast_event_type(last_cp_state));
}

} // namespace board_support
} // namespace module
