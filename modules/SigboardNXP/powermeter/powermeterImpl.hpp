// SPDX-License-Identifier: Apache-2.0
// Copyright Pionix GmbH and Contributors to EVerest
// Copyright 2025 NXP

#ifndef POWERMETER_POWERMETER_IMPL_HPP
#define POWERMETER_POWERMETER_IMPL_HPP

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

};

} // namespace powermeter
} // namespace module

#endif // POWERMETER_POWERMETER_IMPL_HPP
