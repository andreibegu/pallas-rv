#!/bin/sh
set -eu

if [ "$#" -eq 0 ]; then
    echo "Usage: $0 FILE.{c,cpp,swift} [compiler/linker options...]" >&2
    exit 1
fi

input_file=$(cd "$(dirname "$1")" && pwd)/$(basename "$1")
shift
project_dir=$(cd "$(dirname "$0")/.." && pwd)

case "$input_file" in
    *.c)
        language=C
        spec_dir=c
        compiler=${CC:-cc}
        ;;
    *.cpp|*.cc|*.cxx|*.C)
        language=Cpp
        spec_dir=cpp
        compiler=${CXX:-c++}
        ;;
    *.swift)
        language=Swift
        spec_dir=swift/PallasSpec/.build/debug/Modules
        compiler=${SWIFTC:-swiftc}
        ;;
    *)
        echo "Unsupported source language: $input_file" >&2
        exit 1
        ;;
esac

plugin=${PALLAS_RV_PLUGIN:-$project_dir/.build/plugins/PallasRuntimeVerification.so}
[ -f "$plugin" ] || plugin=${PALLAS_RV_PLUGIN:-$project_dir/.build/plugins/PallasRuntimeVerification.dylib}
runtime=${PALLAS_RV_RUNTIME:-$project_dir/.build/runtime/libpallas_rv_runtime.a}
spec_lib=${PALLAS_RV_SPEC_LIB:-$project_dir/../spectral/res/spec_libs/$spec_dir}

work_dir=$(mktemp -d "${TMPDIR:-/tmp}/pallas-rv.XXXXXX")
trap 'rm -rf "$work_dir"' 0

SPECTRAL_CLANG=${SPECTRAL_CLANG:-clang} \
SPECTRAL_CLANGXX=${SPECTRAL_CLANGXX:-clang++} \
    "${PALLAS_RV_SPEC2IR:-pallasSpec2ir}" "$input_file" -lang "$language" \
    -lib "$spec_lib" -wDir "$work_dir" -o "$work_dir/source.ll"
"${PALLAS_RV_OPT:-opt}" -load-pass-plugin "$plugin" \
    -passes=pallas-rv -verify-each -S "$work_dir/source.ll" -o "$work_dir/instrumented.ll"
"${PALLAS_RV_LLC:-llc}" -filetype=obj -relocation-model=pic \
    "$work_dir/instrumented.ll" -o "$work_dir/instrumented.o"
"$compiler" "$work_dir/instrumented.o" "$runtime" "$@"
