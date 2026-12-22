#include "pallas/rv/irspec/SpecMetadata.h"

#include <llvm/ADT/DenseMap.h>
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

using LocalSlots =
    llvm::DenseMap<const llvm::DILocalVariable *, llvm::AllocaInst *>;

llvm::Value *resolveArgument(llvm::Function &function,
                             const llvm::DILocalVariable &source,
                             llvm::Type *type, const LocalSlots &locals) {
    auto it = locals.find(&source);
    if (it != locals.end()) {
        auto *slot = it->second;
        return slot && slot->getAllocatedType() == type ? slot : nullptr;
    }

    if (!source.isParameter() || source.getArg() > function.arg_size()) {
        return nullptr;
    }

    auto *arg = function.getArg(source.getArg() - 1);
    return arg->getType() == type ? arg : nullptr;
}

llvm::Error readPredicate(Clause &clause, const llvm::MDNode &node,
                          llvm::Function &function, const LocalSlots &locals) {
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
        auto *arg = resolveArgument(function, *source,
                                    wrapper->getArg(index)->getType(), locals);
        if (!arg || clause.arguments[index]) {
            return invalid();
        }

        clause.arguments[index] = arg;
    }

    return llvm::Error::success();
}

llvm::Error readBlock(std::vector<AnnotationBlock> &blocks, BlockKind kind,
                      llvm::Function &function, llvm::Instruction *instruction,
                      const LocalSlots &locals) {
    auto name = blockName(kind);
    auto *metadata = instruction ? instruction->getMetadata(name)
                                 : function.getMetadata(name);
    if (!metadata) {
        return llvm::Error::success();
    }

    const unsigned firstClause = kind == BlockKind::FunctionContract ? 5 : 1;
    if (metadata->getNumOperands() < firstClause) {
        return llvm::createStringError(llvm::inconvertibleErrorCode(),
                                       "Malformed annotation block in @" +
                                           function.getName());
    }

    AnnotationBlock block{kind, &function, instruction, {}};

    for (unsigned index = firstClause; index < metadata->getNumOperands();
         ++index) {
        auto *node =
            llvm::dyn_cast_or_null<llvm::MDNode>(metadata->getOperand(index));
        auto clause =
            node ? parseClauseKind(kind, getTag(*node)) : std::nullopt;

        if (!clause) {
            return llvm::createStringError(
                llvm::inconvertibleErrorCode(),
                "Unsupported annotation clause in @" + function.getName());
        }

        Clause parsed{*clause, readSourceLocation(*node)};
        if (auto error = readPredicate(parsed, *node, function, locals)) {
            return error;
        }

        block.clauses.push_back(std::move(parsed));
    }

    blocks.push_back(std::move(block));
    return llvm::Error::success();
}

}

SpecOperator pallas::irspec::specOperator(const llvm::Function &function) {
    auto *node = function.getMetadata("pallas.specLib");
    if (!node) {
        return SpecOperator::None;
    }

    return llvm::StringSwitch<SpecOperator>(getTag(*node))
        .Case("pallas.old", SpecOperator::Old)
        .Case("pallas.result", SpecOperator::Result)
        .Case("pallas.imply", SpecOperator::Imply)
        .Case("pallas.scAnd", SpecOperator::And)
        .Case("pallas.scOr", SpecOperator::Or)
        .Default(SpecOperator::Unsupported);
}

llvm::StringRef pallas::irspec::blockName(BlockKind kind) {
    return kind == BlockKind::FunctionContract ? "pallas.fcontract"
                                               : "pallas.stmntBlock";
}

llvm::Expected<std::vector<AnnotationBlock>>
pallas::irspec::readAnnotations(llvm::Module &module) {
    std::vector<AnnotationBlock> blocks;

    for (auto &function : module) {
        if (function.isDeclaration()) {
            continue;
        }

        if (auto error = readBlock(blocks, BlockKind::FunctionContract,
                                   function, nullptr, LocalSlots{})) {
            return error;
        }

        LocalSlots locals;
        llvm::SmallVector<llvm::Instruction *> statements;
        for (auto &instruction : llvm::instructions(function)) {
            if (auto *decl =
                    llvm::dyn_cast<llvm::DbgDeclareInst>(&instruction)) {
                locals.try_emplace(decl->getVariable(),
                                   llvm::dyn_cast_or_null<llvm::AllocaInst>(
                                       decl->getAddress()));
            }

            if (instruction.hasMetadata(blockName(BlockKind::Statements))) {
                statements.push_back(&instruction);
            }
        }

        for (auto *statement : statements) {
            if (auto error = readBlock(blocks, BlockKind::Statements, function,
                                       statement, locals)) {
                return error;
            }
        }
    }

    return blocks;
}
