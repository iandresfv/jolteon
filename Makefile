.DEFAULT_GOAL := help

IMAGE ?= jolteon-dev:ubuntu-26.04
DOCKER_RUN = docker run --rm --volume "$(CURDIR)":/work --workdir /work --env CCACHE_DIR=/work/.cache/ccache
REQUIRED_TOOLS = cmake ninja ctest g++ clang++ clang-format clang-tidy
CXX_SOURCES = git ls-files -z --cached --others --exclude-standard -- '*.h' '*.cpp'

.PHONY: help tools configure build test fixtures fmt fmt-check purity lint asan hooks check clean dev-image dev-shell docker-check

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

hooks: ## Install the git hooks
	git config core.hooksPath .githooks

check: fmt-check purity build lint test asan ## The gate: format, core includes, build, static analysis, tests, sanitizer tests

clean: ## Remove every build tree
	rm -rf build

dev-image: ## Build the reference toolchain image
	docker build --build-arg USER_UID=$$(id -u) --build-arg USER_GID=$$(id -g) --tag $(IMAGE) docker

dev-shell: ## Open a shell in the toolchain image with the repository mounted
	$(DOCKER_RUN) --interactive --tty $(IMAGE) bash

docker-check: ## Run the gate inside the toolchain image
	$(DOCKER_RUN) $(IMAGE) make check
