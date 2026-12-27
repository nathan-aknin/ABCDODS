#!/usr/bin/env bash
set -euo pipefail

RAYLIB_DIR="lib/raylib"
RAYLIB_REPO="https://github.com/raysan5/raylib.git"

echo "==> [1/4] Installation des dépendances X11/OpenGL et outils de build (apt)..."
sudo apt update
sudo apt install -y \
    build-essential \
    git \
    libx11-dev \
    libxrandr-dev \
    libxinerama-dev \
    libxcursor-dev \
    libxi-dev \
    libgl1-mesa-dev \
    libasound2-dev

echo "==> [2/4] Récupération des sources de Raylib dans ${RAYLIB_DIR}..."
mkdir -p lib
if [ ! -d "${RAYLIB_DIR}/.git" ]; then
    git clone --depth 1 "${RAYLIB_REPO}" "${RAYLIB_DIR}"
else
    echo "    Le dépôt ${RAYLIB_DIR} existe déjà, clonage ignoré."
fi

echo "==> [3/4] Compilation de libraylib.a (PLATFORM_DESKTOP)..."
make -C "${RAYLIB_DIR}/src" clean
make -C "${RAYLIB_DIR}/src" PLATFORM=PLATFORM_DESKTOP

echo "==> [4/4] Organisation des fichiers dans ${RAYLIB_DIR}/include et ${RAYLIB_DIR}/lib..."
mkdir -p "${RAYLIB_DIR}/include" "${RAYLIB_DIR}/lib"
cp "${RAYLIB_DIR}/src/raylib.h" "${RAYLIB_DIR}/src/raymath.h" "${RAYLIB_DIR}/src/rlgl.h" "${RAYLIB_DIR}/include/"
cp "${RAYLIB_DIR}/src/libraylib.a" "${RAYLIB_DIR}/lib/"

echo "==> Terminé ! Tu peux maintenant lancer : make visual"
