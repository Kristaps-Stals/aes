FROM ubuntu:24.04

ENV DEBIAN_FRONTEND=noninteractive
ENV QT_X11_NO_MITSHM=1

RUN apt-get update && apt-get install -y --no-install-recommends \
    git \
    ca-certificates \
    build-essential \
    cmake \
    qt6-base-dev \
    libgl1 \
    libxkbcommon-x11-0 \
    libxcb-cursor0 \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app
COPY CMakeLists.txt build.sh ./
COPY src/ ./src/
COPY example_files/ ./example_files/

RUN chmod +x ./build.sh
RUN ./build.sh

CMD ["./build/aes-app"]
