#include "AnnotationSites.h"

#include <llvm/IR/InstIterator.h>
#include <llvm/IR/Instructions.h>
#include <llvm/IR/Module.h>

namespace pallas::instrumentation {
llvm::Expected<std::vector<AnnotationSite>>
findAnnotationSites(llvm::ArrayRef<irspec::AnnotationBlock> blocks) {
    std::vector<AnnotationSite> sites;
    std::vector<AnnotationSite> postconditions;

    for (const auto &block : blocks) {
        auto &function = *block.function;
        if (function.isDeclaration() || block.clauses.empty()) {
            continue;
        }

        if (function.hasPersonalityFn() ||
            function.hasFnAttribute(llvm::Attribute::Naked)) {
            return llvm::createStringError(llvm::inconvertibleErrorCode(),
                                           "Unsupported annotation function @" +
                                               function.getName());
        }

        for (const auto &clause : block.clauses) {
            if (clause.kind == irspec::ClauseKind::Ensures) {
                for (auto &instruction : llvm::instructions(function)) {
                    if (llvm::isa<llvm::ReturnInst>(instruction)) {
                        postconditions.push_back(
                            {&block, &clause, &instruction});
                    }
                }
                continue;
            }

            llvm::Instruction *before = block.instruction;
            if (clause.kind == irspec::ClauseKind::Requires ||
                (before && llvm::isa<llvm::PHINode>(before))) {
                auto &entry =
                    before ? *before->getParent() : function.getEntryBlock();
                auto first = entry.getFirstInsertionPt();
                before = first == entry.end() ? nullptr : &*first;
            }

            if (!before) {
                return llvm::createStringError(
                    llvm::inconvertibleErrorCode(),
                    "Unsupported trace insertion point in @" +
                        function.getName());
            }
            sites.push_back({&block, &clause, before});
        }
    }

    // Exit traces follow assertions at the same return.
    sites.insert(sites.end(), postconditions.begin(), postconditions.end());
    for (const auto &site : sites) {
        auto *tailCall = site.before->getParent()->getTerminatingMustTailCall();
        if (tailCall && tailCall->comesBefore(site.before)) {
            return llvm::createStringError(
                llvm::inconvertibleErrorCode(),
                "Cannot insert an annotation after a musttail call");
        }
    }

    return sites;
}
}
