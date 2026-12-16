# Changelog

## v0.1.3
- Work around the Geode v6.1.0 CMake version-check mismatch by writing `6.1.0` (without the leading `v`) in the `geode` field of `mod.json`.
- Update project and runtime version labels to v0.1.3.

## v0.1.2
- Load the Geode SDK before calling `setup_geode_mod`.
- Add Android64 GitHub Actions build workflow.
