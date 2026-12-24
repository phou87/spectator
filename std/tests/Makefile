# make         builds and runs all of the tests
# make clean   removes what was built
#
# To use another compiler: make CXX=clang++
# To look for memory errors as well: make EXTRA="-fsanitize=address,undefined"

CXX = g++
CXXFLAGS = -std=c++11 -pedantic -Wall -Wextra -Werror -g -I ../include $(EXTRA)

BUILD = build
HEADERS = $(shell find ../include -type f) check.h test_types.h
PUBLIC_HEADERS = $(notdir $(wildcard ../include/spectator/[a-z]*[a-z]))
PART_HEADERS = $(patsubst ../include/spectator/%,%,$(shell find ../include/spectator/parts -name '*.h'))
TESTS = $(patsubst %_test.cpp,%,$(wildcard *_test.cpp))

.PHONY: all headers clean $(addprefix run_, $(TESTS))

all: headers $(addprefix run_, $(TESTS))
	@echo "All tests passed."

$(addprefix run_, $(TESTS)): run_%: $(BUILD)/%
	@./$<

$(addprefix $(BUILD)/, $(TESTS)): $(BUILD)/%: %_test.cpp $(HEADERS)
	@mkdir -p $(BUILD)
	$(CXX) $(CXXFLAGS) $< -o $@

# Every header has to work when it is the only one that you include.
headers: $(BUILD)/headers_ok

$(BUILD)/headers_ok: $(HEADERS)
	@mkdir -p $(BUILD)
	@for header in $(filter-out parts, $(PUBLIC_HEADERS)) $(PART_HEADERS); do \
		echo "#include <spectator/$$header>" > $(BUILD)/header.cpp; \
		$(CXX) $(CXXFLAGS) -fsyntax-only $(BUILD)/header.cpp || exit 1; \
	done
	@touch $@
	@echo "headers: each of them compiles on its own"

clean:
	rm -rf $(BUILD)
