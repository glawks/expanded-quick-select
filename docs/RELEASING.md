# Publishing a new Expanded Quick Select release

This repository builds native OpenRAC mod libraries for Windows x86-64,
Linux x86-64/aarch64, macOS Intel/Apple Silicon and Android ARM64. Every build produces
individual platform ZIPs plus one combined installable ZIP and SHA256SUMS.

## Release checklist

1. Finish and test changes on the appropriate development branch.
2. Set the **same version** in:
   - `openrac-mod.json` — `"version"`
   - `include/expanded_quick_select/identity.hpp` — `kModVersion`
   - `CMakeLists.txt` — project version. The smoke test reads the expected version from the manifest.
3. Check README, CHANGELOG, MIT `LICENSE`, font and generator licence notices, manifest and compatibility notes.
4. Run the development CI workflow. Verify all six builds, core tests,
   the merged ZIP, and SHA256SUMS pass.
5. Merge the tested development branch into **`main`** and ensure main's CI passes.
6. Publish one of two ways:
   - **From a local checkout:** tag the tested main commit with
     `git tag v2.0.0`, then run `git push origin v2.0.0`.
   - **From GitHub Actions:** create a new commit on main with the exact
     subject `release: publish v2.0.0`. The release job runs the full build
     checks, creates `v2.0.0` on that verified commit, and dispatches a second workflow at that exact tag to build, attest and publish the
     release. Ordinary commits do not trigger publication. This works
     despite GitHub suppressing tag-triggered workflows for tags created
     with its built-in `GITHUB_TOKEN`.
   Keep the version in the manifest and the compiled code consistent with
   the intended tag; mismatches fail verification.
7. Open **GitHub → Actions → Cross-platform build and release**. On the tag
   or explicit main release-commit run, check that the six builds and merged
   package validation pass and that **Publish verified GitHub Release**
   succeeds.
8. Open GitHub Releases and verify the release has:
   - `expanded-quick-select-VERSION.zip` (combined installer)
   - Six `expanded-quick-select-VERSION-PLATFORM.zip` archives
   - `SHA256SUMS` listing all seven ZIPs.
   - GitHub build provenance attestations for all seven ZIPs, generated in the tag workflow.

The release workflow starts on a pushed `vX.Y.Z` or `vX.Y.Z-suffix` tag,
or a manual workflow dispatch at such a tag. An exact matching `release: publish vX.Y.Z` commit on main creates and dispatches the tag after verification. Other branch pushes and branch manual runs **only** produce Actions artifacts.
A release requires a successful merge job, matching tag/manifest versions,
a combined ZIP containing all six platform libraries, the expected MIT
licence, and matching SHA-256 hashes. Release notes are generated automatically.
Prerelease suffixes (for example `v2.0.0-rc.1`) are marked as prereleases.

Do **not** upload or replace release ZIPs manually: OpenRAC validates archives
against the release's `SHA256SUMS`. If CI fails, fix the source on
`2.0` or a new development branch and prepare a new version/tag rather than reusing a published
tag from a different commit.

## Platform test status

Windows NTSC-U is tested in-game for RAC1. RAC2 NTSC-U v1.01, PAL and NTSC-U v2.00 have been tested in-game on Windows and activate when installed and enabled for that game. Earlier RAC1 Android ARM64 versions were reported working with contextual touch buttons. Further non-Windows and RAC1 PAL gameplay testing is needed.
Do not describe compilation alone as confirmed gameplay compatibility.

## Visibility

The repository is public. A published GitHub Release is accessible to
players, and OpenRAC can install from the repository URL once its release
assets and SHA256SUMS are available.
