CXX = g++-16
CXXFLAGS = -fopenmp
OPTFLAGS = -Ofast

BUILD_DIR = build
# baseline = week 1 v1 (std::default_random_engine), the others use the LCG rnd() from Example 3.5
VERSIONS = baseline reduction rnd rnd_reduction rnd_local
TARGETS = $(foreach v,$(VERSIONS),$(BUILD_DIR)/pi_monte_carlo_omp_$(v))
OPT_TARGETS = $(foreach v,$(VERSIONS),$(BUILD_DIR)/pi_monte_carlo_omp_$(v)_ofast)

.PHONY: all clean

all: $(TARGETS) $(OPT_TARGETS)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(BUILD_DIR)/%_ofast: %.cpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(OPTFLAGS) $< -o $@

$(BUILD_DIR)/%: %.cpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $< -o $@

clean:
	rm -rf $(BUILD_DIR)
