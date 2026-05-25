// SPDX-License-Identifier: Apache-2.0
// Copyright Pionix GmbH and Contributors to EVerest
// Copyright 2025-2026 NXP

#ifndef SIGBOARD_NXP_HPP
#define SIGBOARD_NXP_HPP

#include "ld-ev.hpp"

// headers for provided interface implementations
#include <generated/interfaces/ac_rcd/Implementation.hpp>
#include <generated/interfaces/evse_board_support/Implementation.hpp>
#include <generated/interfaces/powermeter/Implementation.hpp>
#include <generated/interfaces/iso15118_extensions/Interface.hpp>

#include "sigboard_comms/evSerial.h"

namespace module {

struct Conf {
    std::string serial_port;
    int baud_rate;
    bool meter_present;
    int caps_min_current_A;
    int caps_max_current_A;
    bool debug;
    bool force_discharge_meter;
};

class SigboardNXP : public Everest::ModuleBase {
public:
    SigboardNXP() = delete;
    SigboardNXP(const ModuleInfo& info, Everest::TelemetryProvider& telemetry,
                std::unique_ptr<powermeterImplBase> p_powermeter,
                std::unique_ptr<evse_board_supportImplBase> p_board_support, std::unique_ptr<ac_rcdImplBase> p_rcd,
		std::vector<std::unique_ptr<iso15118_extensionsIntf>> r_iso15118_extensions,
                Conf& config) :
        ModuleBase(info),
        telemetry(telemetry),
        p_powermeter(std::move(p_powermeter)),
        p_board_support(std::move(p_board_support)),
        p_rcd(std::move(p_rcd)),
	r_iso15118_extensions(std::move(r_iso15118_extensions)),
        config(config){};

    Everest::TelemetryProvider& telemetry;
    const std::unique_ptr<powermeterImplBase> p_powermeter;
    const std::unique_ptr<evse_board_supportImplBase> p_board_support;
    const std::unique_ptr<ac_rcdImplBase> p_rcd;
    // Optional (max 1). Used to follow BPT direction from the protocol
    // stack via charging_needs.v2x_charging_parameters.ev_target_energy_request;
    // if empty, force_discharge_meter alone drives meter sign.
    const std::vector<std::unique_ptr<iso15118_extensionsIntf>> r_iso15118_extensions;
    const Conf& config;

    evSerial serial;
    void clear_errors_on_unplug();

protected:

private:
    friend class LdEverest;
    void init();
    void ready();

    void error_handling(ErrorFlags e);
    ErrorFlags last_error_flags;
};

Everest::json power_meter_data_to_json(const PowerMeter& p);
std::string error_type_to_string(ErrorFlags s);


} // namespace module

#endif // SIGBOARD_NXP_HPP
