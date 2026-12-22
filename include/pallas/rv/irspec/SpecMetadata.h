#ifndef PALLAS_RV_SPEC_METADATA_H
#define PALLAS_RV_SPEC_METADATA_H

#include <llvm/ADT/StringRef.h>
#include <llvm/Support/Error.h>

#include <string>
#include <vector>

namespace llvm {

class Function;
class Instruction;
class Module;
class Value;
}

namespace pallas::irspec {

enum class BlockKind { FunctionContract, Statements };
enum class ClauseKind { Requires, Ensures, Assert };
enum class SpecOperator { None, Old, Result, Imply, And, Or, Unsupported };

struct SourceLocation {
    std::string file = "unknown";
    unsigned line = 0;
    unsigned column = 0;
};

struct Clause {
    ClauseKind kind;
    SourceLocation location;
    llvm::Function *predicate = nullptr;
    std::vector<llvm::Value *> arguments;
    bool usesResult = false;
};

struct AnnotationBlock {
    BlockKind kind;
    llvm::Function *function;
    llvm::Instruction *instruction;
    std::vector<Clause> clauses;
};

SpecOperator specOperator(const llvm::Function &function);
llvm::StringRef blockName(BlockKind kind);

llvm::Expected<std::vector<AnnotationBlock>>
readAnnotations(llvm::Module &module);

}

#endif
