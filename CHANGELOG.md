# Changelog

All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](http://keepachangelog.com/en/1.0.0/)
and this project adheres to [Semantic Versioning](http://semver.org/spec/v2.0.0.html).

## [Unreleased]

### Changed

- The native plugin is now built with MSVC (`Plugin/build-msvc.bat`) instead of
  Mingw-w64. KlakSpout.dll ships with a matching KlakSpout.pdb for debugging,
  and the C runtime is statically linked.
- SpoutSender no longer destroys the source texture on disable in the Render
  capture mode. The caller owns the texture and is responsible for releasing it.

### Fixed

- Fixed a crash in the Render capture mode when the source texture was replaced
  or resized. The sender is now recreated instead of keeping the native pointer
  to the released texture.
- The interop memory of senders and receivers is now freed after the render
  thread has processed the close event.
- Fixed a compile error on non-Windows platforms.

## [2.0.6] - 2025-11-16

### Fixed

- Replaced the obsolete ShaderUtil API usage to remain compatible with Unity 6.3.

### Changed

- Changed the package release workflow from GitHub Action to a semi-manual
  approach with help of coding agents.

## [2.0.5] - 2025-11-14

### Fixed

- Game View capture mode didn't work correctly in the built-in render pipeline
  and HDRP.

## [2.0.4] - 2025-11-11

### Fixed

- Texture format mismatches in sender and receiver pipelines.

### Added

- Float texture sharing support with additional compatible formats.

### Changed

- Reworked the test/sample project for Unity 6 + URP.
- README rewritten for clarity and to document available pixel formats.
