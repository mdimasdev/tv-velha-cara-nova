# Compilador ARM 32 bits (soft-float, como o firmware) e ferramentas de imagem; gcc e libslirp: o programa de rede do Beanjar
FROM debian:trixie
RUN apt-get update && apt-get install -y --no-install-recommends \
    gcc-arm-linux-gnueabi libc6-dev-armel-cross binutils-arm-linux-gnueabi \
    squashfs-tools python3-pil python3-fonttools librsvg2-bin make \
    gcc libc6-dev pkg-config libslirp-dev libglib2.0-dev
