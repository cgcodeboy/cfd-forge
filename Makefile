GO ?= go
BUILD ?= build

.PHONY: run test test-race test-all fmt vet engine plugins engine-test check clean

run:
	$(GO) run ./cmd/cfdforge

test:
	$(GO) test ./...

test-race:
	$(GO) test -race ./...

test-all: test test-race engine-test

fmt:
	gofmt -w api cmd internal web

vet:
	$(GO) vet ./...

engine:
	cmake -S engine -B $(BUILD)/engine -DCMAKE_BUILD_TYPE=Release
	cmake --build $(BUILD)/engine -j

plugins:
	cmake -S plugins -B $(BUILD)/plugins -DCMAKE_BUILD_TYPE=Release
	cmake --build $(BUILD)/plugins -j

engine-test: engine
	ctest --test-dir $(BUILD)/engine --output-on-failure

check: fmt vet test-race engine-test

clean:
	rm -rf $(BUILD)
