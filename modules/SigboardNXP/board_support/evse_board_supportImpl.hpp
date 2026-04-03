// SPDX-License-Identifier: Apache-2.0
// Copyright Pionix GmbH and Contributors to EVerest
// Copyright 2025 NXP
#ifndef BOARD_SUPPORT_EVSE_BOARD_SUPPORT_IMPL_HPP
#define BOARD_SUPPORT_EVSE_BOARD_SUPPORT_IMPL_HPP


#include <generated/interfaces/evse_board_support/Implementation.hpp>

#include "../SigboardNXP.hpp"

namespace module {
namespace board_support {

struct Conf {};

class evse_board_supportImpl : public evse_board_supportImplBase {
public:
    evse_board_supportImpl() = delete;
    evse_board_supportImpl(Everest::ModuleAdapter* ev, const Everest::PtrContainer<SigboardNXP>& mod, Conf& config) :
        evse_board_supportImplBase(ev, "board_support"), mod(mod), config(config){};

protected:
    // command handler functions (virtual)
    virtual void handle_enable(bool& value) override;
    virtual void handle_pwm_on(double& value) override;
    //virtual void handle_pwm_off() override;
    //virtual void handle_pwm_F() override;
    virtual void handle_cp_state_X1() override;
    virtual void handle_cp_state_F() override;
    virtual void handle_cp_state_E() override;
    virtual void handle_allow_power_on(types::evse_board_support::PowerOnOff& value) override;
    virtual void handle_ac_switch_three_phases_while_charging(bool& value) override;
    //virtual void handle_evse_replug(int& value) override;
    //virtual types::board_support_common::ProximityPilot handle_ac_read_pp_ampacity() override;
    virtual void handle_ac_set_overcurrent_limit_A(double& value) override;

private:
    const Everest::PtrContainer<SigboardNXP>& mod;
    const Conf& config;

    virtual void init() override;
    virtual void ready() override;

    types::evse_board_support::HardwareCapabilities caps;
    std::atomic_bool caps_received{false};
    std::mutex capsMutex;
    CpState last_cp_state{CpState::CpState_STATE_F};
    bool last_relais_state{false};
    types::board_support_common::ProximityPilot last_pp{types::board_support_common::Ampacity::None};
    void wait_for_caps();
    std::atomic_bool enabled{false};
};

} // namespace board_support
} // namespace module

#endif // BOARD_SUPPORT_EVSE_BOARD_SUPPORT_IMPL_HPP
