.PHONY: all themes copy-themes build dev clean

all: build

HAVE_EMXX := $(shell command -v em++ 2>/dev/null)

# Key off build.ninja rather than the directory itself: a failed `meson setup`
# leaves a half-created builddir behind, which would otherwise never be retried.
themes/builddir/build.ninja:
	rm -rf themes/builddir
	meson setup themes themes/builddir --cross-file themes/emscripten.ini

ifneq ($(HAVE_EMXX),)
themes: themes/builddir/build.ninja
	meson compile -C themes/builddir
else
# themes/dist/ output is committed, so the site can still be built without Emscripten.
themes:
	@echo "warning: em++ not found on PATH; skipping WASM compile and using the prebuilt themes/dist/."
	@echo "         Source emsdk_env.sh to rebuild the themes from source."
endif

copy-themes: themes
	mkdir -p ./public/themes/dist
	rsync -a themes/dist/ ./public/themes/dist/
	mkdir -p ./public/themes/src/_shaders
	rsync -a themes/src/_shaders/ ./public/themes/src/_shaders/

build: copy-themes
	bun run build

dev:
	bun run dev

clean:
	rm -rf dist public/themes
