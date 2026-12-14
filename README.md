# matthewkosarek.xyz
This contains the entirety of https://matthewkosarek.xyz, which is my personal website. Feel free to look around and take any snippets that you like from it!

If you are on Github, this is a mirror of: https://git.matthewkosarek.xyz/matthew_kosarek_xyz/

## Prerequisites
- Bun (for Astro)
- Meson + Emscripten (for building the WebAssembly themes)

## Building

### Everything
```sh
make build
```
This builds the WebAssembly themes, then the Astro site. Output goes to `dist/`.

### Themes only
See the [themes subproject](./themes/README.md) for more information on how to build the themes, or run:
```sh
make copy-themes
```

## Development
```sh
bun install   # first time only
make dev
# visit http://localhost:4321
```
`make dev` starts the Astro dev server with hot reload.

## Adding a Post
1. Create a new Markdown file at `src/content/posts/<slug>.md` with this frontmatter:
   ```md
   ---
   title: "My Post"
   date: "2026-01-01"
   tags: ["update"]
   ---
   ```
2. Run `make dev` to preview it, or `make build` to build it. No separate generation step is needed.
3. The post will appear at `/posts/<slug>`

## Publishing
```sh
./upload.sh
```
