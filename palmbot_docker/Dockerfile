# ~/palmbot_docker/Dockerfile
#
# Palm Bot dev/runtime image: ROS 2 Jazzy + build tools + the ROS packages the
# stack uses. Your code is NOT in the image; compose mounts it at /ws/src.
#
# Pin the base image before you leave, so a later `docker compose build` can't
# silently pull a different ROS:
#   docker pull ros:jazzy-ros-base
#   docker inspect --format '{{index .RepoDigests 0}}' ros:jazzy-ros-base
# then paste the ros@sha256:... value as the default below.
ARG ROS_IMAGE=ros:jazzy-ros-base
FROM ${ROS_IMAGE}

SHELL ["/bin/bash", "-o", "pipefail", "-c"]
ENV DEBIAN_FRONTEND=noninteractive

# --- System tools and libraries ---------------------------------------------
#   ccache, gdb          faster rebuilds, debugging
#   i2c-tools, gpiod     i2cdetect / gpioinfo / gpioset from inside the container
#   libgpiod-dev         C/C++ GPIO (motor driver sleep pin, direction pins)
#   libeigen3-dev        linear algebra for the Kalman / EKF work
#   libgtest-dev         your existing unit tests, if you build them in here
RUN apt-get update && apt-get install -y --no-install-recommends \
        ccache \
        gdb \
        i2c-tools \
        gpiod \
        libgpiod-dev \
        libeigen3-dev \
        libgtest-dev \
    && rm -rf /var/lib/apt/lists/*

# --- ROS 2 packages ------------------------------------------------------------
#   foxglove-bridge          ws://<pi>:8765 for Foxglove (viz + teleop panel)
#   twist-mux                e-stop > teleop > autonomy priority mux
#   teleop-twist-keyboard    fallback remote driving over SSH
#   joy, teleop-twist-joy    PS3 controller at home
#   rosbag2-storage-mcap     bag format Foxglove opens directly
# Add your packages' other dependencies here when a package.xml gains one,
# then `docker compose build`.
RUN apt-get update && apt-get install -y --no-install-recommends \
        ros-jazzy-foxglove-bridge \
        ros-jazzy-twist-mux \
        ros-jazzy-teleop-twist-keyboard \
        ros-jazzy-joy \
        ros-jazzy-teleop-twist-joy \
        ros-jazzy-rosbag2-storage-mcap \
    && rm -rf /var/lib/apt/lists/*

# --- Build settings (Pi-safe) --------------------------------------------------
# -j2 keeps a C++ build from eating all the RAM; ccache lives in the mounted
# workspace so it survives across containers.
ENV MAKEFLAGS=-j2 \
    CMAKE_BUILD_PARALLEL_LEVEL=2 \
    CMAKE_C_COMPILER_LAUNCHER=ccache \
    CMAKE_CXX_COMPILER_LAUNCHER=ccache \
    CCACHE_DIR=/ws/.ccache \
    CCACHE_MAXSIZE=2G

# --- Interactive shells --------------------------------------------------------
# `docker compose run --rm dev bash` gets ROS and (once built) your workspace
# sourced automatically. Services don't need this: their command sources
# /ws/install/setup.bash itself, and the base image's entrypoint sources ROS.
RUN printf '%s\n' \
        'source /opt/ros/jazzy/setup.bash' \
        '[ -f /ws/install/setup.bash ] && source /ws/install/setup.bash' \
        >> /etc/bash.bashrc

# Give the host's hardware group IDs names inside the container (matches
# group_add in compose). Permissions work by number either way; this only
# silences "groups: cannot find name for group ID ..." and makes `id` readable.
RUN for g in i2c:988 gpio:986 spi:989; do \
        name=${g%%:*}; gid=${g##*:}; \
        getent group "$gid" >/dev/null || groupadd -g "$gid" "$name"; \
    done

# The base image (Ubuntu 24.04) already has user "ubuntu" with UID/GID 1000,
# which compose runs as (user: "1000:1000"), so files written to the mounted
# workspace are owned by you on the host.
WORKDIR /ws
