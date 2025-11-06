// SPDX-License-Identifier: Apache-2.0
// Copyright Pionix GmbH and Contributors to EVerest
// Copyright 2025 NXP

#include "powermeterImpl.hpp"
#include <utils/date.hpp>

namespace module {
namespace powermeter {

static types::powermeter::Powermeter sigboard_to_everest(const PowerMeter& p) {
    types::powermeter::Powermeter j;

    j.timestamp = Everest::Date::to_rfc3339(date::utc_clock::now());
    j.meter_id = "EVSE-SIG-BRD2X_POWERMETER";
    // EVSE-SIG-BRD2X does not provide phaseSeqError
    //j.phase_seq_error = p.phaseSeqError;


    // EVSE-SIG-BRD2X supports only single phase configurations  
    j.energy_Wh_import.total = p.totalWattHr;
    j.energy_Wh_import.L1 = p.wattHrL1;
    j.energy_Wh_import.L2 = 0;
    j.energy_Wh_import.L3 = 0;

    // EVSE-SIG-BRD2X supports only single phase configurations  
    types::units::Power pwr;
    pwr.total = p.wattL1 + p.wattL2 + p.wattL3;
    pwr.L1 = p.wattL1;
    pwr.L2 = 0;
    pwr.L3 = 0;
    j.power_W = pwr;

    // EVSE-SIG-BRD2X supports only single phase configurations     
    types::units::Voltage volt;
    volt.L1 = p.vrmsL1;
    volt.L2 = 0;
    volt.L3 = 0;
    j.voltage_V = volt;

    // EVSE-SIG-BRD2X supports only single phase configurations       
    types::units::Current amp;
    amp.L1 = p.irmsL1;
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

void powermeterImpl::init() {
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
