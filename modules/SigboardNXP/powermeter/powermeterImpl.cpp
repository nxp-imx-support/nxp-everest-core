// SPDX-License-Identifier: Apache-2.0
// Copyright Pionix GmbH and Contributors to EVerest
// Copyright 2025-2026 NXP

#include "powermeterImpl.hpp"
#include <utils/date.hpp>
#include <chrono>

namespace module {
namespace powermeter {

types::powermeter::Powermeter powermeterImpl::sigboard_to_everest(const PowerMeter& p) {
    types::powermeter::Powermeter j;

    j.timestamp = Everest::Date::to_rfc3339(date::utc_clock::now());
    j.meter_id = "EVSE-SIG-BRD2X_POWERMETER";

    // EVSE-SIG-BRD2X does not provide phaseSeqError
    //j.phase_seq_error = p.phaseSeqError;

    // Per IEC 61851 the contactor is open until State C (Charging). Any
    // non-zero active power reported by the SigBoard while the relay is
    // open is metrology noise (ADC offset, sensor drift), not energy flow.
    // Zero the raw inputs so the energy integrator below adds zero and
    // downstream consumers see a clean 0 W during State B (PrepareCharging
    // / ISO 15118 handshake).
    const bool relay_open = !relay_closed.load();
    const float wattL1_in = relay_open ? 0.0f : p.wattL1;
    const float irmsL1_in = relay_open ? 0.0f : p.irmsL1;

    // The EVSE-SIG-BRD2X is a simulation board emitting unsigned
    // active-power magnitudes only. For ISO 15118-20 BPT discharge
    // demos, the operator selects a discharge EVerest config file
    // with force_discharge_meter: true, and we negate here.
    const float wattL1 = reverse_meter.load() ? -wattL1_in : wattL1_in;

    // Integrate signed active power over the elapsed interval since the
    // previous publish to maintain separate monotonic import / export
    // energy counters on the host. The PowerMeter snapshot struct from
    // the serial layer is intentionally left stateless.
    const auto now = std::chrono::steady_clock::now();
    if (last_sample_time.has_value()) {
        const auto dt_h = std::chrono::duration<double>(now - *last_sample_time).count() / 3600.0;
        if (wattL1 >= 0.0f) {
            energy_wh_import += static_cast<double>(wattL1) * dt_h;
        } else {
            energy_wh_export += static_cast<double>(-wattL1) * dt_h;
        }
    }
    last_sample_time = now;

    // EVSE-SIG-BRD2X supports only single phase configurations.
    j.energy_Wh_import.total = static_cast<float>(energy_wh_import);
    j.energy_Wh_import.L1 = static_cast<float>(energy_wh_import);
    j.energy_Wh_import.L2 = 0;
    j.energy_Wh_import.L3 = 0;

    types::units::Energy energy_export;
    energy_export.total = static_cast<float>(energy_wh_export);
    energy_export.L1 = static_cast<float>(energy_wh_export);
    energy_export.L2 = 0;
    energy_export.L3 = 0;
    j.energy_Wh_export = energy_export;

    // Active power passed through signed: negative values indicate
    // discharge (EV -> grid) under ISO 15118-20 BPT.
    // EVSE-SIG-BRD2X supports only single phase configurations
    types::units::Power pwr;
    pwr.total = wattL1 + p.wattL2 + p.wattL3;
    pwr.L1 = wattL1;
    pwr.L2 = 0;
    pwr.L3 = 0;
    j.power_W = pwr;

    // EVSE-SIG-BRD2X supports only single phase configurations
    types::units::Voltage volt;
    volt.L1 = p.vrmsL1;
    volt.L2 = 0;
    volt.L3 = 0;
    j.voltage_V = volt;

    // RMS current is unsigned by definition; reconstruct direction from
    // the sign of active power so downstream consumers (and the MQTT
    // session_info view) see negative current during BPT discharge.
    // EVSE-SIG-BRD2X supports only single phase configurations
    types::units::Current amp;
    const float i_signed = (wattL1 >= 0.0f) ? irmsL1_in : -irmsL1_in;
    amp.L1 = i_signed;
    amp.L2 = 0;
    amp.L3 = 0;
    amp.N = p.irmsN;
    j.current_A = amp;

    // EVSE-SIG-BRD2X does not provide frequency data, below is hardcoded
    types::units::Frequency freq;
    freq.L1 = 50;
    freq.L2 = 0;
    freq.L3 = 0;
    j.frequency_Hz = freq;

    return j;
}

void powermeterImpl::apply_protocol_direction(bool reverse) {
    const bool prev = reverse_meter.exchange(reverse);
    if (prev != reverse) {
        EVLOG_info << "SigboardNXP: reverse_meter -> "
                   << (reverse ? "ON  (BPT discharge, EV -> grid)"
                               : "OFF (charging, grid -> EV)");
    }
}

void powermeterImpl::init() {
    reverse_meter = mod->config.force_discharge_meter;
    if (reverse_meter) {
        EVLOG_info << "SigboardNXP: force_discharge_meter=true at boot; "
                   << "power_W and current_A negated until an ISO 15118-20 "
                   << "BPT session overrides via charging_needs, if any.";
    }

    // Track relay state so the publish path can suppress readings while
    // the contactor is open. signalRelaisState is the BSP's authoritative
    // contactor status; same signal feeds the board_support PowerOn/Off
    // events that EvseManager observes.
    mod->serial.signalRelaisState.connect(
        [this](bool relais_state) { relay_closed.store(relais_state); });

    // Reset BPT direction at the session boundary. reverse_meter is only
    // meaningful for an active ISO 15118-20 BPT discharge: the parent module's
    // iso15118_extensions.charging_needs callback drives it via
    // apply_protocol_direction(). ISO 15118-2 AC and basic IEC 61851 never emit
    // charging_needs, so once a -20 discharge latches reverse_meter true it
    // would otherwise persist into the next session and keep exporting that
    // session's energy as discharge (the EVSE-SIG-BRD2X CT is direction-
    // insensitive, so the sign is entirely software state). On unplug
    // (CP State A) the session has ended; revert to the configured boot default
    // so the next session starts in the charge direction unless an ISO 15118-20
    // BPT EV again requests discharge. State A is used rather than State B
    // because B can recur mid-session on pause/resume, which must not clear an
    // active discharge.
    mod->serial.signalCPState.connect([this](CpState cp_state) {
        if (cp_state == CpState_STATE_A) {
            const bool def = mod->config.force_discharge_meter;
            const bool prev = reverse_meter.exchange(def);
            if (prev != def) {
                EVLOG_info << "SigboardNXP: vehicle unplugged (CP State A); "
                           << "reverse_meter reset to configured default ("
                           << (def ? "discharge" : "charge") << ").";
            }
        }
    });

    mod->serial.signalPowerMeter.connect([this](const PowerMeter& p) { publish_powermeter(sigboard_to_everest(p)); });
}

void powermeterImpl::ready() {
}

types::powermeter::TransactionStartResponse
powermeterImpl::handle_start_transaction(types::powermeter::TransactionReq& value) {
    return {types::powermeter::TransactionRequestStatus::NOT_SUPPORTED,
            "EVSE-SIG-BRD2X connected powermeter does not support the start_transaction command"};
}

types::powermeter::TransactionStopResponse powermeterImpl::handle_stop_transaction(std::string& transaction_id) {
    return {types::powermeter::TransactionRequestStatus::NOT_SUPPORTED,
            {},
            {},
            "EVSE-SIG-BRD2X connected powermeter does not support the stop_transaction command"};
}

} // namespace powermeter
} // namespace module
