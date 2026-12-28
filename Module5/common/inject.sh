#!/bin/bash

set -euo pipefail

source .env
TARGET="${SSH_USER}@${SSH_HOST}"
TARGET_PATH="~"
TARGET_SCP="${TARGET}:${TARGET_PATH}"
: "${OBJKO:=main.ko}"
: "${TESTS=tests.sh}"

scp "${M}/${OBJKO}" "${TARGET_SCP}/"
if [ -f "${M}/${PAYLOAD-""}" ]; then
    scp "${M}/${PAYLOAD}" "${TARGET_SCP}/"
fi
if [ -f "${M}/${TESTS}" ]; then
    scp "${M}/${TESTS}" "${TARGET_SCP}/"
    ssh -t "${TARGET}" "insmod ${TARGET_PATH}/${OBJKO} && bash '${TESTS}' && echo "Tests passed" || echo "Tests FAILED"; rmmod ${TARGET_PATH}/${OBJKO}"
else
    ssh -t "${TARGET}" "insmod ${TARGET_PATH}/${OBJKO} && \$SHELL -l ; rmmod ${TARGET_PATH}/${OBJKO}" || { echo "Error removing module (possibly already removed)" ; }
fi

