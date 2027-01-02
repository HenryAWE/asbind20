#!/usr/bin/env bash
set -euo pipefail

# NOTE: This script should be called from the build output directory of benchmarks

# For Emscripten outputs
USE_NODE_JS=false

parse_arguments() {
    while [[ $# -gt 0 ]]; do
        case $1 in
            --node-js)
                USE_NODE_JS=true
                shift
                ;;
            *)
                echo "Unknown option: $1"
                exit 1
                ;;
        esac
    done
}

# Run all executables start with "bench_" (including subdirectories)
run_executable_benchmarks() {
    while IFS= read -r exe; do
        echo "Running benchmark: $exe"
        "$exe"
    done < <(find . -type f -name 'bench_*' -perm -111 | sort)
}

# Run all files start with "bench_" and end with ".js" (including subdirectories)
run_nodejs_benchmarks() {
    while IFS= read -r file; do
        echo "Running benchmark: $file"
        node "$file"
    done < <(find . -type f -name 'bench_*.js' | sort)
}

parse_arguments "$@"

if [ "$USE_NODE_JS" = true ]; then
    run_nodejs_benchmarks
else
    run_executable_benchmarks
fi
