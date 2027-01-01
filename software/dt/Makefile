# Build Device Tree overlays for rogue-mipi-4cam Rev B (JetPack 7.x / Tegra234)
#
# Local compile-check (uses minimal stub dt-bindings headers):
#   make
#
# Production build against real JetPack 7.x (L4T R38/R39) kernel headers:
#   make L4T_HEADERS=/path/to/Linux_for_Tegra/source/kernel/kernel-noble/include \
#        L4T_SOC_HEADERS=/path/to/Linux_for_Tegra/source/nvidia-oot/include
#
# Enable all 4 camera ports:
#   make EXTRA_CPPFLAGS="-DROGUE_ENABLE_CAM0 -DROGUE_ENABLE_CAM3"

CPP      ?= cpp
DTC      ?= dtc
OUT_DIR  ?= build

L4T_HEADERS     ?=
L4T_SOC_HEADERS ?=

CPPFLAGS := -nostdinc -undef -x assembler-with-cpp -I.
ifneq ($(L4T_HEADERS),)
  CPPFLAGS += -I$(L4T_HEADERS)
endif
ifneq ($(L4T_SOC_HEADERS),)
  CPPFLAGS += -I$(L4T_SOC_HEADERS)
endif
ifeq ($(L4T_HEADERS),)
  CPPFLAGS += -Idt-stub-headers
endif
CPPFLAGS += $(EXTRA_CPPFLAGS)

DTC_FLAGS := -@ -I dts -O dtb -Wno-unit_address_vs_reg -Wno-avoid_unnecessary_addr_size

OVERLAYS := \
	$(OUT_DIR)/tegra234-rogue-mipi-4cam-cameras.dtbo \
	$(OUT_DIR)/tegra234-rogue-mipi-4cam-imu-spidev.dtbo \
	$(OUT_DIR)/tegra234-rogue-mipi-4cam-imu-iio.dtbo

.PHONY: all clean check
all: $(OVERLAYS)

$(OUT_DIR):
	mkdir -p $(OUT_DIR)

$(OUT_DIR)/%.dtbo: %.dts rogue-mipi-4cam-pins.dtsi | $(OUT_DIR)
	$(CPP) $(CPPFLAGS) $< -o $(OUT_DIR)/$*.preprocessed.dts
	$(DTC) $(DTC_FLAGS) -o $@ $(OUT_DIR)/$*.preprocessed.dts
	@echo "Built $@"

check: all
	@echo "All overlays compiled cleanly with $(DTC)."

clean:
	rm -rf $(OUT_DIR)
