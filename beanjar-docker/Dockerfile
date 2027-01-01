# Beanjar 0.9.0 em Debian 13 (o sistema que o projeto suporta).
# Passos de docs/user/getting-started.md: epk2extract compilado, pacotes oficiais conferidos.
FROM debian:trixie AS epk
RUN apt-get update && apt-get install -y --no-install-recommends ca-certificates git build-essential cmake liblzo2-dev libssl-dev zlib1g-dev
WORKDIR /src
RUN git init -q && git fetch -q --depth 1 https://github.com/openlgtv/epk2extract.git 8631d610cb0f8f5205fd21d01f27f268451953c6 && git checkout -q FETCH_HEAD
RUN CMAKE_FLAGS=-DCMAKE_BUILD_TYPE=Test ./build.sh
RUN mkdir /out && cp build_linux/epk2extract build_linux/*.pem build_linux/*.key /out/

FROM debian:trixie
RUN apt-get update && apt-get install -y --no-install-recommends ca-certificates wget liblzo2-2 libssl3t64 zlib1g python3-pil procps
WORKDIR /debs
ENV V=0.9.0
RUN url=https://github.com/webosbrew/beanjar/releases/download/v$V \
 && wget -q $url/SHA256SUMS $url/beanjar_${V}_amd64.deb $url/beanjar-qemu_${V}_amd64.deb $url/beanjar-guest_${V}_all.deb $url/beanjar-vnc_${V}_amd64.deb \
 && echo "9fc563de445fa09af95e5201877275f3f8fa395d638c435050cbd02cc0a44e26  SHA256SUMS" | sha256sum -c - \
 && sha256sum -c --ignore-missing SHA256SUMS \
 && apt-get install -y --no-install-recommends ./*.deb && rm -rf /debs
COPY --from=epk /out /opt/epk2extract
RUN ln -s /opt/epk2extract/epk2extract /usr/local/bin/epk2extract && useradd -m -u 1000 tv
# Visualizador no navegador (só 127.0.0.1:8059)
RUN apt-get update && wget -q https://github.com/webosbrew/beanjar/releases/download/v$V/beanjar-web_${V}_all.deb -O /tmp/web.deb \
 && echo "8888ca40ce67cd9ee0d9b69b4778f4ab82ffc6577e1292061ff52144b5a424f6  /tmp/web.deb" | sha256sum -c - \
 && apt-get install -y --no-install-recommends /tmp/web.deb && rm /tmp/web.deb
USER tv
WORKDIR /home/tv
CMD ["sleep", "infinity"]
