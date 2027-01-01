#!/usr/bin/env bash
set -euo pipefail

DOMAIN="head-soccer-clash"
PO_DIR="po"
POT_FILE="${PO_DIR}/${DOMAIN}.pot"

mkdir -p "${PO_DIR}"

# Extraer todas las cadenas marcadas con _() en src/
find src -type f \( -name '*.cpp' -o -name '*.hpp' \) | sort | \
    xgettext \
        --from-code=UTF-8 \
        --language=C++ \
        --keyword=_ \
        --keyword=N_ \
        --output="${POT_FILE}" \
        --files-from=-

echo "Generado ${POT_FILE}"

# Actualizar cada archivo .po existente (es.po, en.po, ...)
for po_file in "${PO_DIR}"/*.po; do
    [ -e "${po_file}" ] || continue
    msgmerge --update --backup=none "${po_file}" "${POT_FILE}"
    echo "Actualizado ${po_file}"
done