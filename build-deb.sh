#!/bin/sh
set -eu

PACKAGE="openmediavault-hpsmartarray-ident"
VERSION="0.1.2"
ARCH="all"
ROOT="build/${PACKAGE}_${VERSION}_${ARCH}"
OUT="dist"

rm -rf build
mkdir -p "${ROOT}" "${OUT}"

cp -R DEBIAN "${ROOT}/"
cp -R usr "${ROOT}/"

chmod 755 "${ROOT}/DEBIAN/postinst" "${ROOT}/DEBIAN/prerm"
chmod 755 "${ROOT}/usr/sbin/omv-hpsmartarray-led"
chmod 755 "${ROOT}/usr/sbin/omv-hpsmartarray-install-ssacli"
find "${ROOT}/usr/share" -type f -exec chmod 644 {} \;

dpkg-deb --build "${ROOT}" "${OUT}/${PACKAGE}_${VERSION}_${ARCH}.deb"
echo "Built ${OUT}/${PACKAGE}_${VERSION}_${ARCH}.deb"
