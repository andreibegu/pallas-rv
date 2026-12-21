#include "pallas/rv/irspec/SpecMetadata.h"

#include <llvm/ADT/StringSwitch.h>
#include <llvm/IR/Constants.h>
#include <llvm/IR/DebugInfoMetadata.h>
#include <llvm/IR/InstIterator.h>
#include <llvm/IR/Instructions.h>
#include <llvm/IR/IntrinsicInst.h>
#include <llvm/IR/Module.h>

#include <optional>

using namespace pallas::irspec;

namespace {

llvm::StringRef getTag(const llvm::MDNode &node) {
    if (node.getNumOperands() == 0) {
        return {};
    }

    auto *tag = llvm::dyn_cast_or_null<llvm::MDString>(node.getOperand(0));
    return tag ? tag->getString() : llvm::StringRef{};
}

std::optional<ClauseKind> parseClauseKind(BlockKind block,
                                          llvm::StringRef tag) {
    if (block == BlockKind::Statements) {
        if (tag == "pallas.assert") {
            return ClauseKind::Assert;
        }
        return std::nullopt;
    }

    return llvm::StringSwitch<std::optional<ClauseKind>>(tag)
        .Case("pallas.requires", ClauseKind::Requires)
        .Case("pallas.ensures", ClauseKind::Ensures)
        .Default(std::nullopt);
}

SourceLocation readSourceLocation(const llvm::MDNode &clause) {
    if (clause.getNumOperands() <= 1) {
        return {};
    }

    auto *node = llvm::dyn_cast_or_null<llvm::MDNode>(clause.getOperand(1));
    if (!node || node->getNumOperands() != 6 ||
        getTag(*node) != "pallas.srcLoc") {
        return {};
    }

    auto *file = llvm::dyn_cast_or_null<llvm::DIFile>(node->getOperand(5));
    auto *line = llvm::mdconst::dyn_extract_or_null<llvm::ConstantInt>(
        node->getOperand(1));
    auto *column = llvm::mdconst::dyn_extract_or_null<llvm::ConstantInt>(
        node->getOperand(2));
    if (!file || !line || !column || line->getValue().getActiveBits() > 32 ||
        column->getValue().getActiveBits() > 32) {
        return {};
    }

    return SourceLocation{file->getFilename().str(),
                          static_cast<unsigned>(line->getZExtValue()),
                          static_cast<unsigned>(column->getZExtValue())};
}

llvm::Value *resolveArgument(llvm::Function &function,
                             const llvm::DILocalVariable &source,
                             llvm::Type *type, ClauseKind kind) {
    if (kind == ClauseKind::Assert) {
        for (auto &instruction : llvm::instructions(function)) {
            auto *decl = llvm::dyn_cast<llvm::DbgDeclareInst>(&instruction);
            if (!decl || decl->getVariable() != &source) {
                continue;
            }

            auto *slot =
                llvm::dyn_cast_or_null<llvm::AllocaInst>(decl->getAddress());
            return slot && slot->getAllocatedType() == type ? slot : nullptr;
        }
    }

    if (!source.isParameter() || source.getArg() > function.arg_size()) {
        return nullptr;
    }

    auto *arg = function.getArg(source.getArg() - 1);
    return arg->getType() == type ? arg : nullptr;
}

llvm::Error readPredicate(Clause &clause, const llvm::MDNode &node,
                          llvm::Function &function) {
    auto invalid = [&] {
        return llvm::createStringError(llvm::inconvertibleErrorCode(),
                                       "Unsupported predicate arguments in @" +
                                           function.getName());
    };

    if (node.getNumOperands() < 6) {
        return invalid();
    }

    auto *wrapper =
        llvm::mdconst::dyn_extract_or_null<llvm::Function>(node.getOperand(2));
    auto *mapping = llvm::dyn_cast_or_null<llvm::MDNode>(node.getOperand(5));
    if (!wrapper || wrapper->isDeclaration() ||
        !wrapper->getReturnType()->isIntegerTy(1) || !mapping ||
        mapping->getNumOperands() != wrapper->arg_size()) {
        return invalid();
    }

    clause.predicate = wrapper;
    clause.arguments.resize(wrapper->arg_size());
    for (const auto &operand : mapping->operands()) {
        auto *pair = llvm::dyn_cast_or_null<llvm::MDNode>(operand);
        if (!pair || pair->getNumOperands() != 2) {
            return invalid();
        }

        auto *source =
            llvm::dyn_cast_or_null<llvm::DILocalVariable>(pair->getOperand(0));
        auto *target =
            llvm::dyn_cast_or_null<llvm::DILocalVariable>(pair->getOperand(1));
        if (!source || !target || !target->isParameter() ||
            target->getArg() > wrapper->arg_size()) {
            return invalid();
        }

        unsigned index = target->getArg() - 1;
        auto *arg = resolveArgument(
            function, *source, wrapper->getArg(index)->getType(), clause.kind);
        if (!arg || clause.arguments[index]) {
            return invalid();
        }

        clause.arguments[index] = arg;
    }

    return llvm::Error::success();
}

llvm::Expected<AnnotationBlock> readBlock(BlockKind kind,
                                          const llvm::MDNode &metadata,
                                          llvm::Function &function,
                                          llvm::Instruction *instruction) {
    const unsigned firstClause = kind == BlockKind::FunctionContract ? 5 : 1;
    if (metadata.getNumOperands() < firstClause) {
        return llvm::createStringError(llvm::inconvertibleErrorCode(),
                                       "Malformed annotation block in @" +
                                           function.getName());
    }

    AnnotationBlock block{kind, &function, instruction, {}};

    for (unsigned index = firstClause; index < metadata.getNumOperands();
         ++index) {
        auto *node =
            llvm::dyn_cast_or_null<llvm::MDNode>(metadata.getOperand(index));
        auto clause =
            node ? parseClauseKind(kind, getTag(*node)) : std::nullopt;

        if (!clause) {
            return llvm::createStringError(
                llvm::inconvertibleErrorCode(),
                "Unsupported annotation clause in @" + function.getName());
        }

        Clause parsed{*clause, readSourceLocation(*node)};
        if (auto error = readPredicate(parsed, *node, function)) {
            return error;
        }

        block.clauses.push_back(std::move(parsed));
    }

    return block;
}

}

