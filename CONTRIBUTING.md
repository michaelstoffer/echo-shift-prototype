# Contributing

This is currently a solo portfolio project. Outside contributions are not being accepted yet.

## Workflow

- Branch from `main` using `feature/`, `fix/`, `docs/`, `test/`, `chore/`, or `refactor/` prefixes.
- Branches created by Codex use the `codex/` prefix.
- Open a pull request with a summary, testing notes, doc updates, and any risk.
- Squash merge; delete the branch after merge.

## Code style

- Follow Epic's Unreal C++ coding standard.
- Run `clang-format` using the repo `.clang-format` before committing.
- Prefer C++ for core systems and expose tunables to Blueprint.

## Git LFS

Maps, assets, images, audio, and video go through Git LFS. Run `git lfs install` once per PC, and check `git lfs status` before committing them.

GitHub's Free and Pro plans include [10 GiB of LFS storage and 10 GiB of download bandwidth](https://docs.github.com/en/billing/concepts/product-billing/git-lfs) per month (checked December 2026). For this repo:

- Every saved version of a file counts toward storage in full, so commit large assets when they are ready rather than after each small edit.
- Clones and pulls by anyone, including from forks, count against the repo owner's bandwidth.
