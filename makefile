BUILD_DIR := ./build
DATA_DIR := ./data
N := 128
host_CXXFLAGS += -I./ -I$(XILINX_XRT)/include -Wall -O2 -std=c++17
xrt_LDFLAGS += -L$(XILINX_XRT)/lib -lxrt_coreutil -pthread

CXXFLAGS += ${host_CXXFLAGS}
LDFLAGS += $(xrt_LDFLAGS)

CXXFLAGS += -fmessage-length=0
LDFLAGS += -lrt -lstdc++


$(BUILD_DIR)/host: ./src/host.cpp
	mkdir -p ${BUILD_DIR}
	$(CXX) $(CXXFLAGS) ./src/host.cpp -o ${BUILD_DIR}/host $(LDFLAGS)

$(BUILD_DIR)/data_gen: ./src/data_gen.cpp
	mkdir -p ${BUILD_DIR}
	$(CXX) $(CXXFLAGS) ./src/data_gen.cpp -o ${BUILD_DIR}/data_gen $(LDFLAGS)

$(BUILD_DIR)/cpu_compare: ./src/cpu_compare.cpp
	mkdir -p ${BUILD_DIR}
	$(CXX) $(CXXFLAGS) ./src/cpu_compare.cpp -o ${BUILD_DIR}/cpu_compare $(LDFLAGS)

cpp: $(BUILD_DIR)/host $(BUILD_DIR)/data_gen $(BUILD_DIR)/cpu_compare


$(DATA_DIR)/in $(DATA_DIR)/weight &: $(BUILD_DIR)/data_gen
	mkdir -p $(DATA_DIR)
	$< $(DATA_DIR)/in $(DATA_DIR)/weight $(N) $(N) $(N) $(N) 

.PHONY: gen_data
gen_data: $(DATA_DIR)/in $(DATA_DIR)/weight

./out: $(BUILD_DIR)/host $(DATA_DIR)/in $(DATA_DIR)/weight ./rubickConv.xclbin
	$(BUILD_DIR)/host $(DATA_DIR)/in $(DATA_DIR)/weight ./out $(N) $(N) $(N) $(N) 

run: ./out

compare: $(BUILD_DIR)/cpu_compare $(DATA_DIR)/in $(DATA_DIR)/weight ./out 
	$(BUILD_DIR)/cpu_compare $(DATA_DIR)/in $(DATA_DIR)/weight ./out $(N) $(N) $(N) $(N) 

