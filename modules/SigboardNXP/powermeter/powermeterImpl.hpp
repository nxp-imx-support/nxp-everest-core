// SPDX-License-Identifier: Apache-2.0
// Copyright Pionix GmbH and Contributors to EVerest
// Copyright 2025-2026 NXP

#ifndef POWERMETER_POWERMETER_IMPL_HPP
#define POWERMETER_POWERMETER_IMPL_HPP

#include <chrono>
#include <optional>
#include <generated/interfaces/powermeter/Implementation.hpp>

#include "../SigboardNXP.hpp"

namespace module {
namespace powermeter {

struct Conf {};

class powermeterImpl : public powermeterImplBase {
public:
    powermeterImpl() = delete;
    powermeterImpl(Everest::ModuleAdapter* ev, const Everest::PtrContainer<SigboardNXP>& mod, Conf& config) :
        powermeterImplBase(ev, "powermeter"), mod(mod), config(config){};

protected:
    // command handler functions (virtual)
    virtual types::powermeter::TransactionStartResponse
    handle_start_transaction(types::powermeter::TransactionReq& value) override;
    virtual types::powermeter::TransactionStopResponse handle_stop_transaction(std::string& transaction_id) override;

private:
    const Everest::PtrContainer<SigboardNXP>& mod;
    const Conf& config;

    virtual void init() override;
    virtual void ready() override;

    // Energy accumulators in Wh. Kept on the host side rather than in the
    // PowerMeter snapshot struct because they are stateful and direction-
    // dependent (import vs export). Updated on every PowerMeter signal from
    // the serial layer by integrating signed instantaneous active power
    // (p.wattL1) over the elapsed wall-clock interval since the previous
    // sample.

    double energy_wh_import{0.0};
    double energy_wh_export{0.0};
    std::optional<std::chrono::steady_clock::time_point> last_sample_time;

    // Direction flag, latched at init() from mod->config.force_discharge_meter.
    // Workaround for the EVSE-SIG-BRD2X simulation emitting unsigned
    // active-power magnitudes only. Plain bool -- set once at boot,
    // never modified at runtime.
    std::atomic<bool> reverse_meter{false};

    types::powermeter::Powermeter sigboard_to_everest(const PowerMeter& p);
};

} // namespace powermeter
} // namespace module

#endif // POWERMETER_POWERMETER_IMPL_HPP
