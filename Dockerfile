FROM debian:trixie

ENV DEBIAN_FRONTEND=noninteractive \
    VCPKG_ROOT=/opt/vcpkg \
    PATH="/opt/vcpkg:${PATH}"

RUN apt-get update && apt-get install -y --no-install-recommends \
    build-essential \
    ca-certificates \
    cmake \
    curl \
    git \
    ninja-build \
    pkg-config \
    python3 \
    python3-dev \
    python3-pip \
    python3-venv \
    tar \
    unzip \
    zip \
    # GLFW / X11 / Wayland dependencies
    libgl1-mesa-dev \
    libwayland-dev \
    libx11-dev \
    libxcursor-dev \
    libxext-dev \
    libxinerama-dev \
    libxi-dev \
    libxkbcommon-dev \
    libxrandr-dev \
    wayland-protocols \
    # GTK3 for nativefiledialog-extended
    libgtk-3-dev \
    # Vulkan & headless software renderer (lavapipe)
    libvulkan-dev \
    mesa-vulkan-drivers \
    vulkan-tools \
    # OpenMP & common vcpkg port build tools
    autoconf \
    autoconf-archive \
    automake \
    bison \
    flex \
    libgomp1 \
    libltdl-dev \
    libtool \
    && rm -rf /var/lib/apt/lists/*

# Bootstrap vcpkg
RUN git clone https://github.com/microsoft/vcpkg.git "${VCPKG_ROOT}" \
    && "${VCPKG_ROOT}/bootstrap-vcpkg.sh" -disableMetrics

# Build from the parent workspace directory so ../CADacomb and ../Vulcant are available:
#   docker build -f CADaver/Dockerfile -t cadaver /home/niki/git
WORKDIR /src
COPY . .

RUN --mount=type=cache,target=/root/.cache/vcpkg/archives \
    --mount=type=cache,target=/opt/vcpkg/downloads \
    cmake -B build -G Ninja \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_TOOLCHAIN_FILE="${VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake" \
    -DCMAKE_CXX_SCAN_FOR_MODULES=OFF \
    -DBUILD_POLYGLOT=ON \
    -DBUILD_VULCANT=ON \
    -DBUILD_CADACOMB=ON \
    -DBUILD_CADAVER=ON \
    && cmake --build build --parallel "$(nproc)"

CMD ["./build/CADaver/CADaver/CadaverExe"]
