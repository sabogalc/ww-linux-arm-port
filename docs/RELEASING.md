# Licensing and release checklist

The source/application uses GPL-3.0-only for the port additions, with Gekko/Starlet's
GPLv3 notices retained. Do not copy SwitchWaker's top-level MIT license onto this
repository. Source credits are not a substitute for the actual component licenses.

## Local testing versus publishing

A local build does not need a public hosting location. It does need accurate notices
in the artifacts. The packager retains the GPL text, component notices, the actual
Debian zstd copyright record, the compiler-runtime copyright/exception record and
build provenance. SDL/GLES/driver libraries are firmware-provided and not bundled.

Before offering a binary to other people, provide its exact matching corresponding
source and build/install scripts, including this fork's modifications. The build
creates `dist/ww-portmaster-r2.4-source.zip`. The original source download and that
normal build output contain project/vendor sources, but **not the source package
for the distro's statically linked zstd archive**. For public distribution, collect
that exact source from the same build image:

```sh
podman run --rm --pull=never --platform linux/arm64 \
  -v "$PWD:/src" localhost/ww-portmaster:r2.4 \
  bash tools/collect-dependency-sources.sh
```

This runs as container root, adds deb-src entries inside that disposable container,
downloads the source-package version matching its installed libzstd-dev (including
Debian patches), and refreshes the source ZIP with `dependency-sources/zstd`.
It does not change host repositories or install/upgrade libraries. It requires
network access and was syntax-checked, not network-executed, in this development
environment. Review the download/checksums and retain them with the release.

Publish the install package, matching complete source archive, checksums and
BUILD-MANIFEST.json together. Preserve originals in LICENSE, vendor and licenses;
include attribution for any additional source/assets you add. The GPL text describes
applicable source-access obligations; this checklist is not a legal opinion or a
substitute for reviewing a concrete distribution. A new library or firmware-bundled
runtime may change what must be provided.

## Content and validation gates

Do not include the disc, extracted executable/modules, translated `.gcbe` files,
memory cards or user cache directories. The packager copies explicit build outputs
and source-controlled packaging files, not a working installation. No game screenshots
or covers are supplied. The source validation directory has original menu-only
software-renderer captures, explicitly not handheld gameplay screenshots. Any later artwork/capture needs appropriate rights.

Rebuild from the published source/dependency inputs, run synthetic/SDL tests, inspect
ELF dependencies and test the actual package on named hardware. Distinguish that
revision's tests from an older revision's user report. Keep GPL modification notices
and regenerate the cumulative upstream patches/inventory after source edits.

The current local package retains its established `ww-portmaster` directory for
save compatibility. A public PortMaster catalog submission also needs their current
naming/layout, screenshots, review and metadata requirements. Those are a separate
release step, not completed merely by generating a ZIP.

## Primary references

- [GNU GPLv3](https://www.gnu.org/licenses/gpl-3.0.html), especially modified sources
  and corresponding source (the full text is included locally in LICENSE).
- [GCC Runtime Library Exception](https://www.gnu.org/licenses/gcc-exception-3.1.html).
- [Zstandard BSD license](https://github.com/facebook/zstd/blob/v1.4.8/LICENSE);
  the actual builder's Debian copyright record controls the packaged version.
- [PortMaster packaging](https://portmaster.games/contribute/porting/packaging/).
