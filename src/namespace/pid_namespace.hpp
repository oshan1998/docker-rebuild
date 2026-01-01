#pragma once

#include "namespace_base.hpp"
#include <sys/types.h>
#include <sched.h>

// Linux namespace constants (not available on macOS)
#ifndef CLONE_NEWPID
#define CLONE_NEWPID 0x20000000
#endif

namespace docker_rebuild::namespace_ {
    class PidNamespace : public NamespaceBase{
        public:
            PidNamespace() = default;
            ~PidNamespace() override = default;

            bool create() override;
            bool enter(pid_t pid) override;
            std::string getType() const override;
            int getFlags() const override;
            
    };
}