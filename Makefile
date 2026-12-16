.DEFAULT_GOAL := help

IMAGE ?= jolteon-dev:ubuntu-26.04
DOCKER_RUN = docker run --rm --volume "$(CURDIR)":/work --workdir /work --env CCACHE_DIR=/work/.cache/ccache
FUZZ_SECONDS ?= 60
DIR ?= tests/fixtures
REFERENCE_PYTHON ?= /opt/reference/bin/python
REQUIRED_TOOLS = cmake ninja ctest g++ clang++ clang-format clang-tidy
CXX_SOURCES = git ls-files -z --cached --others --exclude-standard -- '*.h' '*.cpp'

.PHONY: help tools configure build test fixtures example screenshots fmt fmt-check purity lint asan memcheck coverage reference-check fuzz hooks check clean dev-image dev-shell docker-check

help: ## List every target
	@awk 'BEGIN {FS = ":.*## "} /^[a-z-]+:.*## / {printf "  %-18s %s\n", $$1, $$2}' $(MAKEFILE_LIST)

tools: ## Fail with a clear message when a required tool is missing
	@for tool in $(REQUIRED_TOOLS); do \
		command -v $$tool >/dev/null 2>&1 || { echo "missing tool: $$tool (use make dev-shell or make docker-check)"; exit 1; }; \
	done

configure: tools ## Configure the dev preset
	cmake --preset dev

build: configure ## Build the dev preset
	cmake --build --preset dev

test: build ## Run the tests of the dev preset
	ctest --preset dev

fixtures: build ## Regenerate the synthetic FIT files under tests/fixtures
	./build/dev/tests/make_fixtures tests/fixtures

example: build ## Regenerate the synthetic example activity under examples/
	./build/dev/tests/make_example examples/morning-run.fit

screenshots: build ## Regenerate the terminal images of the README from the program's output
	python3 tools/terminal_images.py assets/terminal

fmt: ## Apply clang-format to every C++ source
	$(CXX_SOURCES) | xargs -0 -r clang-format -i

fmt-check: ## Verify that every C++ source is formatted
	@$(CXX_SOURCES) | xargs -0 -r -I '{}' sh -c 'clang-format "$$1" | diff -u --label "$$1" --label "$$1 (formatted)" "$$1" -' sh '{}'

purity: ## Verify that the core includes only the standard library and the modules it may use
	sh tools/check_core_purity.sh

lint: tools ## Build with Clang and run clang-tidy on every source
	cmake --preset tidy
	cmake --build --preset tidy

asan: tools ## Build and test with the address and undefined-behaviour sanitizers
	cmake --preset asan
	cmake --build --preset asan
	ctest --preset asan

memcheck: build ## Run the tests under Valgrind's memcheck, as a second opinion to the sanitizers
	valgrind --quiet --error-exitcode=1 --leak-check=full --errors-for-leak-kinds=definite,indirect \
		./build/dev/tests/jolteon_tests --gtest_brief=1

coverage: tools ## Run the tests with coverage instrumentation and print line coverage of src/jolteon
	cmake --preset coverage
	cmake --build --preset coverage
	find build/coverage -name '*.gcda' -delete
	ctest --preset coverage
	gcovr --root . --filter 'src/jolteon/' --exclude-throw-branches --print-summary build/coverage

reference-check: build ## Compare the canonical dump with the reference decoder over DIR (default tests/fixtures)
	find $(DIR) -type f -iname '*.fit' -print0 | sort -z \
		| xargs -0 tools/reference_check.sh ./build/dev/apps/jolteon/jolteon $(REFERENCE_PYTHON)

fuzz: tools ## Run the decoder's fuzz target, seeded with the fixtures (FUZZ_SECONDS, default 60)
	cmake --preset fuzz
	cmake --build --preset fuzz --target decode_fuzz
	mkdir -p build/fuzz/corpus build/fuzz/artifacts
	cp tests/fixtures/*.fit build/fuzz/corpus/
	./build/fuzz/fuzz/decode_fuzz -max_total_time=$(FUZZ_SECONDS) -artifact_prefix=build/fuzz/artifacts/ build/fuzz/corpus

hooks: ## Install the git hooks
	git config core.hooksPath .githooks

check: fmt-check purity build lint test asan ## The gate: format, core includes, build, static analysis, tests, sanitizer tests

clean: ## Remove every build tree
	rm -rf build

dev-image: ## Build the reference toolchain image
	docker build --build-arg USER_UID=$$(id -u) --build-arg USER_GID=$$(id -g) --tag $(IMAGE) docker

dev-shell: ## Open a shell in the toolchain image with the repository mounted (and .env, if present)
	$(DOCKER_RUN) $(if $(wildcard .env),--env-file .env,) --interactive --tty $(IMAGE) bash

docker-check: ## Run the gate inside the toolchain image
	$(DOCKER_RUN) $(IMAGE) make check
