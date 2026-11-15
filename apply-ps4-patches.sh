#!/bin/bash
# Apply the PS4 changes to a fresh EDK2 checkout (edk2-stable202608). The patch is the plain
# `git diff` of the working tree: regenerate with  git -C edk2 diff > ps4-edk2.patch
set -euo pipefail
cd "$(dirname "$0")"
git -C edk2 apply --check ../ps4-edk2.patch && git -C edk2 apply ../ps4-edk2.patch && echo "applied"
