#ifndef PALLAS_RV_SPEC_METADATA_H
#define PALLAS_RV_SPEC_METADATA_H

#include <llvm/ADT/StringRef.h>
#include <llvm/Support/Error.h>

#include <optional>
#include <string>
#include <vector>

namespace llvm {
class Function;
class Instruction;
class MDNode;
class Module;
}

namespace pallas::irspec {
enum class BlockKind { FunctionContract, Statements };
enum class ClauseKind { Requires, Ensures, Assert };

struct Clause {
    ClauseKind kind;
    const llvm::MDNode *metadata;
};

struct AnnotationBlock {
    BlockKind kind;
    llvm::Function *function;
    llvm::Instruction *instruction;
    const llvm::MDNode *metadata;
    std::vector<Clause> clauses;
};

struct SourceLocation {
    std::string file = "unknown";
    unsigned line = 0;
    unsigned column = 0;
};

llvm::StringRef clauseName(ClauseKind kind);
llvm::StringRef blockName(BlockKind kind);
std::optional<SourceLocation> readSourceLocation(const Clause &clause);
llvm::Expected<std::vector<AnnotationBlock>>
readAnnotations(llvm::Module &module);
}

#endif
