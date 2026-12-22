#include "pallas/rv/instrumentation/Instrumentation.h"

#include "AnnotationSites.h"
#include "ContractCheck.h"
#include "Predicate.h"

#include <llvm/ADT/SmallPtrSet.h>
#include <llvm/IR/InstIterator.h>
#include <llvm/IR/IntrinsicInst.h>
#include <llvm/IR/Module.h>

namespace {

void removeBlock(const pallas::irspec::AnnotationBlock &block) {
    auto name = pallas::irspec::blockName(block.kind);
    if (block.instruction) {
        block.instruction->setMetadata(name, nullptr);
    } else {
        block.function->setMetadata(name, nullptr);
    }
}

template <typename Callable> void clearEffects(Callable &callable) {
    for (auto kind : {llvm::Attribute::Memory, llvm::Attribute::NoSync,
                      llvm::Attribute::NoFree, llvm::Attribute::WillReturn,
                      llvm::Attribute::Speculatable}) {
        callable.removeFnAttr(kind);
    }
}

void invalidateEffects(llvm::Module &module) {
    for (auto &function : module) {
        if (function.isDeclaration()) {
            continue;
        }

        clearEffects(function);
        for (auto &instruction : llvm::instructions(function)) {
            auto *call = llvm::dyn_cast<llvm::CallBase>(&instruction);
            if (call && !llvm::isa<llvm::IntrinsicInst>(call)) {
                clearEffects(*call);
            }
        }
    }
}

}

llvm::Expected<bool> pallas::instrumentation::instrumentAnnotations(
    llvm::Module &module,
    llvm::MutableArrayRef<irspec::AnnotationBlock> blocks) {
    auto sites = findAnnotationSites(blocks);
    if (!sites) {
        return sites.takeError();
    }

    if (sites->empty()) {
        return false;
    }

    if (auto error = preparePredicates(*sites)) {
        return error;
    }

    // Check preconditions before reading any old values.
    for (auto &site : *sites) {
        if (site.clause->kind == irspec::ClauseKind::Requires) {
            site.before =
                &*site.block->function->getEntryBlock().getFirstInsertionPt();
        }
    }

    llvm::SmallPtrSet<const irspec::AnnotationBlock *, 8> consumed;
    for (const auto &site : *sites) {
        emitCheck(site);
        consumed.insert(site.block);
    }

    for (const auto *block : consumed) {
        removeBlock(*block);
    }

    invalidateEffects(module);
    return true;
}
