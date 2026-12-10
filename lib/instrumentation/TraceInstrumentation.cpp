#include "pallas/rv/instrumentation/TraceInstrumentation.h"

#include "AnnotationSites.h"

#include <llvm/ADT/SmallPtrSet.h>
#include <llvm/IR/IRBuilder.h>
#include <llvm/IR/InstIterator.h>
#include <llvm/IR/IntrinsicInst.h>
#include <llvm/IR/Module.h>

namespace {
void emitTrace(const pallas::instrumentation::AnnotationSite &site,
               llvm::FunctionCallee trace) {
    auto location = pallas::irspec::readSourceLocation(*site.clause)
                        .value_or(pallas::irspec::SourceLocation{});
    llvm::IRBuilder<> builder(site.before);

    builder.CreateCall(
        trace,
        {
            builder.CreateGlobalStringPtr(
                pallas::irspec::clauseName(site.clause->kind)),
            builder.CreateGlobalStringPtr(site.block->function->getName()),
            builder.CreateGlobalStringPtr(location.file),
            builder.getInt32(location.line),
            builder.getInt32(location.column),
        });
}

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

llvm::Expected<bool> pallas::instrumentation::insertTraces(
    llvm::Module &module, llvm::ArrayRef<irspec::AnnotationBlock> blocks) {
    auto sites = findAnnotationSites(blocks);
    if (!sites) {
        return sites.takeError();
    }
    if (sites->empty()) {
        return false;
    }

    llvm::IRBuilder<> builder(module.getContext());
    auto trace = module.getOrInsertFunction(
        "pallas_rv_trace", builder.getVoidTy(), builder.getPtrTy(),
        builder.getPtrTy(), builder.getPtrTy(), builder.getInt32Ty(),
        builder.getInt32Ty());

    llvm::SmallPtrSet<const irspec::AnnotationBlock *, 8> consumed;
    for (const auto &site : *sites) {
        emitTrace(site, trace);
        consumed.insert(site.block);
    }

    for (const auto *block : consumed) {
        removeBlock(*block);
    }

    invalidateEffects(module);
    return true;
}
