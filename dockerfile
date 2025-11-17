FROM xilinx/xilinx_runtime_base:alveo-2023.1-ubuntu-22.04

RUN apt-get update && \
    apt-get install -y --no-install-recommends git ca-certificates make gcc build-essential && \
    apt-get clean autoremove --yes 

RUN mkdir -p /home/fpga

COPY . /home/fpga/

WORKDIR /home/fpga

# RUN make cpp
