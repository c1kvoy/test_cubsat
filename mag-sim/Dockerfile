FROM ubuntu:22.04

RUN apt-get update && \
    apt-get install -y cmake g++ git nlohmann-json3-dev && \
    rm -rf /var/lib/apt/lists/*

WORKDIR /app
COPY . .

RUN rm -rf build && mkdir build && cd build && cmake .. && make -j4

CMD ["./build/mag_sim"]