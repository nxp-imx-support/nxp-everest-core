// SPDX-License-Identifier: Apache-2.0
// Copyright Pionix GmbH and Contributors to EVerest
// Copyright 2025 NXP
#ifndef RCD_AC_RCD_IMPL_HPP
#define RCD_AC_RCD_IMPL_HPP


#include <generated/interfaces/ac_rcd/Implementation.hpp>

#include "../SigboardNXP.hpp"

namespace module {
namespace rcd {

struct Conf {};

class ac_rcdImpl : public ac_rcdImplBase {
public:
    ac_rcdImpl() = delete;
    ac_rcdImpl(Everest::ModuleAdapter* ev, const Everest::PtrContainer<SigboardNXP>& mod, Conf& config) :
        ac_rcdImplBase(ev, "rcd"), mod(mod), config(config){};

protected:
    // command handler functions (virtual)
    virtual void handle_self_test() override;
    virtual bool handle_reset() override;

private:
    const Everest::PtrContainer<SigboardNXP>& mod;
    const Conf& config;

    virtual void init() override;
    virtual void ready() override;

};

} // namespace rcd
} // namespace module

#endif // RCD_AC_RCD_IMPL_HPP
