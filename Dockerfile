FROM ubuntu:24.04
RUN apt-get update && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
      build-essential uuid-dev nasm acpica-tools python3 python3-venv python-is-python3 git ca-certificates \
      lld llvm clang && rm -rf /var/lib/apt/lists/*
