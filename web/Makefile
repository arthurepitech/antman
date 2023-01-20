##
## Web demo: compiles antman and giantman to WebAssembly (Emscripten in
## Docker, no local install), copies the sample files, builds the site.
## stdout and stderr are byte callbacks: compressed data is binary, and the
## line based print callbacks would decode it as text.
##

EMSDK_IMAGE	=	emscripten/emsdk:7.0.1
WASM_FLAGS	=	-O2 -std=c11 -sMODULARIZE=1 -sEXPORT_ES6=1 -sINVOKE_RUN=0 \
				-sEXIT_RUNTIME=1 -sFORCE_FILESYSTEM=1 -sALLOW_MEMORY_GROWTH=1 \
				-sDYNAMIC_EXECUTION=0 -sENVIRONMENT=web,node \
				-sEXPORTED_RUNTIME_METHODS=callMain,FS \
				-sINCOMING_MODULE_JS_API=stdin,stdout,stderr,onExit,wasmBinary

all: build

wasm:
	mkdir -p src/wasm
	docker run --rm -v "$(CURDIR)/..":/src -w /src $(EMSDK_IMAGE) sh -c '\
		for tool in antman giantman; do \
			emcc $(WASM_FLAGS) -sEXPORT_NAME=create_$$tool -Iinclude \
				lib/*.c $$tool/src/main.c -o web/src/wasm/$$tool.mjs; \
		done'

samples:
	mkdir -p public/samples
	cp ../tests/fixtures/samples/* public/samples/

node_modules: package.json
	npm install
	touch node_modules

build: wasm samples node_modules
	npm run build

test: wasm samples node_modules
	npm run typecheck
	npm test
	npx playwright install --with-deps chromium
	npm run build
	npm run test:e2e

.PHONY: all wasm samples build test
