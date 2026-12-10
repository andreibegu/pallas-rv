#include "pallas/rv/irspec/SpecMetadata.h"

#include <llvm/ADT/StringSwitch.h>
#include <llvm/IR/Constants.h>
#include <llvm/IR/DebugInfoMetadata.h>
#include <llvm/IR/Instructions.h>
#include <llvm/IR/Module.h>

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

    AnnotationBlock block{kind, &function, instruction, &metadata, {}};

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

        block.clauses.push_back({*clause, node});
    }

    return block;
}
}

llvm::StringRef pallas::irspec::clauseName(ClauseKind kind) {
    switch (kind) {
    case ClauseKind::Requires:
        return "pallas.requires";
    case ClauseKind::Ensures:
        return "pallas.ensures";
    case ClauseKind::Assert:
        return "pallas.assert";
    }

    llvm_unreachable("Unknown clause kind");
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
        if (auto error = append(BlockKind::FunctionContract,
                                function.getMetadata("pallas.fcontract"),
                                function, nullptr)) {
            return error;
        }

        for (auto &basicBlock : function) {
            for (auto &instruction : basicBlock) {
                if (auto error =
                        append(BlockKind::Statements,
                               instruction.getMetadata("pallas.stmntBlock"),
                               function, &instruction)) {
                    return error;
                }
            }
        }
    }

    return blocks;
}

std::optional<SourceLocation>
pallas::irspec::readSourceLocation(const Clause &clause) {
    if (clause.metadata->getNumOperands() <= 1) {
        return std::nullopt;
    }

    auto *node =
        llvm::dyn_cast_or_null<llvm::MDNode>(clause.metadata->getOperand(1));
    if (!node || node->getNumOperands() != 6 ||
        getTag(*node) != "pallas.srcLoc") {
        return std::nullopt;
    }

    auto *file = llvm::dyn_cast_or_null<llvm::DIFile>(node->getOperand(5));
    auto *line = llvm::mdconst::dyn_extract_or_null<llvm::ConstantInt>(
        node->getOperand(1));
    auto *column = llvm::mdconst::dyn_extract_or_null<llvm::ConstantInt>(
        node->getOperand(2));
    if (!file || !line || !column || line->getValue().getActiveBits() > 32 ||
        column->getValue().getActiveBits() > 32) {
        return std::nullopt;
    }

    return SourceLocation{file->getFilename().str(),
                          static_cast<unsigned>(line->getZExtValue()),
                          static_cast<unsigned>(column->getZExtValue())};
}
