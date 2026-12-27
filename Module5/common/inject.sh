#!/bin/bash

set -euo pipefail

source .env
TARGET="${SSH_USER}@${SSH_HOST}"
TARGET_PATH="~"
TARGET_SCP="${TARGET}:${TARGET_PATH}"
: "${OBJKO:=main.ko}"

scp "${M}/${OBJKO}" "${TARGET_SCP}/"

ssh -t "${TARGET}" "insmod ${TARGET_PATH}/${OBJKO} && \$SHELL -l && rmmod ${TARGET_PATH}/${OBJKO}" || { echo "Error removing module (possibly already removed)" ; }