bool pallas::irspec::isResult(const llvm::Function &function) {
    auto *node = function.getMetadata("pallas.specLib");
    return node && getTag(*node) == "pallas.result";
}

llvm::StringRef pallas::irspec::blockName(BlockKind kind) {
    return kind == BlockKind::FunctionContract ? "pallas.fcontract"
                                               : "pallas.stmntBlock";
}

llvm::Expected<std::vector<AnnotationBlock>>
pallas::irspec::readAnnotations(llvm::Module &module) {
    std::vector<AnnotationBlock> blocks;

    auto append = [&](BlockKind kind, const llvm::MDNode *metadata,
                      llvm::Function &function,
                      llvm::Instruction *instruction) -> llvm::Error {
        if (!metadata) {
            return llvm::Error::success();
        }

        auto block = readBlock(kind, *metadata, function, instruction);
        if (!block) {
            return block.takeError();
        }

        blocks.push_back(std::move(*block));
        return llvm::Error::success();
    };

    for (auto &function : module) {
        if (function.isDeclaration()) {
            continue;
        }

        if (auto error = append(BlockKind::FunctionContract,
                                function.getMetadata("pallas.fcontract"),
                                function, nullptr)) {
            return error;
        }

        for (auto &instruction : llvm::instructions(function)) {
            if (auto error =
                    append(BlockKind::Statements,
                           instruction.getMetadata("pallas.stmntBlock"),
                           function, &instruction)) {
                return error;
            }
        }
    }

    return blocks;
}
