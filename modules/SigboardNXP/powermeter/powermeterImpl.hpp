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

    // Runtime sign control. Called by the parent SigboardNXP module from
    // its iso15118_extensions.charging_needs subscription callback when
    // BPT direction is determined at the protocol layer (sign of
    // EVTargetEnergyRequest). Threadsafe via the atomic store.
    void apply_protocol_direction(bool reverse);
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
    // EVSE-SIG-BRD2X CT is direction-insensitive, so the sign must come
    // from either (a) the boot config (force_discharge_meter), or
    // (b) protocol state via apply_protocol_direction() from the parent
    // SigboardNXP module's iso15118_extensions charging_needs subscription.
    // std::atomic so the iso15118 callback thread and the serial publish
    // thread can both touch it without a lock.
    std::atomic<bool> reverse_meter{false};

    // Mirror of the contactor/relay state, kept in sync with
    // signalRelaisState from the serial layer. sigboard_to_everest()
    // zeros wattL1 and irmsL1 while this is false so that no
    // energy/power is reported during State B (relay open), matching
    // the IEC 61851 contract of no energy transfer before State C.
    // Atomic because it is updated from the serial signal callback and
    // read from the powermeter publish callback.
    std::atomic<bool> relay_closed{false};

    types::powermeter::Powermeter sigboard_to_everest(const PowerMeter& p);
};

} // namespace powermeter
} // namespace module

#endif // POWERMETER_POWERMETER_IMPL_HPP
