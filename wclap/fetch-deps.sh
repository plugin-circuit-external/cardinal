#!/bin/bash
# fetch-deps.sh: the libraries Rack expects in its dep folder, in the versions of src/Rack/dep/Makefile, into wclap/deps/
set -euo pipefail
cd "$(dirname "$0")" && mkdir -p deps && cd deps
get() { # <folder> <url> <sha256>
    [ -d "$1" ] && return
    mkdir -p "$1.part"
    curl -fsSL "$2" -o "$1.part/archive.tar.gz"
    echo "$3  $1.part/archive.tar.gz" | shasum -a 256 -c - >/dev/null
    tar -xzf "$1.part/archive.tar.gz" -C "$1.part" --strip-components 1
    rm "$1.part/archive.tar.gz" && mv "$1.part" "$1"
}
get jansson https://github.com/akheron/jansson/releases/download/v2.12/jansson-2.12.tar.gz 5f8dec765048efac5d919aded51b26a32a05397ea207aa769ff6b53c7027d2c9
get zstd https://github.com/facebook/zstd/releases/download/v1.4.5/zstd-1.4.5.tar.gz 98e91c7c6bf162bf90e4e70fdbc41a8188b9fa8de5ad840c401198014406ce9e
get libsamplerate https://github.com/libsndfile/libsamplerate/releases/download/0.1.9/libsamplerate-0.1.9.tar.gz 0a7eb168e2f21353fb6d84da152e4512126f7dc48ccb0be80578c565413444c1
