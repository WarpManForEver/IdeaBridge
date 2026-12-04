#!/bin/bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
RPM_TOP="${ROOT_DIR}/.rpmbuild"
OUT_DIR="${ROOT_DIR}/rpms"

bash "${ROOT_DIR}/build-fedora-port.sh"

rm -rf "${RPM_TOP}" "${OUT_DIR}"
mkdir -p "${RPM_TOP}"/{BUILD,RPMS,SOURCES,SPECS,SRPMS,TMP} "${OUT_DIR}"

ln -s "${ROOT_DIR}/dist" "${RPM_TOP}/SOURCES/dist"
cp "${ROOT_DIR}/packaging/com.huawei.ideashare.spec" "${RPM_TOP}/SPECS/"

rpmbuild -bb \
    --define "_topdir ${RPM_TOP}" \
    --define "_sourcedir ${RPM_TOP}/SOURCES" \
    --define "_tmppath ${RPM_TOP}/TMP" \
    "${RPM_TOP}/SPECS/com.huawei.ideashare.spec"

cp -a "${RPM_TOP}/RPMS/." "${OUT_DIR}/"
rm -rf "${RPM_TOP}"

echo ""
echo "=== Fedora RPM built successfully ==="
find "${OUT_DIR}" -name "*.rpm" -exec ls -lh {} \;
